#include "stm32f10x.h"
#include "beep.h"
#include "led.h"
#include "key.h"

/**
  * @brief  04_all 综合工程主函数（工程模块化示例）
  *
  *   本工程由 01_buzzer、02_led、03_key 三个实验合并而来，
  *   各外设驱动独立封装在 User 目录下的 beep.c/h、led.c/h、key.c/h 中，
  *   本文件只负责：提供 1ms 系统时基、初始化模块、调度各模块状态机。
 *   K1/K2 按键已改为 EXTI 外部中断（NVIC）方式，不再需要主循环轮询扫描；
 *   中断服务函数在 key.c 中实现，主循环只需读取按键事件标志。
  *
  * 硬件连接（野火指南者，依据原理图）：
  *   K1 -> PA0（按下为高电平），K2 -> PC13（按下为高电平）
  *   RGB LED（共阳，低电平点亮）：R -> PB5，G -> PB0，B -> PB1
  *   蜂鸣器：PA8 输出高电平响
  *
  * 功能：
  *   K1：按一次启动 RGB LED 七色循环，再按一次停止并熄灭。
  *   K2：按一次蜂鸣器长响，再按一次停止，如此翻转（开关式）。
  *
  * LED 七色循环通过 1ms 系统时基 + 非阻塞状态机实现，主循环不会被延时卡住。
  */

/* ---------------- 1ms 系统时基 ---------------- */
static volatile uint32_t s_ms_ticks = 0U;

/**
  * @brief  获取系统运行毫秒数（供 beep / led 模块使用）
  */
uint32_t Board_GetTick(void)
{
    return s_ms_ticks;
}

/**
  * @brief  SysTick 中断服务函数，每 1ms 触发一次
  */
void SysTick_Handler(void)
{
    s_ms_ticks++;
}

/**
  * @brief  主函数
  */
int main(void)
{
    /* 配置中断优先级分组：2 位抢占优先级 + 2 位响应优先级（全局只配一次） */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    /* 配置 SysTick 为 1ms 中断，作为本工程的系统时基 */
    SysTick_Config(SystemCoreClock / 1000U);

    /* 初始化各功能模块 */
    KEY_Init();
    LED_Init();
    BEEP_Init();

    while (1)
    {
        /* 1. 按键由 EXTI 中断自动置位事件标志，无需在主循环轮询 */

        /* 2. 根据按键事件触发动作 */
        if (KEY_ReadKey1() != 0U)
        {
            LED_ToggleRun();
        }

        if (KEY_ReadKey2() != 0U)
        {
            BEEP_Toggle();         /* 按一次长响，再按一次停止 */
        }

        /* 3. 调度各模块的非阻塞状态机 */
        LED_Process();
    }
}

/*********************************************END OF FILE**********************/
