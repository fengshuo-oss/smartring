#include "BEEP_task.h"
#include "app_task.h"
#include "UART_task.h"

/* 硬件引脚配置 */
#define BEEP_GPIO_PORT    GPIOA
#define BEEP_GPIO_CLK     RCC_APB2Periph_GPIOA
#define BEEP_GPIO_PIN     GPIO_Pin_8

/* 蜂鸣器状态：1 = 长响，0 = 静音（只由 BEEP_Task 访问） */
static uint8_t s_beep_enable = 0U;

/**
  * @brief  蜂鸣器底层：响（PA8 输出高电平）
  */
static void BEEP_Hardware_On( void )
{
    GPIO_SetBits( BEEP_GPIO_PORT, BEEP_GPIO_PIN );
}

/**
  * @brief  蜂鸣器底层：静音（PA8 输出低电平）
  */
static void BEEP_Hardware_Off( void )
{
    GPIO_ResetBits( BEEP_GPIO_PORT, BEEP_GPIO_PIN );
}

/**
  * @brief  按命令来源打印状态反馈（输出文字与裸机版本一致）
  */
static void BEEP_Task_PrintState( uint32_t source )
{
    if ( source == APP_SRC_KEY )
    {
        UART_Print( s_beep_enable ? "[KEY2] BEEP: ON\r\n"
                                  : "[KEY2] BEEP: OFF\r\n" );
    }
    else
    {
        UART_Print( s_beep_enable ? "[CMD] BEEP: ON\r\n"
                                  : "[CMD] BEEP: OFF\r\n" );
    }
}

/**
  * @brief  初始化蜂鸣器 GPIO，上电默认静音
  */
void BEEP_Task_Init( void )
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd( BEEP_GPIO_CLK, ENABLE );

    GPIO_InitStructure.GPIO_Pin   = BEEP_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init( BEEP_GPIO_PORT, &GPIO_InitStructure );

    BEEP_Hardware_Off();
    s_beep_enable = 0U;
}

/**
  * @brief 【★关键改动点】蜂鸣器任务入口：替代裸机的 BEEP_Set()/BEEP_Toggle() 直接调用
  * @note  使用任务通知（task notification）代替信号量/队列，开销最小；
  *        portMAX_DELAY 让任务在没有事件时进入阻塞态，把 CPU 让给同优先级任务。
  */
void BEEP_Task( void *argument )
{
    uint32_t notifyValue;
    uint32_t command;
    uint32_t source;

    ( void )argument;

    for ( ;; )
    {
        if ( xTaskNotifyWait( 0UL, 0xFFFFFFFFUL, &notifyValue, portMAX_DELAY ) == pdTRUE )
        {
            command = notifyValue & APP_CMD_MASK;
            source  = notifyValue & APP_SRC_MASK;

            switch ( command )
            {
                case BEEP_CMD_ON:       /* 串口 '3' */
                    s_beep_enable = 1U;
                    BEEP_Hardware_On();
                    BEEP_Task_PrintState( source );
                    break;

                case BEEP_CMD_OFF:      /* 串口 '4' */
                    s_beep_enable = 0U;
                    BEEP_Hardware_Off();
                    BEEP_Task_PrintState( source );
                    break;

                case BEEP_CMD_TOGGLE:   /* 按键 K2 */
                    s_beep_enable = ( s_beep_enable == 0U ) ? 1U : 0U;
                    if ( s_beep_enable != 0U )
                    {
                        BEEP_Hardware_On();
                    }
                    else
                    {
                        BEEP_Hardware_Off();
                    }
                    BEEP_Task_PrintState( source );
                    break;

                default:
                    break;
            }
        }
    }
}

/*********************************************END OF FILE**********************/
