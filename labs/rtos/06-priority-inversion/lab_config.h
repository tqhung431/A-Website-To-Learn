/* lab_config.h — Lab 3.1: the trace hook from Lab 1.1, pulled in by FreeRTOSConfig.h. */
#ifndef LAB_CONFIG_H
#define LAB_CONFIG_H

void trace_switch_in(void *task);
#define traceTASK_SWITCHED_IN() trace_switch_in(pxCurrentTCB)

#endif /* LAB_CONFIG_H */
