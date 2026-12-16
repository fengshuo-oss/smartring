#include "stm32f10x.h"
#include "beep.h"
#include "led.h"
#include "key.h"
#include "usart.h"

/**
  * @brief  04_all 综合工程主函数（LED + 蜂鸣器 + 按键 + 串口反馈）
  *
  *   各外设驱动独立封装在 User 目录下：beep.c/h、led.c/h、key.c/h、usart.c/h。
  *   本文件负责：1ms 系统时基、模块初始化、按键事件响应、串口命令解析。
  *
  * 硬件连接（野火指南者，依据原理图）：
  *   K1 -> PA0（按下为高电平），K2 -> PC13（按下为高电平）
  *   RGB LED（共阳，低电平点亮）：R -> PB5，G -> PB0，B -> PB1
  *   蜂鸣器：PA8 输出高电平响
  *   串口：USART1_TX=PA9，USART1_RX=PA10，板载 CH340G，115200 8N1
  *
  * 功能：
  *   K1：按一次启动 RGB LED 精确 500ms 亮灭循环
  *       （红亮 500ms -> 全灭 500ms -> 绿亮 500ms -> 全灭 500ms ->
  *         蓝亮 500ms -> 全灭 500ms，循环往复），再按一次停止并熄灭。
  *   K2：按一次蜂鸣器长响，再按一次停止。
  *   按键动作后通过串口向上位机反馈当前状态。
  *
 * 串口命令（115200 8N1）：
 *   '1'：LED 亮（启动 500ms 红绿蓝循环）；'2'：LED 灭（停止并熄灭）；
 *   '3'：蜂鸣器响；'4'：蜂鸣器灭；'?'：打印帮助。
 *   命令执行后同样回显反馈。
  *
  * 按键已改为 EXTI 外部中断（NVIC）方式，中断函数在 key.c，主循环读事件标志。
  * LED 500ms 亮灭循环基于 SysTick 1ms 时基 + 非阻塞状态机，主循环不会被延时卡住。
  */

/* ---------------- 1ms 系统时基 ---------------- */
static volatile uint32_t s_ms_ticks = 0U;

/**
  * @brief  获取系统运行毫秒数（供 key / led 模块使用）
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
  * @brief  处理串口收到的命令，并回显反馈
  */
static void USART_CommandProcess(char cmd)
{
    switch (cmd)
    {
        case '1':                       /* 灯亮：启动 500ms 红绿蓝循环 */
            LED_Start();
            USART1_SendString("[CMD] LED: ON\r\n");
            break;

        case '2':                       /* 灯灭：停止循环并熄灭 */
            LED_Stop();
            USART1_SendString("[CMD] LED: OFF\r\n");
            break;

        case '3':                       /* 蜂鸣器响 */
            BEEP_Set(1U);
            USART1_SendString("[CMD] BEEP: ON\r\n");
            break;

        case '4':                       /* 蜂鸣器灭 */
            BEEP_Set(0U);
            USART1_SendString("[CMD] BEEP: OFF\r\n");
            break;

        case '?':
        case 'h':
        case 'H':
            USART1_SendString("===== Help =====\r\n"
                              "1 : LED ON\r\n"
                              "2 : LED OFF\r\n"
                              "3 : BEEP ON\r\n"
                              "4 : BEEP OFF\r\n"
                              "? : show this help\r\n");
            break;

        default:
            USART1_SendString("[CMD] Unknown, send '?' for help\r\n");
            break;
    }
}

/**
  * @brief  主函数
  */
int main(void)
{
    char cmd;

    /* 配置中断优先级分组：2 位抢占优先级 + 2 位响应优先级（全局只配一次） */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    /* 配置 SysTick 为 1ms 中断，作为精确 500ms 计时的系统时基
     * 72MHz 主频下重装值为 72000-1，中断每 1ms 一次；
     * LED 模块累计 500 个 tick 即为精准 500ms。
     */
    SysTick_Config(SystemCoreClock / 1000U);

    /* 初始化各功能模块 */
    KEY_Init();
    LED_Init();
    BEEP_Init();
    USART1_Init(USART1_BAUDRATE);

    USART1_SendString("\r\n===== Fire Guide Board Ready =====\r\n"
                      "K1: LED (500ms R/off/G/off/B/off)  K2: BEEP\r\n"
                      "Serial: 1=LED ON  2=LED OFF  3=BEEP ON  4=BEEP OFF  ?=help\r\n");

    while (1)
    {
        /* 1. 按键由 EXTI 中断自动置位事件标志，无需在主循环轮询 */

        /* 2. 根据按键事件触发动作，并通过串口反馈状态 */
        if (KEY_ReadKey1() != 0U)
        {
            LED_ToggleRun();
            USART1_SendString(LED_IsRunning() ? "[KEY1] LED: RUN\r\n"
                                              : "[KEY1] LED: OFF\r\n");
        }

        if (KEY_ReadKey2() != 0U)
        {
            BEEP_Toggle();
            USART1_SendString(BEEP_GetState() ? "[KEY2] BEEP: ON\r\n"
                                              : "[KEY2] BEEP: OFF\r\n");
        }

        /* 3. 处理串口命令 */
        if (USART1_GetChar(&cmd) != 0U)
        {
            USART_CommandProcess(cmd);
        }

        /* 4. 调度 LED 非阻塞状态机 */
        LED_Process();
    }
}

/*********************************************END OF FILE**********************/
