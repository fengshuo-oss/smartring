#ifndef __BEEP_H
#define __BEEP_H

#include "stm32f10x.h"

/*
 * 野火指南者开发板蜂鸣器驱动模块
 *
 * 硬件连接（见原理图第 3 页 BEEP 电路）：
 *   PA8 -- R19(1K) -- Q4(S8050, NPN) 基极
 *   Q4 发射极接 GND，集电极接蜂鸣器 BEEP1 一端，蜂鸣器另一端接 3V3
 *   因此：PA8 输出高电平 -> Q4 导通 -> 蜂鸣器响
 *         PA8 输出低电平 -> Q4 截止 -> 蜂鸣器静音
 *
 * 声音节奏：国际求救信号 SOS（摩尔斯电码 ···---···）
 *   点:划:字符内间隔:字符间间隔 = 1:3:1:3，通过 BEEP_UNIT_MS 统一调节快慢。
 *
 * 设计说明：
 *   本模块不占用 SysTick，只通过 Board_GetTick() 获取 1ms 系统时基，
 *   采用非阻塞状态机，主循环可持续调用 BEEP_Process() 而不被延时卡住。
 */

/* 由 main.c 提供 1ms 系统时基 */
extern uint32_t Board_GetTick(void);

/* SOS 节奏时间基准，单位 ms */
#define BEEP_UNIT_MS          40U
#define BEEP_DOT_MS           BEEP_UNIT_MS
#define BEEP_DASH_MS          (3U * BEEP_UNIT_MS)
#define BEEP_INTRA_GAP_MS     BEEP_UNIT_MS
#define BEEP_CHAR_GAP_MS      (3U * BEEP_UNIT_MS)

void BEEP_Init(void);
void BEEP_Set(uint8_t state);      /* 1: 播放一遍 SOS；0: 立即静音 */
uint8_t BEEP_GetState(void);
void BEEP_Process(void);           /* 主循环中不断调用，非阻塞 */

#endif /* __BEEP_H */
