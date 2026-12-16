#ifndef __BEEP_H
#define __BEEP_H

#include "stm32f10x.h"

/*
 * 野火指南者开发板蜂鸣器驱动模块（开关式长响）
 *
 * 硬件连接（见原理图第 3 页 BEEP 电路）：
 *   PA8 -- R19(1K) -- Q4(S8050, NPN) 基极
 *   Q4 发射极接 GND，集电极接蜂鸣器 BEEP1 一端，蜂鸣器另一端接 3V3
 *   因此：PA8 输出高电平 -> Q4 导通 -> 蜂鸣器响
 *         PA8 输出低电平 -> Q4 截止 -> 蜂鸣器静音
 *
 * 功能：按一次 K2 长响（持续发声），再按一次 K2 静音，如此翻转。
 *       已去掉原来的 SOS 节奏和状态机，不再需要系统时基。
 */

void BEEP_Init(void);
void BEEP_Set(uint8_t state);      /* 1: 长响（持续）；0: 静音 */
uint8_t BEEP_GetState(void);       /* 返回当前蜂鸣器开关状态 */
void BEEP_Toggle(void);            /* 翻转开关：响 -> 停，停 -> 响 */

#endif /* __BEEP_H */
