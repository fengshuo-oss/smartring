#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"

/*
 * 野火指南者按键驱动模块 —— EXTI + NVIC 外部中断方式
 *
 * 硬件连接（依据指南者原理图）：
 *   K1 -- PA0 ：按键一端接 3V3，外部 4.7K 下拉到 GND，按下为高电平（上升沿）
 *   K2 -- PC13：按键一端接 3V3，外部 4.7K 下拉到 GND，按下为高电平（上升沿）
 *
 * 与上一版的区别：
 *   上一版在主循环里轮询 KEY_Process() 做软件消抖，主循环忙时按键响应会有
 *   延迟、手感"不好使"。本版把 PA0 / PC13 配成外部中断线 EXTI_Line0 /
 *   EXTI_Line13，由 NVIC 直接响应按键上升沿，不再依赖主循环扫描，
 *   因此按键响应及时、不丢失。
 *
 * 消抖方式：
 *   在中断服务函数里用 1ms 系统时基（Board_GetTick）做时间戳判断，
 *   20ms 内的重复沿视为抖动忽略；不在中断里使用阻塞延时。
 */

/* 由 main.c 提供的 1ms 系统时基，供中断消抖使用 */
extern uint32_t Board_GetTick(void);

/* ---------------- 按键 GPIO ---------------- */
#define KEY1_PORT          GPIOA
#define KEY1_CLK           RCC_APB2Periph_GPIOA
#define KEY1_PIN           GPIO_Pin_0

#define KEY2_PORT          GPIOC
#define KEY2_CLK           RCC_APB2Periph_GPIOC
#define KEY2_PIN           GPIO_Pin_13

/* ---------------- EXTI / NVIC 映射 ----------------
 * PA0  -> EXTI_Line0  -> EXTI0_IRQn
 * PC13 -> EXTI_Line13 -> EXTI15_10_IRQn（Line10~15 共用同一向量）
 */
#define KEY1_EXTI_LINE     EXTI_Line0
#define KEY1_EXTI_PORT     GPIO_PortSourceGPIOA
#define KEY1_EXTI_PIN      GPIO_PinSource0
#define KEY1_EXTI_IRQ      EXTI0_IRQn

#define KEY2_EXTI_LINE     EXTI_Line13
#define KEY2_EXTI_PORT     GPIO_PortSourceGPIOC
#define KEY2_EXTI_PIN      GPIO_PinSource13
#define KEY2_EXTI_IRQ      EXTI15_10_IRQn

/* 消抖时间，单位 ms */
#define KEY_DEBOUNCE_MS    20U

void KEY_Init(void);

uint8_t KEY_ReadKey1(void);    /* 返回 1 表示发生一次新的按下事件，读后清除 */
uint8_t KEY_ReadKey2(void);

#endif /* __KEY_H */
