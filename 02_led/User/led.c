#include "led.h"

/* 硬件引脚配置 */
#define LED_PORT       GPIOB
#define LED_R_PIN      GPIO_Pin_5
#define LED_G_PIN      GPIO_Pin_0
#define LED_B_PIN      GPIO_Pin_1
#define LED_PINS       (LED_R_PIN | LED_G_PIN | LED_B_PIN)

/* 7 种颜色：红、绿、蓝分量，1 = 点亮，0 = 熄灭 */
static const uint8_t s_led_colors[7][3] =
{
    {0U, 1U, 0U},   /* 绿 */
    {1U, 0U, 0U},   /* 红 */
    {0U, 0U, 1U},   /* 蓝 */
    {1U, 1U, 0U},   /* 黄：红 + 绿 */
    {0U, 1U, 1U},   /* 青：绿 + 蓝 */
    {1U, 0U, 1U},   /* 品红：红 + 蓝 */
    {1U, 1U, 1U}    /* 白：红 + 绿 + 蓝 */
};

static uint8_t  s_color_index = 0U;
static uint32_t s_last_change = 0U;

/**
  * @brief  设置 RGB 灯颜色
  */
void LED_SetColor(uint8_t red, uint8_t green, uint8_t blue)
{
    if (red)
        GPIO_ResetBits(LED_PORT, LED_R_PIN);   /* 低电平点亮 */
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
  * @brief  初始化 RGB LED，上电立即显示绿色
  */
void LED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = LED_PINS;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_PORT, &GPIO_InitStructure);

    GPIO_SetBits(LED_PORT, LED_PINS);          /* 初始全灭 */

    s_color_index = 1U;                        /* 下一次切换到红色 */
    s_last_change = Board_GetTick();
    LED_SetColor(s_led_colors[0][0], s_led_colors[0][1], s_led_colors[0][2]);
}

/**
  * @brief  LED 颜色节奏处理，需在主循环中持续调用
  * @note   非阻塞：只判断时间是否到达，不会占用 CPU 等待
  */
void LED_Process(void)
{
    uint32_t now = Board_GetTick();

    if ((uint32_t)(now - s_last_change) >= LED_COLOR_PERIOD_MS)
    {
        s_last_change = now;
        LED_SetColor(s_led_colors[s_color_index][0],
                     s_led_colors[s_color_index][1],
                     s_led_colors[s_color_index][2]);

        s_color_index++;
        if (s_color_index >= 7U)
        {
            s_color_index = 0U;
        }
    }
}
