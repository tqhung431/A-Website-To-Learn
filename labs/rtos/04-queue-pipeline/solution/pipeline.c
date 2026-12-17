#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

#include "pipeline.h"
#include "work.h"

void producer_run(QueueHandle_t q, TickType_t send_timeout, struct stats *st)
{
	TickType_t wake = xTaskGetTickCount();
	uint32_t seq = 0;

	for (int b = 0; b < BURSTS; b++) {
		for (int i = 0; i < BURST_LEN; i++) {
			struct sample s = { .seq = seq++, .made = xTaskGetTickCount(), .end = 0 };

			if (xQueueSend(q, &s, send_timeout) == pdPASS) {
				UBaseType_t depth = uxQueueMessagesWaiting(q);

				st->sent++;
				if (depth > st->max_depth)
					st->max_depth = depth;
			} else {
				st->dropped++;
			}
		}
		xTaskDelayUntil(&wake, pdMS_TO_TICKS(BURST_PERIOD_MS));
	}

	struct sample end = { .seq = seq, .made = xTaskGetTickCount(), .end = 1 };

	xQueueSend(q, &end, portMAX_DELAY);
}

void consumer_run(QueueHandle_t q, struct stats *st)
{
	uint32_t expect = 0;
	struct sample s;

	for (;;) {
		xQueueReceive(q, &s, portMAX_DELAY);
		if (s.seq != expect)
			st->lost += s.seq - expect;
		expect = s.seq + 1;
		if (s.end)
			return;

		TickType_t latency = xTaskGetTickCount() - s.made;

		if (latency > st->max_latency)
			st->max_latency = latency;
		st->received++;
		work_ms(WORK_MS);
	}
}
