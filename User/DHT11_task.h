#ifndef __DHT11_TASK_H
#define __DHT11_TASK_H

#include "stm32f10x.h"

/*
 * DHT11_task.c —— DHT11 温湿度任务（由原 dht11.c 重命名而来）
 *
 * 硬件：数据脚 PE6（板载上拉），单总线开漏；DWT CYCCNT 做微秒延时。
 *
 * 【裸机 → FreeRTOS 改动】
 *   裸机：main 的 while(1) 里 DHT11_Read() + Delay_ms(2000) 阻塞等待。
 *   RTOS：DHT11_Task 用 xTaskDelayUntil() 按绝对节拍 2s 周期运行，
 *         延时期间任务阻塞，把 CPU 让给同优先级的 LED/KEY/UART/BEEP 任务。
 *         读取的 40bit 位时序用 vTaskSuspendAll() 保护，避免被同优先级任务
 *         在时间片边界打断（比 taskENTER_CRITICAL 更好：不屏蔽 SysTick，节拍不丢）。
 */

typedef struct
{
    uint8_t humi_int;
    uint8_t humi_dec;
    uint8_t temp_int;
    uint8_t temp_dec;
} DHT11_Data;

void DHT11_Task_Init( void );
void DHT11_Task( void *argument );

#endif /* __DHT11_TASK_H */
