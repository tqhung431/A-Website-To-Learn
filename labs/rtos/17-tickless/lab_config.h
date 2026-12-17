/* lab_config.h — Lab 8.2: tickless idle with our own vPortSuppressTicksAndSleep. */
#ifndef LAB_CONFIG_H
#define LAB_CONFIG_H

/* 2: the application, not the port, provides vPortSuppressTicksAndSleep (tickless.c). */
#define configUSE_TICKLESS_IDLE 2
#define configEXPECTED_IDLE_TIME_BEFORE_SLEEP 2 /* do not bother for a single tick */

/* The port's SysTick handler gets another name, so main.c can count SysTick interrupts. */
#undef xPortSysTickHandler
#define xPortSysTickHandler port_systick_handler

#endif /* LAB_CONFIG_H */
