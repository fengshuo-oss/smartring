#include "DHT11_task.h"
#include "app_task.h"
#include "UART_task.h"
#include <stdio.h>

#define DHT_PORT   GPIOE
#define DHT_PIN    GPIO_Pin_6

#define DWT_CTRL   ( *( volatile uint32_t * )0xE0001000u )
#define DWT_CYCCNT ( *( volatile uint32_t * )0xE0001004u )
#define US_TICKS   ( SystemCoreClock / 1000000u )

static void Delay_us( uint32_t us )
{
    uint32_t start = DWT_CYCCNT;
    uint32_t ticks = us * US_TICKS;
    while ( ( uint32_t )( DWT_CYCCNT - start ) < ticks )
    {
    }
}

static void Pin_Output( void )
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin = DHT_PIN;
    g.GPIO_Mode = GPIO_Mode_Out_OD;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init( DHT_PORT, &g );
}

static void Pin_Input( void )
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin = DHT_PIN;
    g.GPIO_Mode = GPIO_Mode_IPU;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init( DHT_PORT, &g );
}

static uint8_t Wait_Level( uint8_t level, uint32_t timeout_us )
{
    uint32_t start = DWT_CYCCNT;
    uint32_t limit = timeout_us * US_TICKS;
    while ( ( uint32_t )( DWT_CYCCNT - start ) < limit )
    {
        if ( ( GPIO_ReadInputDataBit( DHT_PORT, DHT_PIN ) != 0u ) == level )
        {
            return 1u;
        }
    }
    return 0u;
}

/**
  * @brief  初始化 DHT11 GPIO + DWT 循环计数器
  */
void DHT11_Task_Init( void )
{
    RCC_APB2PeriphClockCmd( RCC_APB2Periph_GPIOE, ENABLE );
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT_CYCCNT = 0u;
    DWT_CTRL |= 1u;

    Pin_Output();
    GPIO_SetBits( DHT_PORT, DHT_PIN );
}

/**
  * @brief  读取一次 DHT11
  * @retval 0 成功 / 1 无响应 / 2 位超时 / 3 校验失败
  */
static uint8_t DHT11_Read( DHT11_Data *data )
{
    uint8_t bytes[5] = {0};
    uint8_t i, j;

    Pin_Output();
    GPIO_ResetBits( DHT_PORT, DHT_PIN );
    Delay_us( 20000 );
    GPIO_SetBits( DHT_PORT, DHT_PIN );
    Delay_us( 30 );
    Pin_Input();

    if ( !Wait_Level( 0u, 200u ) ) return 1u;
    if ( !Wait_Level( 1u, 200u ) ) return 1u;

    for ( i = 0; i < 5u; i++ )
    {
        for ( j = 0; j < 8u; j++ )
        {
            if ( !Wait_Level( 0u, 150u ) ) return 2u;
            if ( !Wait_Level( 1u, 150u ) ) return 2u;
            Delay_us( 40 );
            bytes[i] = ( uint8_t )( bytes[i] << 1 );
            if ( GPIO_ReadInputDataBit( DHT_PORT, DHT_PIN ) != 0u )
            {
                bytes[i] |= 1u;
            }
        }
    }

    if ( bytes[4] != ( uint8_t )( bytes[0] + bytes[1] + bytes[2] + bytes[3] ) )
    {
        return 3u;
    }

    data->humi_int = bytes[0];
    data->humi_dec = bytes[1];
    data->temp_int = bytes[2];
    data->temp_dec = bytes[3];
    return 0u;
}

/**
  * @brief 【★关键改动点】DHT11 任务入口：替代裸机 main 的 while(1) 读传感器 + Delay_ms
  * @note  1. vTaskDelay(pdMS_TO_TICKS(1000)) 替代裸机 Delay_ms(1000)
  *        2. xTaskDelayUntil() 保证严格的 2s 周期（不受任务执行耗时累积误差影响）
  *        3. vTaskSuspendAll() 保护单总线位时序：挂起调度器而非关 SysTick 中断，
  *           既能防止同优先级任务在 10ms 时间片边界抢占，又不会丢失系统节拍。
  */
void DHT11_Task( void *argument )
{
    DHT11_Data data;
    uint8_t ret;
    char buf[96];
    TickType_t xLastWakeTime;

    ( void )argument;

    /* 上电延时 1s，等待 DHT11 稳定（裸机版本行为不变） */
    vTaskDelay( pdMS_TO_TICKS( 1000U ) );
    UART_Print( "\r\nDHT11 ready (PE6), USART1 115200\r\n" );

    xLastWakeTime = xTaskGetTickCount();

    for ( ;; )
    {
        /* 绝对节拍延时：每 2000ms 唤醒一次，期间任务处于阻塞态 */
        vTaskDelayUntil( &xLastWakeTime, pdMS_TO_TICKS( 2000U ) );

        /* 位时序关键区：挂起调度器，防止被同优先级任务抢占 */
        vTaskSuspendAll();
        ret = DHT11_Read( &data );
        xTaskResumeAll();

        if ( ret == 0U )
        {
            sprintf( buf, "Temperature: %d.%d C, Humidity: %d.%d %%RH\r\n",
                     ( int )data.temp_int, ( int )data.temp_dec,
                     ( int )data.humi_int, ( int )data.humi_dec );
        }
        else
        {
            sprintf( buf, "DHT11 read failed: %d\r\n", ( int )ret );
        }

        /* 通过互斥打印接口输出，避免与按键/串口反馈交错 */
        UART_Print( buf );
    }
}

/*********************************************END OF FILE**********************/
