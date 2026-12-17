/* main.c — Lab 2.2 (given): a fake UART feeds bytes; a printer shows the lines. */
#include <string.h>

#include "FreeRTOS.h"
#include "message_buffer.h"
#include "stream_buffer.h"
#include "task.h"

#include "lines.h"
#include "mps2.h"

StreamBufferHandle_t rx_stream;
MessageBufferHandle_t line_buf;
struct line_stats line_stats;

static TaskHandle_t director;

/* What the "UART" receives, and how long the line stays quiet after each piece. */
static const struct {
	const char *text;
	unsigned pause_ms;
} input[] = {
	{ "boot ok\r\ntemp=21.5\n", 2 },
	{ "\r\n", 2 },
	{ "this line is far too long for the buffer\n", 2 },
	{ "cmd: led on\nprompt> ", 50 }, /* no newline: the sender waits for a reply */
	{ "led off\r\n", 2 },
	{ "x\n\nbye", 50 },
};

/* The bytes come in chunks of these sizes, as a UART driver might hand them over. */
static const size_t chunks[] = { 1, 5, 3, 8, 2, 13 };

static void uart_sim_task(void *arg)
{
	size_t c = 0;

	(void)arg;
	for (size_t i = 0; i < sizeof(input) / sizeof(input[0]); i++) {
		const char *p = input[i].text;
		size_t left = strlen(p);

		while (left) {
			size_t k = chunks[c++ % (sizeof(chunks) / sizeof(chunks[0]))];

			if (k > left)
				k = left;
			xStreamBufferSend(rx_stream, p, k, portMAX_DELAY);
			p += k;
			left -= k;
			vTaskDelay(pdMS_TO_TICKS(1));
		}
		vTaskDelay(pdMS_TO_TICKS(input[i].pause_ms));
	}
	xTaskNotifyGive(director);
	vTaskSuspend(NULL);
}

static void printer_task(void *arg)
{
	char msg[LINE_MAX + 1];

	(void)arg;
	for (;;) {
		size_t n = xMessageBufferReceive(line_buf, msg, LINE_MAX, portMAX_DELAY);

		msg[n] = '\0';
		uart_putdec(xTaskGetTickCount());
		uart_puts(" ms  [");
		uart_putdec(n);
		uart_puts("] ");
		uart_puts(msg);
		uart_puts("\n");
	}
}

static void director_task(void *arg)
{
	(void)arg;
	/* The whole input takes about 200 ms to send. */
	if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(1000)) == 0)
		uart_puts("uart_sim is stuck: rx_stream is full, nobody reads it\n");
	vTaskDelay(pdMS_TO_TICKS(100)); /* let the last line through */
	uart_puts("lines ");
	uart_putdec(line_stats.lines);
	uart_puts(", empty ");
	uart_putdec(line_stats.empty);
	uart_puts(", truncated ");
	uart_putdec(line_stats.truncated);
	uart_puts(", idle flushes ");
	uart_putdec(line_stats.idle_flushes);
	uart_puts("\n");
	semihost_exit(0);
}

int main(void)
{
	uart_init();
	uart_puts("Lab 2.2: bytes -> stream buffer -> lines -> message buffer\n");
	rx_stream = xStreamBufferCreate(16, 1);
	line_buf = xMessageBufferCreate(64);

	xTaskCreate(director_task, "director", configMINIMAL_STACK_SIZE, NULL, 4, &director);
	xTaskCreate(uart_sim_task, "uart_sim", configMINIMAL_STACK_SIZE, NULL, 3, NULL);
	xTaskCreate(line_task, "lines", configMINIMAL_STACK_SIZE, NULL, 2, NULL);
	xTaskCreate(printer_task, "printer", configMINIMAL_STACK_SIZE, NULL, 1, NULL);
	vTaskStartScheduler();
	return 1;
}
