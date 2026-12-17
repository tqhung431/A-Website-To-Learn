/* dtscheck FILE...: report the first bracket error of each device tree source. */
#include <stdio.h>
#include <stdlib.h>

#include "dts_check.h"

static char *slurp(const char *path)
{
	FILE *f = fopen(path, "rb");
	char *buf = NULL;
	long n;

	if (!f)
		return NULL;
	if (fseek(f, 0, SEEK_END) == 0 && (n = ftell(f)) >= 0 && fseek(f, 0, SEEK_SET) == 0) {
		buf = malloc((size_t)n + 1);
		if (buf && fread(buf, 1, (size_t)n, f) == (size_t)n) {
			buf[n] = '\0';
		} else {
			free(buf);
			buf = NULL;
		}
	}
	fclose(f);
	return buf;
}

int main(int argc, char **argv)
{
	int bad = 0;

	if (argc < 2) {
		fprintf(stderr, "usage: %s FILE.dts...\n", argv[0]);
		return 2;
	}
	for (int i = 1; i < argc; i++) {
		struct dts_error e;
		char *src = slurp(argv[i]);

		if (!src) {
			perror(argv[i]);
			bad = 1;
			continue;
		}
		if (dts_check(src, &e) == DTS_OK) {
			printf("%s: ok\n", argv[i]);
		} else {
			bad = 1;
			printf("%s:%u:%u: %s '%c'", argv[i], e.line, e.col, dts_status_str(e.status), e.found);
			if (e.expected)
				printf(", expected '%c'", e.expected);
			printf("\n");
		}
		free(src);
	}
	return bad;
}
