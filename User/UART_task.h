#ifndef __UART_TASK_H
#define __UART_TASK_H

#include "stm32f10x.h"
#include <stdio.h>

/*
 * UART_task.c —— USART1 串口任务（由原 usart.c 重命名而来）
 *
 * 硬件：USART1_TX=PA9，USART1_RX=PA10，板载 CH340G，115200 8N1
 *
 * 【裸机 → FreeRTOS 改动】
 *   裸机：中断里置 s_rx_flag，主循环 USART1_GetChar() 轮询取字符。
 *   RTOS：中断里 xQueueSendFromISR() 投给队列，UART_Task 阻塞在队列上，
 *         收到字符才运行；所有任务的打印统一走 UART_Print() + 互斥锁，
 *         避免多任务同时调用 printf 导致字符交错。
 */

#define USART1_BAUDRATE    115200U

void UART_Task_Init( uint32_t baudrate );
void UART_Task( void *argument );

/* 线程安全的整行打印（所有业务任务共用，内部带互斥锁） */
void UART_Print( const char *str );

#endif /* __UART_TASK_H */
