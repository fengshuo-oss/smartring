/*
 * FreeRTOSConfig.h —— 野火指南者 STM32F103VET6 裸机工程移植 FreeRTOS 的配置文件
 *
 * 【组件来源 / 许可声明】
 *   FreeRTOS Kernel V10.5.1
 *   Copyright (C) 2021 Amazon.com, Inc. or its affiliates.  All Rights Reserved.
 *   SPDX-License-Identifier: MIT
 *   来源：https://github.com/FreeRTOS/FreeRTOS-Kernel/tree/V10.5.1
 *   移植层：FreeRTOS-Kernel/portable/RVDS/ARM_CM3（Keil MDK / ARMCC + Cortex-M3）
 *   内存管理：portable/MemMang/heap_4.c
 *   MIT 许可允许商用，分发产品固件时请保留 FreeRTOS/LICENSE.md 中的版权与许可声明。
 *
 * 【本工程调度策略（按课程要求固定）】
 *   1. configUSE_PREEMPTION   = 1  固定优先级 + 抢占式调度
 *   2. configUSE_TIME_SLICING = 1  同优先级任务按时间片轮转
 *   3. SysTick 作为系统时间基准；configTICK_RATE_HZ = 100 → 1 tick = 10ms
 *      ★ 时间片 = 1 个 tick = 10ms（本次 5 个业务任务优先级全部相同）
 *   4. 需要 1ms 精度时把 configTICK_RATE_HZ 改成 1000，pdMS_TO_TICKS() 会自动适配
 *
 * 【★关键改动点：中断向量名桥接】
 *   RVDS/ARM_CM3 移植层里的异常处理函数叫 vPortSVCHandler / xPortPendSVHandler /
 *   xPortSysTickHandler，而 CMSIS 启动文件 startup_stm32f10x_hd.s 里的向量名是
 *   SVC_Handler / PendSV_Handler / SysTick_Handler。这里用宏做名字映射，
 *   既不用改启动文件，也不会和 stm32f10x_it.c 里的空实现冲突。
 *   （注意：原裸机 main.c 中的 SysTick_Handler 必须删除！）
 */
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include "stm32f10x.h"

/* ---------- 异常入口重命名（把 port.c 的实现映射到 CMSIS 向量名） ---------- */
#define vPortSVCHandler       SVC_Handler
#define xPortPendSVHandler    PendSV_Handler
#define xPortSysTickHandler   SysTick_Handler

/* ---------- 调度器核心配置 ---------- */
#define configUSE_PREEMPTION                     1     /* 抢占式调度 */
#define configUSE_TIME_SLICING                   1     /* 同优先级时间片轮转 */
#define configUSE_PORT_OPTIMISED_TASK_SELECTION  0     /* 通用方式选最高优先级任务 */
#define configUSE_TICKLESS_IDLE                  0     /* 不使用低功耗 tickless */
#define configUSE_IDLE_HOOK                      0
#define configUSE_TICK_HOOK                      0

/* ---------- 时钟与节拍 ---------- */
#define configCPU_CLOCK_HZ                       ( 72000000UL )
#define configTICK_RATE_HZ                       ( 100UL )   /* 100Hz → 10ms/节拍 = 10ms 时间片 */
#define configMAX_PRIORITIES                     ( 5 )
#define configMINIMAL_STACK_SIZE                 ( ( uint16_t ) 128 )  /* 单位：字(4字节) */

/* ---------- 内存 ---------- */
#define configTOTAL_HEAP_SIZE                    ( ( size_t ) ( 12 * 1024 ) )
#define configMAX_TASK_NAME_LEN                  ( 16 )
#define configUSE_16_BIT_TICKS                   0
#define configIDLE_SHOULD_YIELD                  1
#define configSUPPORT_STATIC_ALLOCATION          0
#define configSUPPORT_DYNAMIC_ALLOCATION         1

/* ---------- 内核对象开关 ---------- */
#define configUSE_MUTEXES                        1     /* UART_Print 打印互斥锁 */
#define configUSE_RECURSIVE_MUTEXES              1
#define configUSE_COUNTING_SEMAPHORES            1
#define configUSE_QUEUE_SETS                     0
#define configUSE_TASK_NOTIFICATIONS             1     /* 按键/命令用任务通知，比队列更轻 */
#define configUSE_CO_ROUTINES                    0
#define configUSE_TIMERS                         0
#define configUSE_TRACE_FACILITY                 0
#define configUSE_STATS_FORMATTING_FUNCTIONS     0

/* ---------- 调试辅助 ---------- */
#define configCHECK_FOR_STACK_OVERFLOW           2     /* 栈溢出钩子，在 task.c 实现 */
#define configQUEUE_REGISTRY_SIZE                0

/* ---------- Cortex-M3 中断优先级（NVIC 必须配置为 PriorityGroup_4！） ---------- */
#define configPRIO_BITS                          4     /* STM32F103 使用 4 位中断优先级 */
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY  15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY 5
#define configKERNEL_INTERRUPT_PRIORITY          ( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY     ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )

/* ---------- 按需裁剪 API（未定义的默认为 0） ---------- */
#define INCLUDE_vTaskPrioritySet                 1
#define INCLUDE_uxTaskPriorityGet                1
#define INCLUDE_vTaskDelete                      1
#define INCLUDE_vTaskSuspend                     1
#define INCLUDE_xTaskDelayUntil                  1     /* DHT11 用绝对节拍 2s 周期 */
#define INCLUDE_vTaskDelay                       1     /* LED 用相对节拍让出 CPU */
#define INCLUDE_xTaskGetSchedulerState           1
#define INCLUDE_xTaskGetCurrentTaskHandle        1
#define INCLUDE_uxTaskGetStackHighWaterMark      1
#define INCLUDE_eTaskGetState                    1
#define INCLUDE_xQueueGetMutexHolder             0
#define INCLUDE_xTaskGetHandle                   0
#define INCLUDE_xTaskAbortDelay                  0
#define INCLUDE_xTaskResumeFromISR               1

/* ---------- 断言 ---------- */
void vAssertCalled( const char *pcFile, unsigned long ulLine );
#define configASSERT( x )   if ( ( x ) == 0 ) { vAssertCalled( __FILE__, __LINE__ ); }

#endif /* FREERTOS_CONFIG_H */
