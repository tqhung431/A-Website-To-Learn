/* A classic off-by-one: `<=` reads one element past the end of the array. */
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
	int *a = malloc(8 * sizeof(*a));
	long sum = 0;

	if (!a)
		return 1;
	for (int i = 0; i < 8; i++)
		a[i] = i;
	for (int i = 0; i <= 8; i++) /* BUG: should be i < 8 */
		sum += a[i];
	printf("sum = %ld\n", sum);
	free(a);
	return 0;
}
