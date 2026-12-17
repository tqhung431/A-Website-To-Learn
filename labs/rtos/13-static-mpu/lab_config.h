/* lab_config.h — Lab 6.2: everything static, and a hook for the stack guard. */
#ifndef LAB_CONFIG_H
#define LAB_CONFIG_H

/* No heap at all: xTaskCreate and friends do not even exist in this build. */
#undef configSUPPORT_DYNAMIC_ALLOCATION
#define configSUPPORT_DYNAMIC_ALLOCATION 0
#undef configSUPPORT_STATIC_ALLOCATION
#define configSUPPORT_STATIC_ALLOCATION 1

/* Slot 0 of each task's thread-local pointers holds the bottom of its stack (or NULL). */
#define configNUM_THREAD_LOCAL_STORAGE_POINTERS 1

/* Every time the kernel picks a task, move the MPU guard to the bottom of its stack. */
void stack_guard_switch(void *stack_bottom);
#define traceTASK_SWITCHED_IN() stack_guard_switch(pxCurrentTCB->pvThreadLocalStoragePointers[0])

#endif /* LAB_CONFIG_H */
