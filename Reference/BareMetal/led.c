#include "led.h"

/* 硬件引脚配置 */
#define LED_PORT       GPIOB
#define LED_CLK        RCC_APB2Periph_GPIOB
#define LED_R_PIN      GPIO_Pin_5
#define LED_G_PIN      GPIO_Pin_0
#define LED_B_PIN      GPIO_Pin_1
#define LED_PINS       (LED_R_PIN | LED_G_PIN | LED_B_PIN)

/*
 * 红绿蓝亮灭序列：每个状态持续 500ms
 *   红亮 -> 全灭 -> 绿亮 -> 全灭 -> 蓝亮 -> 全灭 -> 循环
 * 数组元素：红、绿、蓝分量，1 = 点亮，0 = 熄灭
 */
static const uint8_t s_led_states[6][3] =
{
    {1U, 0U, 0U},   /* 红亮 */
    {0U, 0U, 0U},   /* 全灭 */
    {0U, 1U, 0U},   /* 绿亮 */
    {0U, 0U, 0U},   /* 全灭 */
    {0U, 0U, 1U},   /* 蓝亮 */
    {0U, 0U, 0U}    /* 全灭 */
};

#define LED_STATE_COUNT  (sizeof(s_led_states) / sizeof(s_led_states[0]))

static uint8_t  s_led_running = 0U;
static uint8_t  s_state_index = 0U;
static uint32_t s_last_change = 0U;

/**
  * @brief  设置 RGB 灯颜色（共阳，低电平点亮）
  */
void LED_SetColor(uint8_t red, uint8_t green, uint8_t blue)
{
    if (red)
        GPIO_ResetBits(LED_PORT, LED_R_PIN);
    else
        GPIO_SetBits(LED_PORT, LED_R_PIN);

    if (green)
        GPIO_ResetBits(LED_PORT, LED_G_PIN);
    else
        GPIO_SetBits(LED_PORT, LED_G_PIN);

    if (blue)
        GPIO_ResetBits(LED_PORT, LED_B_PIN);
    else
        GPIO_SetBits(LED_PORT, LED_B_PIN);
}

/**
  * @brief  熄灭全部 RGB 灯
  */
void LED_Off(void)
{
    GPIO_SetBits(LED_PORT, LED_PINS);
}

/**
  * @brief  初始化 RGB LED GPIO，上电默认熄灭
  */
void LED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(LED_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = LED_PINS;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_PORT, &GPIO_InitStructure);

    LED_Off();

    s_led_running = 0U;
    s_state_index = 0U;
    s_last_change = 0U;
}

/**
  * @brief  启动 500ms 红绿蓝亮灭循环（串口 '1'）
  */
void LED_Start(void)
{
    s_led_running = 1U;
    s_state_index = 0U;
    /* 以当前 SysTick 毫秒数为基准，第一个状态（红亮）保持 500ms */
    s_last_change = Board_GetTick();
    LED_SetColor(s_led_states[0][0],
                 s_led_states[0][1],
                 s_led_states[0][2]);
}

/**
  * @brief  停止循环并熄灭全部 RGB 灯（串口 '2'）
  */
void LED_Stop(void)
{
    s_led_running = 0U;
    LED_Off();
}

/**
  * @brief  K1：翻转启动 / 停止 500ms 红绿蓝亮灭循环
  */
void LED_ToggleRun(void)
{
    if (s_led_running)
    {
        LED_Stop();
    }
    else
    {
        LED_Start();
    }
}

uint8_t LED_IsRunning(void)
{
    return s_led_running;
}

/**
  * @brief  500ms 亮灭节奏处理，需在主循环中持续调用
  * @note   非阻塞：基于 SysTick 1ms 时基做时间比较，不占用 CPU 等待；
  *         时间戳按 500ms 整数倍推进，避免主循环繁忙造成相位漂移。
  */
void LED_Process(void)
{
    uint32_t now;
    uint32_t elapsed;

    if (s_led_running == 0U)
    {
        return;
    }

    now = Board_GetTick();
    elapsed = (uint32_t)(now - s_last_change);   /* 利用无符号减法自然处理 32 位溢出 */

    if (elapsed >= LED_BLINK_PERIOD_MS)
    {
        /* 精确到 500ms 的整数倍，而不是从“检测时刻”重新计时 */
        s_last_change += (elapsed / LED_BLINK_PERIOD_MS) * LED_BLINK_PERIOD_MS;

        s_state_index++;
        if (s_state_index >= LED_STATE_COUNT)
        {
            s_state_index = 0U;
        }

        LED_SetColor(s_led_states[s_state_index][0],
                     s_led_states[s_state_index][1],
                     s_led_states[s_state_index][2]);
    }
}

/*********************************************END OF FILE**********************/
