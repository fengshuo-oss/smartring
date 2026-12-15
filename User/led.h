#ifndef __LED_H
#define __LED_H

#include "stm32f10x.h"

/*
 * 野火指南者 RGB LED 驱动模块（04_all 综合工程）
 *
 * 硬件连接（共阳，低电平点亮，高电平熄灭）：
 *   LED_R -> PB5
 *   LED_G -> PB0
 *   LED_B -> PB1
 *
 * 亮灭顺序（每个状态严格保持 500ms）：
 *   红亮 -> 全灭 -> 绿亮 -> 全灭 -> 蓝亮 -> 全灭 -> 循环
 *
 * 设计说明：
 *   本模块不占用 SysTick，只通过 Board_GetTick() 获取 SysTick 产生的
 *   1ms 系统时基；采用非阻塞状态机，按 500ms 的整数倍推进状态，
 *   主循环繁忙也不会产生相位漂移。上电默认熄灭，由按键 K1 启停循环。
 */

/* 由 main.c 提供 1ms 系统时基 */
extern uint32_t Board_GetTick(void);

/* 每个亮/灭状态持续的毫秒数（由 SysTick 1ms 时基精确计时） */
#define LED_BLINK_PERIOD_MS    500U

void LED_Init(void);
void LED_SetColor(uint8_t red, uint8_t green, uint8_t blue);
void LED_Off(void);
void LED_Start(void);              /* 启动 500ms 红绿蓝亮灭循环（串口 '1'） */
void LED_Stop(void);               /* 停止循环并熄灭（串口 '2'） */
void LED_ToggleRun(void);          /* K1：翻转启动 / 停止 */
uint8_t LED_IsRunning(void);
void LED_Process(void);            /* 主循环中不断调用，非阻塞 */

#endif /* __LED_H */
