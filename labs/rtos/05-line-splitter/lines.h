/* lines.h — Lab 2.2: bytes in a stream buffer -> lines in a message buffer. */
#ifndef LINES_H
#define LINES_H

#include <stdint.h>

#include "FreeRTOS.h"
#include "message_buffer.h"
#include "stream_buffer.h"

#define LINE_MAX     24 /* longest line kept; the rest of a longer line is dropped */
#define LINE_IDLE_MS 20 /* no byte for this long: pass on what has arrived so far */
#define RX_CHUNK     8  /* read at most this many bytes per xStreamBufferReceive */

extern StreamBufferHandle_t rx_stream; /* in:  raw bytes, like a UART receiver */
extern MessageBufferHandle_t line_buf; /* out: one message per line, without "\r\n" */

struct line_stats {
	uint32_t lines;        /* messages sent */
	uint32_t empty;        /* empty lines skipped */
	uint32_t truncated;    /* lines longer than LINE_MAX */
	uint32_t idle_flushes; /* lines passed on because the input went quiet */
};
extern struct line_stats line_stats;

/* Yours (lines.c): the task between the two buffers. Never returns. */
void line_task(void *arg);

#endif /* LINES_H */
