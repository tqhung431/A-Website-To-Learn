/* pipeline.h — Lab 2.1: one producer, one consumer, one queue. */
#ifndef PIPELINE_H
#define PIPELINE_H

#include <stdint.h>

#include "FreeRTOS.h"
#include "queue.h"

#define BURSTS          3  /* the producer makes BURSTS bursts ... */
#define BURST_LEN       8  /* ... of BURST_LEN samples, all at once ... */
#define BURST_PERIOD_MS 20 /* ... one burst every BURST_PERIOD_MS */
#define WORK_MS         1  /* the consumer spends this much CPU time on each sample */

/* What travels through the queue. xQueueSend copies the whole struct. */
struct sample {
	uint32_t seq;      /* 0, 1, 2, ... one per sample made, sent or not */
	TickType_t made;   /* tick when the producer made it */
	uint32_t end;      /* 1: no more samples; seq is then the number of samples made */
};

struct stats {
	uint32_t sent;        /* producer: xQueueSend succeeded */
	uint32_t dropped;     /* producer: xQueueSend timed out */
	uint32_t max_depth;   /* producer: most items waiting, right after a successful send */
	uint32_t received;    /* consumer: samples handled (not counting the end marker) */
	uint32_t lost;        /* consumer: samples it never saw, from gaps in seq */
	uint32_t max_latency; /* consumer: largest (receive tick - made), in ticks */
};

/* Yours (pipeline.c). Both functions return when their side is finished. */
void producer_run(QueueHandle_t q, TickType_t send_timeout, struct stats *st);
void consumer_run(QueueHandle_t q, struct stats *st);

#endif /* PIPELINE_H */
