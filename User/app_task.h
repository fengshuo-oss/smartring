#ifndef __APP_TASK_H
#define __APP_TASK_H

/*
 * app_task.h —— FreeRTOS 任务公共定义
 *
 * 之所以叫 app_task.h 而不是 task.h：FreeRTOS 内核自带 Source/include/task.h，
 * 同名会造成头文件包含冲突，这里特意避开。
 *
 * 【★关键改动点】
 *   原裸机版本由 main.c 的 while(1) 依次轮询 LED_Process()/KEY_Read()/USART_GetChar()；
 *   现在 5 个外设各自拥有独立任务，全部设置为同一优先级，靠 FreeRTOS 的
 *   时间片轮转（10ms）+ 阻塞等待来共享 CPU。
 */

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "queue.h"

/* ---------------- 任务优先级 ---------------- */
#define APP_BUSINESS_PRIO        ( 3U )   /* ★LED/BEEP/KEY/UART/DHT11 五个业务任务同优先级 */
#define APP_MAIN_TASK_PRIO       ( 4U )   /* 主任务略高，保证一次性把子任务创建完 */

/* ---------------- 任务栈深度（单位：字 = 4 字节） ---------------- */
#define APP_MAIN_STACK_SIZE      ( 256U )
#define LED_TASK_STACK_SIZE      ( 128U )
#define BEEP_TASK_STACK_SIZE     ( 128U )
#define KEY_TASK_STACK_SIZE      ( 128U )
#define UART_TASK_STACK_SIZE     ( 256U )
#define DHT11_TASK_STACK_SIZE    ( 256U )

/* ---------------- 任务通知值编码 ----------------
 * 32 位通知值：[15:8] = 命令来源，[7:0] = 命令码
 * 用任务通知代替裸机的 volatile 标志位，ISR / 任务之间零拷贝、更轻更快。
 */
#define APP_CMD_MASK             ( 0x00FFUL )
#define APP_SRC_MASK             ( 0xFF00UL )
#define APP_SRC_KEY              ( 0x0100UL )   /* 命令来自按键 K1/K2 */
#define APP_SRC_UART             ( 0x0200UL )   /* 命令来自串口 */

/* LED 命令码 */
#define LED_CMD_START            ( 1UL )   /* 对应串口 '1' */
#define LED_CMD_STOP             ( 2UL )   /* 对应串口 '2' */
#define LED_CMD_TOGGLE           ( 3UL )   /* 对应按键 K1 */

/* BEEP 命令码 */
#define BEEP_CMD_ON              ( 1UL )   /* 对应串口 '3' */
#define BEEP_CMD_OFF             ( 2UL )   /* 对应串口 '4' */
#define BEEP_CMD_TOGGLE          ( 3UL )   /* 对应按键 K2 */

/* ---------------- 任务句柄（ISR 中发通知用） ---------------- */
extern TaskHandle_t g_ledTaskHandle;
extern TaskHandle_t g_beepTaskHandle;
extern TaskHandle_t g_keyTaskHandle;
extern TaskHandle_t g_uartTaskHandle;

/* ---------------- 共享 RTOS 对象 ---------------- */
extern SemaphoreHandle_t g_uartPrintMutex;   /* printf 打印互斥，防止多行输出交错 */
extern QueueHandle_t     g_uartRxQueue;      /* 串口接收队列，ISR → UART 任务 */

/* ---------------- 对外接口 ---------------- */
void App_TaskCreate( void );                 /* main.c 调用：创建主任务 */
void App_MainTask( void *argument );         /* 主任务：创建 5 个业务子任务后自我删除 */

#endif /* __APP_TASK_H */
