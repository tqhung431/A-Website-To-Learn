/* lab_config.h — Lab 6.1: a smaller heap, and no hook when pvPortMalloc fails. */
#ifndef LAB_CONFIG_H
#define LAB_CONFIG_H

#undef configTOTAL_HEAP_SIZE
#define configTOTAL_HEAP_SIZE (12 * 1024)

/* This lab makes pvPortMalloc fail on purpose: NULL is an answer, not a crash. */
/* main.c provides ucHeap, 8-byte aligned, so heap_4 never has to trim its start. */
#define configAPPLICATION_ALLOCATED_HEAP 1

#undef configUSE_MALLOC_FAILED_HOOK
#define configUSE_MALLOC_FAILED_HOOK 0

#endif /* LAB_CONFIG_H */
