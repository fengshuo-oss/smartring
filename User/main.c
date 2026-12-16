/*
 * main.c —— FreeRTOS 版本入口（★整个文件已重写）
 *
 * 【裸机 → FreeRTOS 的核心差异】
 *   裸机 main.c：自己实现 SysTick_Handler / Board_GetTick / Delay_ms，
 *                然后在 while(1) 里依次轮询按键、串口命令、LED 状态机、DHT11。
 *   RTOS main.c：只做三件事 ——
 *                ① 硬件初始化（LED/BEEP/KEY/UART/DHT11 的 GPIO、中断）
 *                ② 创建主任务 App_TaskCreate()
 *                ③ 启动调度器 vTaskStartScheduler()
 *                原来的 while(1) 大循环、Delay_ms、SysTick_Handler 全部删除：
 *                SysTick/PendSV/SVC 由 FreeRTOS 的 port.c 接管，
 *                延时用 vTaskDelay / vTaskDelayUntil，任务不运行时自动阻塞让出 CPU。
 *
 * 【中断优先级】必须使用 NVIC_PriorityGroup_4（4 位全部作为抢占优先级），
 *   否则 FreeRTOS 的 configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY 机制失效。
 */

#include "stm32f10x.h"
#include "app_task.h"
#include "UART_task.h"
#include "LED_task.h"
#include "BEEP_task.h"
#include "KEY_task.h"
#include "DHT11_task.h"

int main( void )
{
    /* ---------- ① 硬件初始化（只配置硬件，不做业务逻辑） ---------- */
    NVIC_PriorityGroupConfig( NVIC_PriorityGroup_4 );  /* ★裸机版是 Group_2，必须改 */

    LED_Task_Init();
    BEEP_Task_Init();
    KEY_Task_Init();
    UART_Task_Init( USART1_BAUDRATE );
    DHT11_Task_Init();

    /* ---------- ② 创建主任务（由主任务再去创建 5 个业务子任务） ---------- */
    App_TaskCreate();

    /* ---------- ③ 启动 FreeRTOS 调度器（不会再返回） ---------- */
    vTaskStartScheduler();

    /* 只有堆内存不足、调度器启动失败时才会到这里 */
    for ( ;; )
    {
    }
}

/*********************************************END OF FILE**********************/
