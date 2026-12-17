/* .config line parser and merge step: given in Lab 3.2 (you do not edit these). */
#ifndef KCONFIG_H
#define KCONFIG_H

#include <stdio.h>

#include "symtab.h"

/*
 * Parse one line of a .config or a config fragment, in place.
 *   "CONFIG_FOO=y"             -> name "CONFIG_FOO", value "y"
 *   "CONFIG_CMDLINE=\"a b\""   -> value "\"a b\"" (kept as written)
 *   "# CONFIG_FOO is not set"  -> value "n"
 * Returns 1 and sets *name / *value (pointers into line) for a symbol line,
 * 0 for a blank line or any other comment.
 */
int kconfig_parse_line(char *line, char **name, char **value);

/*
 * Read a config file into t, line by line. When a symbol already in t gets a
 * different value, print a message in the style of scripts/kconfig/merge_config.sh
 * to `log` (if not NULL). Returns the number of symbol lines read, or -1 if the
 * file cannot be opened, or -ENOMEM.
 */
long kconfig_merge_file(struct symtab *t, const char *path, FILE *log);

/* Print t as a .config: "CONFIG_X=v", or "# CONFIG_X is not set" for "n". */
void kconfig_write(const struct symtab *t, FILE *out);

#endif
