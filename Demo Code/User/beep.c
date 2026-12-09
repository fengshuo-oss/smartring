#include "beep.h"

/* 硬件引脚配置 */
#define BEEP_GPIO_PORT    GPIOA
#define BEEP_GPIO_CLK     RCC_APB2Periph_GPIOA
#define BEEP_GPIO_PIN     GPIO_Pin_8

/*
 * SOS 节拍表：偶数下标为“响”，奇数下标为“停”，单位为 ms。
 * S(三短) -> O(三长) -> S(三短)，最后一项 0 表示播放结束。
 */
static const uint16_t s_sos_timing[18] =
{
    BEEP_DOT_MS,       BEEP_INTRA_GAP_MS,
    BEEP_DOT_MS,       BEEP_INTRA_GAP_MS,
    BEEP_DOT_MS,       BEEP_CHAR_GAP_MS,

    BEEP_DASH_MS,      BEEP_INTRA_GAP_MS,
    BEEP_DASH_MS,      BEEP_INTRA_GAP_MS,
    BEEP_DASH_MS,      BEEP_CHAR_GAP_MS,

    BEEP_DOT_MS,       BEEP_INTRA_GAP_MS,
    BEEP_DOT_MS,       BEEP_INTRA_GAP_MS,
    BEEP_DOT_MS,       0U
};

static volatile uint8_t s_beep_enable   = 0U;
static uint8_t          s_event_index   = 0U;
static uint32_t         s_event_start   = 0U;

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

    GPIO_InitStructure.GPIO_Pin   = BEEP_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(BEEP_GPIO_PORT, &GPIO_InitStructure);

    BEEP_Hardware_Off();           /* 上电默认静音，避免误响 */
    s_beep_enable = 0U;
    s_event_index = 0U;
}

/**
  * @brief  设置蜂鸣器状态
  * @param  state: 1 = 播放一遍 SOS；0 = 立即静音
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
        s_event_index = 0U;
        s_event_start = Board_GetTick();
        BEEP_Hardware_On();        /* 从第一个短音开始 */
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
  * @note   非阻塞状态机：播放一遍 SOS 后自动停止并静音
  */
void BEEP_Process(void)
{
    uint32_t now;

    if (s_beep_enable == 0U)
    {
        BEEP_Hardware_Off();
        return;
    }

    now = Board_GetTick();

    if ((uint32_t)(now - s_event_start) < s_sos_timing[s_event_index])
    {
        return;                    /* 当前节拍还未结束 */
    }

    s_event_index++;
    if (s_event_index >= 18U)
    {
        s_beep_enable = 0U;
        BEEP_Hardware_Off();       /* 一遍播放完毕 */
        return;
    }

    if ((s_event_index & 1U) == 0U)
        BEEP_Hardware_On();        /* 偶数下标：响 */
    else
        BEEP_Hardware_Off();       /* 奇数下标：停 */

    s_event_start = now;
}
