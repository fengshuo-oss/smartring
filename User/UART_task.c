#include "UART_task.h"
#include "app_task.h"
#include "LED_task.h"
#include "BEEP_task.h"

/*
 * 【★关键改动点 1】裸机的 volatile s_rx_flag/s_rx_byte 被删除，
 * 换成 FreeRTOS 队列。ISR 只做“投邮件”，不处理业务逻辑。
 */

/**
  * @brief  初始化 USART1：TX=PA9 复用推挽，RX=PA10 浮空输入，115200 8N1
  * @note   NVIC 抢占优先级设为 6（>= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY=5），
  *         只有这样 ISR 里才能安全调用 xQueueSendFromISR()。
  *         main.c 必须使用 NVIC_PriorityGroup_4（全 4 位抢占优先级）。
  */
void UART_Task_Init( uint32_t baudrate )
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    RCC_APB2PeriphClockCmd( RCC_APB2Periph_GPIOA |
                            RCC_APB2Periph_USART1 |
                            RCC_APB2Periph_AFIO, ENABLE );

    /* PA9：USART1_TX，复用功能推挽输出 */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init( GPIOA, &GPIO_InitStructure );

    /* PA10：USART1_RX，浮空输入 */
    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init( GPIOA, &GPIO_InitStructure );

    USART_InitStructure.USART_BaudRate            = baudrate;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Tx | USART_Mode_Rx;
    USART_Init( USART1, &USART_InitStructure );

    /* NVIC：优先级 group4 下 0~15 全为抢占优先级；6 高于内核 SysTick(15) */
    NVIC_InitStructure.NVIC_IRQChannel                   = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 6;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init( &NVIC_InitStructure );

    USART_ITConfig( USART1, USART_IT_RXNE, ENABLE );
    USART_Cmd( USART1, ENABLE );
}

/**
  * @brief  发送一个字符（保留给 fputc 使用）
  */
void USART1_SendByte( char ch )
{
    while ( USART_GetFlagStatus( USART1, USART_FLAG_TXE ) == RESET )
    {
    }
    USART_SendData( USART1, ( uint16_t )ch );
}

/**
  * @brief  发送字符串
  */
void USART1_SendString( const char *str )
{
    while ( *str != '\0' )
    {
        USART1_SendByte( *str );
        str++;
    }
}

/**
  * @brief 【★关键改动点 2】线程安全打印：拿互斥锁 → 打印整串 → 释放锁
  * @note  裸机时代各模块直接 printf，RTOS 下多任务同时 printf 会造成
  *         “Temperature: 25.0[KEY1] LED: RUN C...” 这种字符交错。
  */
void UART_Print( const char *str )
{
    if ( g_uartPrintMutex != NULL )
    {
        xSemaphoreTake( g_uartPrintMutex, portMAX_DELAY );
    }

    USART1_SendString( str );

    if ( g_uartPrintMutex != NULL )
    {
        xSemaphoreGive( g_uartPrintMutex );
    }
}

/**
  * @brief 【★关键改动点 3】USART1 接收中断：由“置标志”改为“发队列”
  */
void USART1_IRQHandler( void )
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    if ( USART_GetITStatus( USART1, USART_IT_RXNE ) != RESET )
    {
        char ch = ( char )USART_ReceiveData( USART1 );

        /* 队列在 App_MainTask 中创建；调度器启动前若有字符到达则安全丢弃 */
        if ( g_uartRxQueue != NULL )
        {
            xQueueSendFromISR( g_uartRxQueue, &ch, &xHigherPriorityTaskWoken );
        }

        USART_ClearITPendingBit( USART1, USART_IT_RXNE );

        /* 若唤醒了更高优先级任务，在中断退出处立刻切换（本工程同优先级，通常不切换） */
        portYIELD_FROM_ISR( xHigherPriorityTaskWoken );
    }
}

/**
  * @brief 【★关键改动点 4】串口任务：替代裸机主循环里的 USART1_GetChar() + switch
  *        平时阻塞在队列上（portMAX_DELAY），完全不占用 CPU。
  */
void UART_Task( void *argument )
{
    char cmd;

    ( void )argument;

    UART_Print( "\r\n===== FreeRTOS Guide Board Ready =====\r\n"
                "K1: LED (500ms R/off/G/off/B/off)  K2: BEEP\r\n"
                "Serial: 1=LED ON  2=LED OFF  3=BEEP ON  4=BEEP OFF  ?=help\r\n" );

    for ( ;; )
    {
        if ( xQueueReceive( g_uartRxQueue, &cmd, portMAX_DELAY ) == pdTRUE )
        {
            switch ( cmd )
            {
                case '1':   /* '1'：LED 亮（启动 500ms 红绿蓝循环） */
                    xTaskNotify( g_ledTaskHandle,
                                 ( LED_CMD_START | APP_SRC_UART ),
                                 eSetValueWithOverwrite );
                    /* 反馈由 LED_Task 打印，保证状态与实际一致 */
                    break;

                case '2':   /* '2'：LED 灭（停止并熄灭） */
                    xTaskNotify( g_ledTaskHandle,
                                 ( LED_CMD_STOP | APP_SRC_UART ),
                                 eSetValueWithOverwrite );
                    break;

                case '3':   /* '3'：蜂鸣器响 */
                    xTaskNotify( g_beepTaskHandle,
                                 ( BEEP_CMD_ON | APP_SRC_UART ),
                                 eSetValueWithOverwrite );
                    break;

                case '4':   /* '4'：蜂鸣器灭 */
                    xTaskNotify( g_beepTaskHandle,
                                 ( BEEP_CMD_OFF | APP_SRC_UART ),
                                 eSetValueWithOverwrite );
                    break;

                case '?':
                case 'h':
                case 'H':
                    UART_Print( "===== Help =====\r\n"
                                "1 : LED ON\r\n"
                                "2 : LED OFF\r\n"
                                "3 : BEEP ON\r\n"
                                "4 : BEEP OFF\r\n"
                                "? : show this help\r\n" );
                    break;

                default:
                    UART_Print( "[CMD] Unknown, send '?' for help\r\n" );
                    break;
            }
        }
    }
}

/**
  * @brief  printf 重定向（保留，兼容旧代码）
  */
int fputc( int ch, FILE *f )
{
    ( void )f;
    USART1_SendByte( ( char )ch );
    return ch;
}

/*********************************************END OF FILE**********************/
