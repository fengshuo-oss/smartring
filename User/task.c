/*
 * task.c —— FreeRTOS 主任务（任务管理器）
 *
 * 【★关键改动点】
 *   裸机版本没有这个文件：所有外设轮询、事件判断、调度都塞在 main.c 的 while(1) 里。
 *   RTOS 版本：
 *     main.c  →  只做硬件初始化 + 创建“主任务” + 启动调度器
 *     task.c  →  主任务 App_MainTask() 创建共享 RTOS 对象 + 5 个业务子任务，然后自我删除
 *     5 个 xxx_task.c → 每个只负责自己外设的业务逻辑
 *
 * 【调度策略】5 个业务任务优先级完全相同（APP_BUSINESS_PRIO），
 *   configUSE_PREEMPTION=1 + configUSE_TIME_SLICING=1 + 10ms tick
 *   ⇒ 固定优先级抢占式 + 同优先级时间片轮转（每片 10ms）。
 */

#include "app_task.h"
#include "UART_task.h"
#include "LED_task.h"
#include "BEEP_task.h"
#include "KEY_task.h"
#include "DHT11_task.h"

/* ---------------- 任务句柄（ISR 中通过它们发送任务通知） ---------------- */
TaskHandle_t g_ledTaskHandle   = NULL;
TaskHandle_t g_beepTaskHandle  = NULL;
TaskHandle_t g_keyTaskHandle   = NULL;
TaskHandle_t g_uartTaskHandle  = NULL;

/* ---------------- 共享 RTOS 对象 ---------------- */
SemaphoreHandle_t g_uartPrintMutex = NULL;
QueueHandle_t     g_uartRxQueue     = NULL;

/**
  * @brief  创建主任务（由 main.c 调用）
  */
void App_TaskCreate( void )
{
    BaseType_t ret;

    ret = xTaskCreate( App_MainTask,
                       "AppMain",
                       APP_MAIN_STACK_SIZE,
                       NULL,
                       APP_MAIN_TASK_PRIO,
                       NULL );

    configASSERT( ret == pdPASS );
    ( void )ret;
}

/**
  * @brief  主任务：创建全部共享资源和 5 个业务子任务，然后自我删除
  * @note   主任务优先级(4) 比业务任务(3) 高一级，确保资源创建一气呵成，
  *         不会被同优先级任务在时间片边界打断。
  */
void App_MainTask( void *argument )
{
    BaseType_t ret;

    ( void )argument;

    /* ---- 1. 先创建共享对象，再创建任务，避免任务运行时用到 NULL 句柄 ---- */
    g_uartPrintMutex = xSemaphoreCreateMutex();
    configASSERT( g_uartPrintMutex != NULL );

    g_uartRxQueue = xQueueCreate( 16U, sizeof( char ) );
    configASSERT( g_uartRxQueue != NULL );

    /* ---- 2. ★创建 5 个独立业务子任务，优先级全部相同 ---- */
    ret = xTaskCreate( LED_Task,   "LED",   LED_TASK_STACK_SIZE,   NULL,
                       APP_BUSINESS_PRIO, &g_ledTaskHandle );
    configASSERT( ret == pdPASS );

    ret = xTaskCreate( BEEP_Task,  "BEEP",  BEEP_TASK_STACK_SIZE,  NULL,
                       APP_BUSINESS_PRIO, &g_beepTaskHandle );
    configASSERT( ret == pdPASS );

    ret = xTaskCreate( KEY_Task,   "KEY",   KEY_TASK_STACK_SIZE,   NULL,
                       APP_BUSINESS_PRIO, &g_keyTaskHandle );
    configASSERT( ret == pdPASS );

    ret = xTaskCreate( UART_Task,  "UART",  UART_TASK_STACK_SIZE,  NULL,
                       APP_BUSINESS_PRIO, &g_uartTaskHandle );
    configASSERT( ret == pdPASS );

    ret = xTaskCreate( DHT11_Task, "DHT11", DHT11_TASK_STACK_SIZE, NULL,
                       APP_BUSINESS_PRIO, NULL );
    configASSERT( ret == pdPASS );

    ( void )ret;

    /* ---- 3. 使命完成，删除自己；之后由 5 个子任务接管 CPU ---- */
    vTaskDelete( NULL );
}

/* --------------------------------------------------------------------------
 * FreeRTOS 钩子函数（configCHECK_FOR_STACK_OVERFLOW=2 / configASSERT 依赖）
 * 实际项目中可在此打日志、点亮故障灯或软件复位。
 * -------------------------------------------------------------------------- */
void vApplicationStackOverflowHook( TaskHandle_t xTask, char *pcTaskName )
{
    ( void )xTask;
    ( void )pcTaskName;

    taskDISABLE_INTERRUPTS();
    for ( ;; )
    {
    }
}

void vAssertCalled( const char *pcFile, unsigned long ulLine )
{
    ( void )pcFile;
    ( void )ulLine;

    taskDISABLE_INTERRUPTS();
    for ( ;; )
    {
    }
}

/*********************************************END OF FILE**********************/
