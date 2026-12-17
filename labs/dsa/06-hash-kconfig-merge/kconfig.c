#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "kconfig.h"

static char *trim(char *s)
{
	char *e;

	while (*s == ' ' || *s == '\t')
		s++;
	e = s + strlen(s);
	while (e > s && (e[-1] == '\n' || e[-1] == '\r' || e[-1] == ' ' || e[-1] == '\t'))
		*--e = '\0';
	return s;
}

int kconfig_parse_line(char *line, char **name, char **value)
{
	static const char not_set[] = " is not set";
	char *s = trim(line), *eq;
	size_t n;

	if (strncmp(s, "# CONFIG_", 9) == 0) {
		n = strlen(s);
		if (n <= 9 + sizeof(not_set) - 1 ||
		    strcmp(s + n - (sizeof(not_set) - 1), not_set) != 0)
			return 0;
		s[n - (sizeof(not_set) - 1)] = '\0';
		*name = s + 2;
		*value = "n";
		return 1;
	}
	if (strncmp(s, "CONFIG_", 7) != 0)
		return 0; /* blank line or comment */
	eq = strchr(s, '=');
	if (!eq || eq == s + 7)
		return 0;
	*eq = '\0';
	*name = s;
	*value = eq + 1;
	return 1;
}

static void print_line(FILE *f, const char *name, const char *value)
{
	if (strcmp(value, "n") == 0)
		fprintf(f, "# %s is not set\n", name);
	else
		fprintf(f, "%s=%s\n", name, value);
}

long kconfig_merge_file(struct symtab *t, const char *path, FILE *log)
{
	char line[4096], *name, *value, old[4096];
	long count = 0;
	FILE *f = fopen(path, "r");

	if (!f)
		return -1;
	while (fgets(line, sizeof(line), f)) {
		struct sym *s;
		int rc;

		if (!kconfig_parse_line(line, &name, &value))
			continue;
		count++;
		s = symtab_find(t, name);
		if (s)
			snprintf(old, sizeof(old), "%s", s->value);
		rc = symtab_set(t, name, value);
		if (rc < 0) {
			fclose(f);
			return rc;
		}
		if (rc == 1 && log) {
			fprintf(log, "Value of %s is redefined by fragment %s:\n", name, path);
			fprintf(log, "Previous  value: ");
			print_line(log, name, old);
			fprintf(log, "New value:       ");
			print_line(log, name, value);
			fputc('\n', log);
		}
	}
	fclose(f);
	return count;
}

void kconfig_write(const struct symtab *t, FILE *out)
{
	const struct sym *s;

	list_for_each_entry(s, &t->all, order)
		print_line(out, s->name, s->value);
}
