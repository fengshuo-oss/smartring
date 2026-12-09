#include "key.h"

/*
 * 按键状态结构：
 *   last_raw     上一次读取的原始电平
 *   stable       消抖后的稳定电平
 *   prev_stable  上一次的稳定电平（用于边沿判断）
 *   debounce     消抖计数器
 */
typedef struct
{
    uint8_t  last_raw;
    uint8_t  stable;
    uint8_t  prev_stable;
    uint16_t debounce;
} KeyState_t;

static KeyState_t s_key1 = {0U, 0U, 0U, 0U};
static KeyState_t s_key2 = {0U, 0U, 0U, 0U};

static volatile uint8_t s_key1_event = 0U;
static volatile uint8_t s_key2_event = 0U;

/**
  * @brief  初始化按键状态，避免上电时误判为按下
  */
static void Key_InitState(KeyState_t *key, GPIO_TypeDef *port, uint16_t pin)
{
    key->last_raw = (GPIO_ReadInputDataBit(port, pin) == Bit_SET) ? 1U : 0U;
    key->stable = key->last_raw;
    key->prev_stable = key->last_raw;
    key->debounce = KEY_DEBOUNCE_MS;
}

/**
  * @brief  读取按键状态，返回 1 表示检测到一个新的按下事件（上升沿）
  */
static uint8_t Key_ReadEdge(KeyState_t *key, GPIO_TypeDef *port, uint16_t pin)
{
    uint8_t raw;
    uint8_t pressed = 0U;

    raw = (GPIO_ReadInputDataBit(port, pin) == Bit_SET) ? 1U : 0U;

    if (raw != key->last_raw)
    {
        key->last_raw = raw;
        key->debounce = 0U;
    }
    else if (key->debounce < KEY_DEBOUNCE_MS)
    {
        key->debounce++;
        if (key->debounce >= KEY_DEBOUNCE_MS)
        {
            key->stable = raw;
            if ((key->stable == 1U) && (key->prev_stable == 0U))
            {
                pressed = 1U;
            }
            key->prev_stable = key->stable;
        }
    }

    return pressed;
}

/**
  * @brief  初始化两个按键 GPIO（浮空输入，外部已下拉）
  */
void KEY_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(KEY1_CLK | KEY2_CLK, ENABLE);

    /* K1 / K2：外部电路已下拉到 GND，按下接 3V3，配置浮空输入 */
    GPIO_InitStructure.GPIO_Pin   = KEY1_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(KEY1_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KEY2_PIN;
    GPIO_Init(KEY2_PORT, &GPIO_InitStructure);

    Key_InitState(&s_key1, KEY1_PORT, KEY1_PIN);
    Key_InitState(&s_key2, KEY2_PORT, KEY2_PIN);

    s_key1_event = 0U;
    s_key2_event = 0U;
}

/**
  * @brief  按键扫描，需在主循环中持续调用
  */
void KEY_Process(void)
{
    if (Key_ReadEdge(&s_key1, KEY1_PORT, KEY1_PIN) != 0U)
    {
        s_key1_event = 1U;
    }

    if (Key_ReadEdge(&s_key2, KEY2_PORT, KEY2_PIN) != 0U)
    {
        s_key2_event = 1U;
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
