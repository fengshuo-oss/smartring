#include "KEY_task.h"
#include "app_task.h"
#include "LED_task.h"
#include "BEEP_task.h"

/* ---------------- 按键 GPIO / EXTI 映射 ---------------- */
#define KEY1_PORT          GPIOA
#define KEY1_CLK           RCC_APB2Periph_GPIOA
#define KEY1_PIN           GPIO_Pin_0
#define KEY2_PORT          GPIOC
#define KEY2_CLK           RCC_APB2Periph_GPIOC
#define KEY2_PIN           GPIO_Pin_13

#define KEY1_EXTI_LINE     EXTI_Line0
#define KEY1_EXTI_PORT     GPIO_PortSourceGPIOA
#define KEY1_EXTI_PIN      GPIO_PinSource0

#define KEY2_EXTI_LINE     EXTI_Line13
#define KEY2_EXTI_PORT     GPIO_PortSourceGPIOC
#define KEY2_EXTI_PIN      GPIO_PinSource13

/* 消抖时间戳，单位：FreeRTOS tick（不是裸机的 Board_GetTick） */
static TickType_t s_key1_last_tick = 0U;
static TickType_t s_key2_last_tick = 0U;

/**
  * @brief  配置 EXTI 线路：PA0 -> Line0，PC13 -> Line13，上升沿触发
  */
static void KEY_EXTI_Init( void )
{
    EXTI_InitTypeDef EXTI_InitStructure;

    GPIO_EXTILineConfig( KEY1_EXTI_PORT, KEY1_EXTI_PIN );
    GPIO_EXTILineConfig( KEY2_EXTI_PORT, KEY2_EXTI_PIN );

    EXTI_InitStructure.EXTI_Line    = KEY1_EXTI_LINE | KEY2_EXTI_LINE;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init( &EXTI_InitStructure );
}

/**
  * @brief  配置 NVIC
  * @note   ★抢占优先级改为 6：必须 >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY(5)，
  *         否则 ISR 里调用 xTaskNotifyFromISR() 会触发 configASSERT。
  *         main.c 使用 NVIC_PriorityGroup_4，子优先级参数被忽略。
  */
static void KEY_NVIC_Init( void )
{
    NVIC_InitTypeDef NVIC_InitStructure;

    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 6;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;

    NVIC_InitStructure.NVIC_IRQChannel = EXTI0_IRQn;
    NVIC_Init( &NVIC_InitStructure );

    NVIC_InitStructure.NVIC_IRQChannel = EXTI15_10_IRQn;
    NVIC_Init( &NVIC_InitStructure );
}

/**
  * @brief  初始化按键：GPIO + AFIO + EXTI + NVIC
  */
void KEY_Task_Init( void )
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd( KEY1_CLK | KEY2_CLK | RCC_APB2Periph_AFIO, ENABLE );

    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;

    GPIO_InitStructure.GPIO_Pin = KEY1_PIN;
    GPIO_Init( KEY1_PORT, &GPIO_InitStructure );

    GPIO_InitStructure.GPIO_Pin = KEY2_PIN;
    GPIO_Init( KEY2_PORT, &GPIO_InitStructure );

    KEY_EXTI_Init();
    KEY_NVIC_Init();

    EXTI_ClearITPendingBit( KEY1_EXTI_LINE );
    EXTI_ClearITPendingBit( KEY2_EXTI_LINE );

    s_key1_last_tick = 0U;
    s_key2_last_tick = 0U;
}

/**
  * @brief  K1 外部中断：PA0 -> EXTI0_IRQn
  *         ★由“置 volatile 标志”改为“发任务通知”
  */
void EXTI0_IRQHandler( void )
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    if ( EXTI_GetITStatus( KEY1_EXTI_LINE ) != RESET )
    {
        if ( g_keyTaskHandle != NULL )
        {
            xTaskNotifyFromISR( g_keyTaskHandle,
                                KEY1_EVENT_BIT,
                                eSetBits,
                                &xHigherPriorityTaskWoken );
        }

        EXTI_ClearITPendingBit( KEY1_EXTI_LINE );
        portYIELD_FROM_ISR( xHigherPriorityTaskWoken );
    }
}

/**
  * @brief  K2 外部中断：PC13 -> EXTI15_10_IRQn（Line10~15 共用）
  */
void EXTI15_10_IRQHandler( void )
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    if ( EXTI_GetITStatus( KEY2_EXTI_LINE ) != RESET )
    {
        if ( g_keyTaskHandle != NULL )
        {
            xTaskNotifyFromISR( g_keyTaskHandle,
                                KEY2_EVENT_BIT,
                                eSetBits,
                                &xHigherPriorityTaskWoken );
        }

        EXTI_ClearITPendingBit( KEY2_EXTI_LINE );
        portYIELD_FROM_ISR( xHigherPriorityTaskWoken );
    }
}

/**
  * @brief 【★关键改动点】按键任务入口：替代裸机主循环里的
  *        if (KEY_ReadKey1()) LED_ToggleRun();  if (KEY_ReadKey2()) BEEP_Toggle();
  * @note  无按键时永久阻塞（portMAX_DELAY），CPU 让给 LED/UART/DHT11 任务。
  */
void KEY_Task( void *argument )
{
    uint32_t events;

    ( void )argument;

    for ( ;; )
    {
        /* 退出时自动清除已处理的事件位，避免同一事件被重复处理 */
        if ( xTaskNotifyWait( 0UL, KEY_EVENT_BITS, &events, portMAX_DELAY ) == pdTRUE )
        {
            /* ---------- K1：翻转 RGB LED 循环 ---------- */
            if ( ( events & KEY1_EVENT_BIT ) != 0U )
            {
                TickType_t now = xTaskGetTickCount();

                /* 20ms 消抖：用 RTOS tick 代替裸机 Board_GetTick() */
                if ( ( TickType_t )( now - s_key1_last_tick ) >= pdMS_TO_TICKS( KEY_DEBOUNCE_MS ) )
                {
                    s_key1_last_tick = now;
                    xTaskNotify( g_ledTaskHandle,
                                 ( LED_CMD_TOGGLE | APP_SRC_KEY ),
                                 eSetValueWithOverwrite );
                }
            }

            /* ---------- K2：翻转蜂鸣器 ---------- */
            if ( ( events & KEY2_EVENT_BIT ) != 0U )
            {
                TickType_t now = xTaskGetTickCount();

                if ( ( TickType_t )( now - s_key2_last_tick ) >= pdMS_TO_TICKS( KEY_DEBOUNCE_MS ) )
                {
                    s_key2_last_tick = now;
                    xTaskNotify( g_beepTaskHandle,
                                 ( BEEP_CMD_TOGGLE | APP_SRC_KEY ),
                                 eSetValueWithOverwrite );
                }
            }
        }
    }
}

/*********************************************END OF FILE**********************/
