#ifndef __LED_TASK_H
#define __LED_TASK_H

#include "stm32f10x.h"

/*
 * LED_task.c —— RGB LED 任务（由原 led.c 重命名而来）
 *
 * 硬件（共阳，低电平点亮）：R->PB5，G->PB0，B->PB1
 * 亮灭顺序（每个状态 500ms）：红亮 -> 全灭 -> 绿亮 -> 全灭 -> 蓝亮 -> 全灭 -> 循环
 *
 * 【裸机 → FreeRTOS 改动】
 *   裸机：main 主循环不停调用 LED_Process()，用 Board_GetTick() 比较时间戳推进状态机。
 *   RTOS：LED_Task 独立任务，xTaskNotifyWait() 带 500ms 超时：
 *         - 超时 → 推进一个颜色状态；
 *         - 收到通知 → 启停/翻转 LED；
 *         停止时用 portMAX_DELAY 永久阻塞，把 CPU 完全让给其它任务。
 */

/* 每个亮/灭状态持续的毫秒数 */
#define LED_BLINK_PERIOD_MS    500U

void LED_Task_Init( void );
void LED_Task( void *argument );

#endif /* __LED_TASK_H */
