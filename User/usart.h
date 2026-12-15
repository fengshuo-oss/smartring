#ifndef __USART_H
#define __USART_H

#include "stm32f10x.h"
#include <stdio.h>

/*
 * 野火指南者 USART1 串口模块（板载 CH340G USB 转串口）
 *
 * 硬件连接（依据原理图）：
 *   USART1_TX -> PA9   接 CH340G RXD
 *   USART1_RX -> PA10  接 CH340G TXD
 *   波特率 115200，8 数据位，1 停止位，无校验（8N1）
 *
 * 功能：
 *   1. USART1_SendString() / printf 向上位机发送反馈（printf 已重定向到串口）
 *   2. USART1_IRQHandler() 中断接收上位机字符，USART1_GetChar() 在主循环读取
 *   收发的数据统一使用 char 型。命令在 main.c 中解析：
 *     '1' LED 亮  '2' LED 灭  '3' 蜂鸣器响  '4' 蜂鸣器灭  '?' 帮助
 */

#define USART1_BAUDRATE    115200U

void USART1_Init(uint32_t baudrate);
void USART1_SendByte(char ch);
void USART1_SendString(const char *str);
uint8_t USART1_GetChar(char *ch);   /* 返回 1 表示收到一个字符，数据写入 *ch */

#endif /* __USART_H */
