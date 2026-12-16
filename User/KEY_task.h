#ifndef __KEY_TASK_H
#define __KEY_TASK_H

#include "stm32f10x.h"

/*
 * KEY_task.c —— 按键任务（由原 key.c 重命名而来）
 *
 * 硬件：K1->PA0(EXTI_Line0)，K2->PC13(EXTI_Line13)，按下为高电平（上升沿）
 *
 * 【裸机 → FreeRTOS 改动】
 *   裸机：EXTI ISR 置 volatile s_key1_event/s_key2_event，main 主循环轮询读取。
 *   RTOS：EXTI ISR 用 xTaskNotifyFromISR(eSetBits) 直接唤醒 KEY_Task；
 *         KEY_Task 用 FreeRTOS tick 做 20ms 消抖，再通过任务通知把命令
 *         分别发给 LED_Task / BEEP_Task。主循环彻底消失。
 */

/* 任务通知位：K1 / K2 */
#define KEY1_EVENT_BIT      ( 1UL << 0 )
#define KEY2_EVENT_BIT      ( 1UL << 1 )
#define KEY_EVENT_BITS      ( KEY1_EVENT_BIT | KEY2_EVENT_BIT )

/* 消抖时间，单位 ms（10ms tick 下相当于 2 个 tick） */
#define KEY_DEBOUNCE_MS     20U

void KEY_Task_Init( void );
void KEY_Task( void *argument );

#endif /* __KEY_TASK_H */
