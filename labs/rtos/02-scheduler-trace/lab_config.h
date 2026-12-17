/* lab_config.h — Lab 1.1: extra FreeRTOS settings, pulled in by FreeRTOSConfig.h. */
#ifndef LAB_CONFIG_H
#define LAB_CONFIG_H

/*
 * The kernel expands this macro inside vTaskSwitchContext(), every time it has picked
 * the task to run next. pxCurrentTCB (private to tasks.c) is that task.
 * It runs with interrupts masked, inside the scheduler: no printing, no blocking.
 */
void trace_switch_in(void *task);
#define traceTASK_SWITCHED_IN() trace_switch_in(pxCurrentTCB)

#define INCLUDE_xTaskGetIdleTaskHandle 1

#endif /* LAB_CONFIG_H */
