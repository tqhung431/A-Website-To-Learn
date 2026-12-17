/*
 * regdump — decode a register value field by field.
 *
 *   regdump FILE VALUE
 *
 * FILE lists one field per line: NAME HI[:LO] description. '#' starts a comment.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bits.h"

int main(int argc, char **argv)
{
	char line[256], title[128] = "";
	unsigned long v;
	char *end;
	FILE *f;

	if (argc != 3) {
		fprintf(stderr, "usage: %s FILE VALUE\n", argv[0]);
		return 2;
	}
	errno = 0;
	v = strtoul(argv[2], &end, 0);
	if (errno || *end || v > 0xffffffffUL) {
		fprintf(stderr, "bad value: %s\n", argv[2]);
		return 2;
	}
	f = fopen(argv[1], "r");
	if (!f) {
		perror(argv[1]);
		return 1;
	}

	uint32_t reg = (uint32_t)v, covered = 0;

	while (fgets(line, sizeof(line), f)) {
		char name[32], range[16];
		unsigned h, l;
		int pos = 0;

		if (line[0] == '#') {
			if (!title[0] && sscanf(line, "# %127[^\n]", title) == 1)
				printf("%s = 0x%08x\n", title, (unsigned)reg);
			continue;
		}
		if (sscanf(line, "%31s %15s %n", name, range, &pos) < 2)
			continue;
		if (sscanf(range, "%u:%u", &h, &l) != 2) {
			if (sscanf(range, "%u", &h) != 1)
				continue;
			l = h;
		}
		if (h > 31 || l > h) {
			fprintf(stderr, "%s: bad range %s\n", name, range);
			continue;
		}
		line[strcspn(line, "\n")] = '\0';

		uint32_t m = genmask32(h, l), val = field_get(m, reg);

		covered |= m;
		if (h == l)
			printf("  %-8s [%2u]    = %-6u %s\n", name, h, (unsigned)val, line + pos);
		else
			printf("  %-8s [%2u:%-2u] = %-6u %s\n", name, h, l, (unsigned)val, line + pos);
	}
	fclose(f);
	if (reg & ~covered)
		printf("  warning: bits 0x%08x are set outside every field\n", (unsigned)(reg & ~covered));
	printf("  %u bits set\n", popcount32(reg));
	return 0;
}
