#include "stm32f10x.h"
#include "led.h"

/**
  * @brief  02_led 主函数：RGB LED 7 色循环实验
  *
  *   LED 驱动独立封装在 led.c/h 中，颜色顺序：
  *   绿 -> 红 -> 蓝 -> 黄(红+绿) -> 青(绿+蓝) -> 品红(红+蓝) -> 白(三色混合)
  *
  *   本文件只提供 1ms 系统时基并调度 LED_Process()。
  */

static volatile uint32_t s_ms_ticks = 0U;

/**
  * @brief  供 LED 模块获取系统运行毫秒数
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
    /* 配置 SysTick 为 1ms 中断，作为本工程的系统时基 */
    SysTick_Config(SystemCoreClock / 1000U);

    LED_Init();

    while (1)
    {
        LED_Process();
    }
}

/*********************************************END OF FILE**********************/
