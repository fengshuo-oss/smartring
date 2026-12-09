#ifndef __LED_H
#define __LED_H

#include "stm32f10x.h"

/*
 * 野火指南者 RGB LED 驱动模块
 *
 * 硬件连接（共阳，低电平点亮，高电平熄灭）：
 *   LED_R -> PB5
 *   LED_G -> PB0
 *   LED_B -> PB1
 *
 * 颜色顺序：绿 -> 红 -> 蓝 -> 黄(红+绿) -> 青(绿+蓝) -> 品红(红+蓝) -> 白(三色混合)
 *
 * 设计说明：
 *   本模块不占用 SysTick，只通过 Board_GetTick() 获取 1ms 系统时基，
 *   因此可以和蜂鸣器模块同时运行，互不阻塞。
 */

/* 由 main.c 提供 1ms 系统时基 */
extern uint32_t Board_GetTick(void);

/* 每种颜色持续的时间，单位 ms */
#define LED_COLOR_PERIOD_MS    1000U

void LED_Init(void);
void LED_SetColor(uint8_t red, uint8_t green, uint8_t blue);
void LED_Process(void);        /* 主循环中不断调用，非阻塞 */

#endif /* __LED_H */
