#include "LED_task.h"
#include "app_task.h"
#include "UART_task.h"

/* 硬件引脚配置 */
#define LED_PORT       GPIOB
#define LED_CLK        RCC_APB2Periph_GPIOB
#define LED_R_PIN      GPIO_Pin_5
#define LED_G_PIN      GPIO_Pin_0
#define LED_B_PIN      GPIO_Pin_1
#define LED_PINS       ( LED_R_PIN | LED_G_PIN | LED_B_PIN )

/*
 * 红绿蓝亮灭序列：每个状态持续 500ms
 *   红亮 -> 全灭 -> 绿亮 -> 全灭 -> 蓝亮 -> 全灭 -> 循环
 * 数组元素：红、绿、蓝分量，1 = 点亮，0 = 熄灭
 */
static const uint8_t s_led_states[6][3] =
{
    { 1U, 0U, 0U },   /* 红亮 */
    { 0U, 0U, 0U },   /* 全灭 */
    { 0U, 1U, 0U },   /* 绿亮 */
    { 0U, 0U, 0U },   /* 全灭 */
    { 0U, 0U, 1U },   /* 蓝亮 */
    { 0U, 0U, 0U }    /* 全灭 */
};

#define LED_STATE_COUNT  ( sizeof( s_led_states ) / sizeof( s_led_states[0] ) )

/* ★任务私有状态：只由 LED_Task 读写，无需 volatile、无需加锁 */
static uint8_t s_led_running  = 0U;
static uint8_t s_state_index  = 0U;

/**
  * @brief  设置 RGB 灯颜色（共阳，低电平点亮）
  */
static void LED_SetColor( uint8_t red, uint8_t green, uint8_t blue )
{
    if ( red )
        GPIO_ResetBits( LED_PORT, LED_R_PIN );
    else
        GPIO_SetBits( LED_PORT, LED_R_PIN );

    if ( green )
        GPIO_ResetBits( LED_PORT, LED_G_PIN );
    else
        GPIO_SetBits( LED_PORT, LED_G_PIN );

    if ( blue )
        GPIO_ResetBits( LED_PORT, LED_B_PIN );
    else
        GPIO_SetBits( LED_PORT, LED_B_PIN );
}

/**
  * @brief  熄灭全部 RGB 灯
  */
static void LED_Off( void )
{
    GPIO_SetBits( LED_PORT, LED_PINS );
}

/**
  * @brief  按命令来源打印状态反馈（保持裸机版本的输出文字完全一致）
  */
static void LED_Task_PrintState( uint32_t source )
{
    if ( source == APP_SRC_KEY )
    {
        UART_Print( s_led_running ? "[KEY1] LED: RUN\r\n"
                                  : "[KEY1] LED: OFF\r\n" );
    }
    else
    {
        UART_Print( s_led_running ? "[CMD] LED: ON\r\n"
                                  : "[CMD] LED: OFF\r\n" );
    }
}

/**
  * @brief  初始化 RGB LED GPIO，上电默认熄灭
  */
void LED_Task_Init( void )
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd( LED_CLK, ENABLE );

    GPIO_InitStructure.GPIO_Pin   = LED_PINS;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init( LED_PORT, &GPIO_InitStructure );

    LED_Off();

    s_led_running = 0U;
    s_state_index = 0U;
}

/**
  * @brief 【★关键改动点】LED 任务入口：替代裸机 main 循环里的 LED_Process()
  * @note  xTaskNotifyWait(超时 500ms)：
  *          - 有命令（K1 或串口 '1'/'2'）→ 立即响应；
  *          - 无命令且正在循环 → 500ms 到点自动推进颜色；
  *          - 停止状态 → portMAX_DELAY 永久阻塞，零 CPU 占用。
  *        这正好满足“时间片到期主动让出 CPU，避免单任务长期占用”的要求。
  */
void LED_Task( void *argument )
{
    uint32_t notifyValue;
    uint32_t command;
    uint32_t source;
    TickType_t waitTicks;

    ( void )argument;

    for ( ;; )
    {
        /* 运行时每 500ms 检查一次；停止时永久阻塞等待命令 */
        waitTicks = ( s_led_running != 0U ) ? pdMS_TO_TICKS( LED_BLINK_PERIOD_MS )
                                            : portMAX_DELAY;

        if ( xTaskNotifyWait( 0UL, 0xFFFFFFFFUL, &notifyValue, waitTicks ) == pdTRUE )
        {
            command = notifyValue & APP_CMD_MASK;
            source  = notifyValue & APP_SRC_MASK;

            switch ( command )
            {
                case LED_CMD_START:     /* 串口 '1' */
                    s_led_running = 1U;
                    s_state_index = 0U;
                    LED_SetColor( s_led_states[0][0],
                                  s_led_states[0][1],
                                  s_led_states[0][2] );
                    LED_Task_PrintState( source );
                    break;

                case LED_CMD_STOP:      /* 串口 '2' */
                    s_led_running = 0U;
                    LED_Off();
                    LED_Task_PrintState( source );
                    break;

                case LED_CMD_TOGGLE:    /* 按键 K1 */
                    if ( s_led_running != 0U )
                    {
                        s_led_running = 0U;
                        LED_Off();
                    }
                    else
                    {
                        s_led_running = 1U;
                        s_state_index = 0U;
                        LED_SetColor( s_led_states[0][0],
                                      s_led_states[0][1],
                                      s_led_states[0][2] );
                    }
                    LED_Task_PrintState( source );
                    break;

                default:
                    break;
            }
        }
        else if ( s_led_running != 0U )
        {
            /* 500ms 超时：推进到下一个颜色状态（无符号溢出由数组取模处理） */
            s_state_index++;
            if ( s_state_index >= LED_STATE_COUNT )
            {
                s_state_index = 0U;
            }

            LED_SetColor( s_led_states[s_state_index][0],
                          s_led_states[s_state_index][1],
                          s_led_states[s_state_index][2] );
        }
        /* s_led_running == 0 时 waitTicks = portMAX_DELAY，不会走到 else 分支 */
    }
}

/*********************************************END OF FILE**********************/
