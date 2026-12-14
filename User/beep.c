#include "beep.h"

/* 硬件引脚配置 */
#define BEEP_GPIO_PORT    GPIOA
#define BEEP_GPIO_CLK     RCC_APB2Periph_GPIOA
#define BEEP_GPIO_PIN     GPIO_Pin_8

/* 蜂鸣器开关状态：1 = 长响，0 = 静音 */
static volatile uint8_t s_beep_enable = 0U;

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
  * @brief  初始化蜂鸣器 GPIO，上电默认静音
  */
void BEEP_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = BEEP_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(BEEP_GPIO_PORT, &GPIO_InitStructure);

    BEEP_Hardware_Off();
    s_beep_enable = 0U;
}

/**
  * @brief  设置蜂鸣器开关（长响 / 静音）
  * @param  state: 1 = 持续响；0 = 静音
  */
void BEEP_Set(uint8_t state)
{
    if (state == 0U)
    {
        s_beep_enable = 0U;
        BEEP_Hardware_Off();
    }
    else
    {
        s_beep_enable = 1U;
        BEEP_Hardware_On();
    }
}

/**
  * @brief  读取当前蜂鸣器开关状态
  */
uint8_t BEEP_GetState(void)
{
    return s_beep_enable;
}

/**
  * @brief  翻转蜂鸣器开关：按一次响，再按一次停
  */
void BEEP_Toggle(void)
{
    BEEP_Set((s_beep_enable == 0U) ? 1U : 0U);
}
