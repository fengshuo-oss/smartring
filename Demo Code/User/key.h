#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"

/*
 * 野火指南者按键驱动模块（04_all 综合工程）
 *
 * 硬件连接（依据指南者原理图）：
 *   K1 -- PA0：按下为高电平，外部 4.7K 下拉到 GND
 *   K2 -- PC13：按下为高电平，外部 4.7K 下拉到 GND
 *
 * 设计说明：
 *   采用非阻塞软件消抖（20ms）与上升沿检测，主循环持续调用 KEY_Process()，
 *   检测到"新按下"事件时置位内部标志，由上层 KEY_ReadKey1()/KEY_ReadKey2()
 *   读取并自动清除，便于 main.c 与各功能模块解耦。
 */

/* 按键端口与引脚（由 key.c 内部使用） */
#define KEY1_PORT          GPIOA
#define KEY1_CLK           RCC_APB2Periph_GPIOA
#define KEY1_PIN           GPIO_Pin_0

#define KEY2_PORT          GPIOC
#define KEY2_CLK           RCC_APB2Periph_GPIOC
#define KEY2_PIN           GPIO_Pin_13

/* 消抖时间，单位 ms */
#define KEY_DEBOUNCE_MS    20U

void KEY_Init(void);
void KEY_Process(void);        /* 主循环中不断调用，非阻塞 */

uint8_t KEY_ReadKey1(void);    /* 返回 1 表示发生一次新的按下事件，读后清除 */
uint8_t KEY_ReadKey2(void);    /* 返回 1 表示发生一次新的按下事件，读后清除 */

#endif /* __KEY_H */
