#include "beep.h"

/* 蜂鸣器引脚定义：PA8 */
#define BEEP_GPIO_PORT        GPIOA
#define BEEP_GPIO_CLK         RCC_APB2Periph_GPIOA
#define BEEP_GPIO_PIN         GPIO_Pin_8

/* 蜂鸣器使能标志：1 = 播放“短短长”，0 = 静音 */
static volatile uint8_t s_beep_enable = 0;

/**
 * @brief  毫秒级延时，使用 SysTick 查询方式（不占用中断）
 * @note   在延时过程中如果 BEEP_Set(0) 被调用，会立即退出延时
 */
static void BEEP_Delay_ms(uint32_t ms)
{
    if (ms == 0U)
    {
        return;
    }

    SysTick->LOAD = (uint32_t)(SystemCoreClock / 1000UL) - 1UL;
    SysTick->VAL = 0UL;
    SysTick->CTRL = SysTick_CTRL_ENABLE_Msk;

    while (ms > 0U)
    {
        /* 等待 1ms 计数溢出 */
        while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0U)
        {
            if (s_beep_enable == 0U)
            {
                SysTick->CTRL = 0UL;
                return;
            }
        }
        ms--;
    }

    SysTick->CTRL = 0UL;
}

/**
 * @brief  蜂鸣器底层：响（PA8 输出高电平）
 */
static void BEEP_Hardware_On(void)
{
    GPIO_SetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN);
}

/**
 * @brief  蜂鸣器底层：静音（PA8 输出低电平）
 */
static void BEEP_Hardware_Off(void)
{
    GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN);
}

/**
 * @brief  初始化蜂鸣器 GPIO
 */
void BEEP_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin = BEEP_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(BEEP_GPIO_PORT, &GPIO_InitStructure);

    /* 上电默认静音，避免误响 */
    BEEP_Hardware_Off();
    s_beep_enable = 0U;
}

/**
 * @brief  设置蜂鸣器状态
 * @param  state: 1 = 按“短短长”节奏响；0 = 静音
 */
void BEEP_Set(uint8_t state)
{
    s_beep_enable = (state != 0U) ? 1U : 0U;

    if (s_beep_enable == 0U)
    {
        BEEP_Hardware_Off();
    }
}

/**
 * @brief  读取当前蜂鸣器使能状态
 */
uint8_t BEEP_GetState(void)
{
    return s_beep_enable;
}

/**
 * @brief  蜂鸣器节奏处理，需在主循环中持续调用
 * @note   “短短长”循环：
 *         短响 -> 停 -> 短响 -> 停 -> 长响 -> 停，然后重复
 *         任意时刻调用 BEEP_Set(0) 都会退出循环并静音
 */
void BEEP_Process(void)
{
    if (s_beep_enable == 0U)
    {
        BEEP_Hardware_Off();
        return;
    }

    while (s_beep_enable != 0U)
    {
        /* 第 1 声：短响 */
        BEEP_Hardware_On();
        BEEP_Delay_ms(BEEP_SHORT_ON_MS);
        if (s_beep_enable == 0U) break;

        BEEP_Hardware_Off();
        BEEP_Delay_ms(BEEP_GAP_MS);
        if (s_beep_enable == 0U) break;

        /* 第 2 声：短响 */
        BEEP_Hardware_On();
        BEEP_Delay_ms(BEEP_SHORT_ON_MS);
        if (s_beep_enable == 0U) break;

        BEEP_Hardware_Off();
        BEEP_Delay_ms(BEEP_GAP_MS);
        if (s_beep_enable == 0U) break;

        /* 第 3 声：长响 */
        BEEP_Hardware_On();
        BEEP_Delay_ms(BEEP_LONG_ON_MS);
        if (s_beep_enable == 0U) break;

        BEEP_Hardware_Off();
        BEEP_Delay_ms(BEEP_CYCLE_GAP_MS);
    }

    /* 退出时确保静音 */
    BEEP_Hardware_Off();
}
