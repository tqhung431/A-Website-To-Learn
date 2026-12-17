#include "FreeRTOS.h"
#include "message_buffer.h"
#include "stream_buffer.h"
#include "task.h"

#include "lines.h"

/*
 * TODO (Lab 2.2). Forever:
 *
 * 1. n = xStreamBufferReceive(rx_stream, buf, RX_CHUNK, pdMS_TO_TICKS(LINE_IDLE_MS));
 *    n == 0 means nothing arrived for LINE_IDLE_MS: if a line is half built, pass it on
 *    and count line_stats.idle_flushes.
 * 2. For each byte: skip '\r'; '\n' ends the line; any other byte is added if the line
 *    has fewer than LINE_MAX bytes, otherwise dropped (count the line once in
 *    line_stats.truncated).
 * 3. Passing a line on: if it is empty, count line_stats.empty and send nothing;
 *    otherwise xMessageBufferSend(line_buf, line, len, portMAX_DELAY) and count
 *    line_stats.lines. Then start a new line.
 */
void line_task(void *arg)
{
	(void)arg;
	for (;;)
		vTaskDelay(portMAX_DELAY);
}
