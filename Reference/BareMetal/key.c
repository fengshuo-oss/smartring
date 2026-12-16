#include "key.h"

/*
 * 按键事件标志：EXTI 中断里置位，主循环读取后清零。
 * volatile 保证在中断与主循环之间的可见性。
 */
static volatile uint8_t  s_key1_event = 0U;
static volatile uint8_t  s_key2_event = 0U;

/* 上一次有效按键的时间戳（ms），用于非阻塞消抖 */
static volatile uint32_t s_key1_last_tick = 0U;
static volatile uint32_t s_key2_last_tick = 0U;

/**
  * @brief  配置 EXTI 线路：PA0 -> Line0，PC13 -> Line13，上升沿触发
  */
static void KEY_EXTI_Init(void)
{
    EXTI_InitTypeDef EXTI_InitStructure;

    /* 把 GPIO 引脚映射到 EXTI 线路（AFIO 时钟在 KEY_Init 中已开启） */
    GPIO_EXTILineConfig(KEY1_EXTI_PORT, KEY1_EXTI_PIN);
    GPIO_EXTILineConfig(KEY2_EXTI_PORT, KEY2_EXTI_PIN);

    EXTI_InitStructure.EXTI_Line    = KEY1_EXTI_LINE | KEY2_EXTI_LINE;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;   /* 按下为高电平 */
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);
}

/**
  * @brief  配置 NVIC：使能 EXTI0 与 EXTI15_10 两个中断通道
  */
static void KEY_NVIC_Init(void)
{
    NVIC_InitTypeDef NVIC_InitStructure;

    /* 优先级分组在 main.c 系统初始化阶段统一配置（2 位抢占 + 2 位响应） */

    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x01;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;

    NVIC_InitStructure.NVIC_IRQChannel = KEY1_EXTI_IRQ;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x01;
    NVIC_Init(&NVIC_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel = KEY2_EXTI_IRQ;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x02;
    NVIC_Init(&NVIC_InitStructure);
}

/**
  * @brief  初始化按键：GPIO + AFIO + EXTI + NVIC
  * @note   需在 SysTick_Config() 之后调用，因为中断消抖用到 1ms 系统时基
  */
void KEY_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* GPIO 与 AFIO 时钟，AFIO 用于 EXTI 线路映射 */
    RCC_APB2PeriphClockCmd(KEY1_CLK | KEY2_CLK | RCC_APB2Periph_AFIO, ENABLE);

    /* 外部已有 4.7K 下拉，配置浮空输入即可 */
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;

    GPIO_InitStructure.GPIO_Pin = KEY1_PIN;
    GPIO_Init(KEY1_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KEY2_PIN;
    GPIO_Init(KEY2_PORT, &GPIO_InitStructure);

    KEY_EXTI_Init();
    KEY_NVIC_Init();

    /* 清掉配置阶段残留的挂起位，避免一上电就误进中断 */
    EXTI_ClearITPendingBit(KEY1_EXTI_LINE);
    EXTI_ClearITPendingBit(KEY2_EXTI_LINE);

    s_key1_event = 0U;
    s_key2_event = 0U;
    s_key1_last_tick = Board_GetTick();
    s_key2_last_tick = s_key1_last_tick;
}

/**
  * @brief  K1 外部中断服务函数：PA0 -> EXTI_Line0 -> EXTI0_IRQn
  */
void EXTI0_IRQHandler(void)
{
    uint32_t now;

    if (EXTI_GetITStatus(KEY1_EXTI_LINE) != RESET)
    {
        now = Board_GetTick();
        /* 20ms 内的重复沿视为按键抖动，忽略 */
        if ((uint32_t)(now - s_key1_last_tick) >= KEY_DEBOUNCE_MS)
        {
            s_key1_last_tick = now;
            s_key1_event = 1U;
        }
        /* 必须清挂起位，否则会反复进入中断 */
        EXTI_ClearITPendingBit(KEY1_EXTI_LINE);
    }
}

/**
  * @brief  K2 外部中断服务函数：PC13 -> EXTI_Line13 -> EXTI15_10_IRQn
  * @note   EXTI_Line10 ~ Line15 共用这个中断向量，这里只处理 Line13
  */
void EXTI15_10_IRQHandler(void)
{
    uint32_t now;

    if (EXTI_GetITStatus(KEY2_EXTI_LINE) != RESET)
    {
        now = Board_GetTick();
        if ((uint32_t)(now - s_key2_last_tick) >= KEY_DEBOUNCE_MS)
        {
            s_key2_last_tick = now;
            s_key2_event = 1U;
        }
        EXTI_ClearITPendingBit(KEY2_EXTI_LINE);
    }
}

uint8_t KEY_ReadKey1(void)
{
    uint8_t event = s_key1_event;
    s_key1_event = 0U;
    return event;
}

uint8_t KEY_ReadKey2(void)
{
    uint8_t event = s_key2_event;
    s_key2_event = 0U;
    return event;
}
