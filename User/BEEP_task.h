#ifndef __BEEP_TASK_H
#define __BEEP_TASK_H

#include "stm32f10x.h"

/*
 * BEEP_task.c —— 蜂鸣器任务（由原 beep.c 重命名而来）
 *
 * 硬件：PA8 -- R19 -- Q4(S8050) -- 蜂鸣器；PA8 高电平响，低电平静音。
 * 功能：K2 按一次长响，再按一次静音；串口 '3' 响 / '4' 灭。
 *
 * 【裸机 → FreeRTOS 改动】
 *   裸机：BEEP_Toggle() 由 main 循环调用。
 *   RTOS：BEEP_Task 永久阻塞在任务通知上，收到 K2/串口命令才动作，
 *         其余时间完全不占 CPU，是“事件驱动型任务”的典型例子。
 */

void BEEP_Task_Init( void );
void BEEP_Task( void *argument );

#endif /* __BEEP_TASK_H */
