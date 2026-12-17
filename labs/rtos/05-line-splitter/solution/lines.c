#include <stdbool.h>

#include "FreeRTOS.h"
#include "message_buffer.h"
#include "stream_buffer.h"
#include "task.h"

#include "lines.h"

static char line[LINE_MAX];
static size_t len;
static bool cut;

static void pass_on(void)
{
	if (len == 0) {
		line_stats.empty++;
	} else {
		xMessageBufferSend(line_buf, line, len, portMAX_DELAY);
		line_stats.lines++;
	}
	if (cut)
		line_stats.truncated++;
	len = 0;
	cut = false;
}

void line_task(void *arg)
{
	uint8_t buf[RX_CHUNK];

	(void)arg;
	for (;;) {
		size_t n = xStreamBufferReceive(rx_stream, buf, sizeof(buf), pdMS_TO_TICKS(LINE_IDLE_MS));

		if (n == 0) {
			if (len > 0) {
				line_stats.idle_flushes++;
				pass_on();
			}
			continue;
		}
		for (size_t i = 0; i < n; i++) {
			char c = (char)buf[i];

			if (c == '\r')
				continue;
			if (c == '\n')
				pass_on();
			else if (len < LINE_MAX)
				line[len++] = c;
			else
				cut = true;
		}
	}
}
