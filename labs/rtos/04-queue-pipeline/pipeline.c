#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

#include "pipeline.h"
#include "work.h"

/*
 * TODO (Lab 2.1, step 2). Make BURSTS bursts of BURST_LEN samples:
 *
 * - every sample gets the next seq (0, 1, 2, ...) and made = xTaskGetTickCount();
 * - send it with xQueueSend(q, &sample, send_timeout);
 *   pdPASS: st->sent++, then update st->max_depth from uxQueueMessagesWaiting(q);
 *   otherwise: st->dropped++ (the seq is used up anyway);
 * - after each burst, xTaskDelayUntil to the next BURST_PERIOD_MS boundary.
 *
 * At the end send one sample with end = 1 and seq = the number of samples made,
 * and wait as long as it takes (portMAX_DELAY): the consumer must get it.
 */
void producer_run(QueueHandle_t q, TickType_t send_timeout, struct stats *st)
{
	(void)q;
	(void)send_timeout;
	(void)st;
}

/*
 * TODO (Lab 2.1, step 3). Receive with portMAX_DELAY until the end marker:
 *
 * - a gap in seq (seq > the one you expected) adds to st->lost; check the end
 *   marker's seq too, or losses at the very end go unseen;
 * - latency = xTaskGetTickCount() - made; keep the largest in st->max_latency;
 * - st->received++, then work_ms(WORK_MS) to "process" the sample.
 */
void consumer_run(QueueHandle_t q, struct stats *st)
{
	(void)q;
	(void)st;
}
