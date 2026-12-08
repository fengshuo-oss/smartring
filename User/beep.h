#ifndef __BEEP_H
#define __BEEP_H

#include "stm32f10x.h"

/*
 * 野火指南者开发板蜂鸣器驱动
 *
 * 硬件连接（见原理图第 3 页 BEEP 电路）：
 *   PA8 -- R19(1K) -- Q4(S8050, NPN) 基极
 *   Q4 发射极接 GND，集电极接蜂鸣器 BEEP1 一端，蜂鸣器另一端接 3V3
 *   R12(10K) 为基极下拉电阻，D6 为续流二极管
 *   因此：PA8 输出高电平 -> Q4 导通 -> 蜂鸣器响
 *         PA8 输出低电平 -> Q4 截止 -> 蜂鸣器静音
 *
 * 声音节奏（可自行修改下面的时间值）：
 *   短响 20ms -- 停 60ms -- 短响 20ms -- 停 60ms -- 长响 80ms -- 停 180ms，循环
 */

/* 节奏时间，单位 ms */
#define BEEP_SHORT_ON_MS      20U
#define BEEP_GAP_MS           60U
#define BEEP_LONG_ON_MS       80U
#define BEEP_CYCLE_GAP_MS     180U

void BEEP_Init(void);
void BEEP_Set(uint8_t state);      /* 1: 按“短短长”节奏响；0: 立即静音 */
uint8_t BEEP_GetState(void);
void BEEP_Process(void);           /* 在主循环中不断调用 */

#endif /* __BEEP_H */
