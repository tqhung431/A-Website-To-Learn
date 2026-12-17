/* main.c — Lab 6.1 (given): fragment heap_4 on purpose, then do the same with a pool. */
#include "FreeRTOS.h"
#include "task.h"

#include "mps2.h"
#include "pool.h"

#define N_MSG 64

/* The heap heap_4 manages (configAPPLICATION_ALLOCATED_HEAP in lab_config.h). */
uint8_t ucHeap[configTOTAL_HEAP_SIZE] __attribute__((aligned(8)));
#define SMALL 96
#define LARGE 400

static void heap_line(const char *what)
{
	HeapStats_t h;

	vPortGetHeapStats(&h);
	uart_puts(what);
	uart_puts(": free ");
	uart_putdec(h.xAvailableHeapSpaceInBytes);
	uart_puts(" bytes in ");
	uart_putdec(h.xNumberOfFreeBlocks);
	uart_puts(" blocks, largest ");
	uart_putdec(h.xSizeOfLargestFreeBlockInBytes);
	uart_puts("\n");
}

static void try_malloc(size_t n)
{
	void *p = pvPortMalloc(n);

	uart_puts("  pvPortMalloc(");
	uart_putdec(n);
	uart_puts(") -> ");
	uart_puts(p ? "ok\n" : "NULL\n");
	vPortFree(p); /* vPortFree(NULL) does nothing */
}

static void heap_part(void)
{
	void *msg[N_MSG];
	int n = 0;

	uart_puts("1) heap_4, 12 KiB\n");
	heap_line("  start                ");
	/* Small and large messages, alternating, until the heap is full. */
	while (n < N_MSG && (msg[n] = pvPortMalloc(n % 2 ? LARGE : SMALL)) != NULL)
		n++;
	uart_puts("  ");
	uart_putdec((uint32_t)n);
	uart_puts(" messages fit\n");
	heap_line("  heap full            ");
	for (int i = 1; i < n; i += 2)
		vPortFree(msg[i]);
	heap_line("  every large one freed");
	try_malloc(1024);
	for (int i = 0; i < n; i += 2)
		vPortFree(msg[i]);
	heap_line("  all freed            ");
	try_malloc(1024);
}

/* Storage for the pool: static, 8-byte aligned, known at link time. */
#define POOL_BLOCKS 8
static uint64_t pool_storage[POOL_BLOCKS * LARGE / 8];
static struct pool msgs;

static uint32_t rnd(void) /* a fixed pseudo-random sequence */
{
	static uint32_t x = 12345;

	x = x * 1103515245u + 12345u;
	return x >> 16;
}

static void pool_part(void)
{
	void *held[POOL_BLOCKS] = { 0 };
	uint32_t ops = 0, refused = 0, peak = 0, in_use = 0;
	int x;

	uart_puts("2) pool, 8 blocks of 400 bytes\n");
	pool_init(&msgs, pool_storage, LARGE, POOL_BLOCKS);
	for (int i = 0; i < 1000; i++) {
		int slot = (int)(rnd() % POOL_BLOCKS);

		if (held[slot]) {
			pool_free(&msgs, held[slot]);
			held[slot] = NULL;
			in_use--;
		} else if ((held[slot] = pool_alloc(&msgs)) != NULL) {
			in_use++;
			if (in_use > peak)
				peak = in_use;
		} else {
			refused++;
		}
		ops++;
	}
	uart_puts("  1000 random alloc/free: peak ");
	uart_putdec(peak);
	uart_puts(" in use, ");
	uart_putdec(pool_free_count(&msgs));
	uart_puts(" free now, refused ");
	uart_putdec(refused);
	uart_puts("\n");

	for (int i = 0; i < POOL_BLOCKS; i++)
		if (!held[i])
			held[i] = pool_alloc(&msgs);
	uart_puts("  all 8 taken, one more -> ");
	uart_puts(pool_alloc(&msgs) ? "a block (wrong!)\n" : "NULL\n");
	uart_puts("  free a stack address  -> ");
	uart_puts(pool_free(&msgs, &x) ? "accepted (wrong!)\n" : "refused\n");
	uart_puts("  free block + 4 bytes  -> ");
	uart_puts(pool_free(&msgs, (uint8_t *)held[0] + 4) ? "accepted (wrong!)\n" : "refused\n");
	for (int i = 0; i < POOL_BLOCKS; i++)
		pool_free(&msgs, held[i]);
	uart_puts("  all given back        -> ");
	uart_putdec(pool_free_count(&msgs));
	uart_puts(" free\n");
}

static void main_task(void *arg)
{
	(void)arg;
	heap_part();
	pool_part();
	semihost_exit(0);
}

int main(void)
{
	uart_init();
	uart_puts("Lab 6.1: heap fragmentation, and a pool that cannot fragment\n");
	xTaskCreate(main_task, "main", configMINIMAL_STACK_SIZE * 2, NULL, 2, NULL);
	vTaskStartScheduler();
	return 1;
}
