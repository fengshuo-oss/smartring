#include "dht11.h"

#define DHT_PORT   GPIOE
#define DHT_PIN    GPIO_Pin_6

#define DWT_CTRL   (*(volatile uint32_t *)0xE0001000u)
#define DWT_CYCCNT (*(volatile uint32_t *)0xE0001004u)
#define US_TICKS   (SystemCoreClock / 1000000u)

static void Delay_us(uint32_t us)
{
    uint32_t start = DWT_CYCCNT;
    uint32_t ticks = us * US_TICKS;
    while ((uint32_t)(DWT_CYCCNT - start) < ticks)
    {
    }
}

static void Pin_Output(void)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin = DHT_PIN;
    g.GPIO_Mode = GPIO_Mode_Out_OD;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT_PORT, &g);
}

static void Pin_Input(void)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin = DHT_PIN;
    g.GPIO_Mode = GPIO_Mode_IPU;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT_PORT, &g);
}

static uint8_t Wait_Level(uint8_t level, uint32_t timeout_us)
{
    uint32_t start = DWT_CYCCNT;
    uint32_t limit = timeout_us * US_TICKS;
    while ((uint32_t)(DWT_CYCCNT - start) < limit)
    {
        if ((GPIO_ReadInputDataBit(DHT_PORT, DHT_PIN) != 0u) == level)
        {
            return 1u;
        }
    }
    return 0u;
}

void DHT11_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOE, ENABLE);
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT_CYCCNT = 0u;
    DWT_CTRL |= 1u;

    Pin_Output();
    GPIO_SetBits(DHT_PORT, DHT_PIN);
}

uint8_t DHT11_Read(DHT11_Data *data)
{
    uint8_t bytes[5] = {0};
    uint8_t i, j;

    Pin_Output();
    GPIO_ResetBits(DHT_PORT, DHT_PIN);
    Delay_us(20000);
    GPIO_SetBits(DHT_PORT, DHT_PIN);
    Delay_us(30);
    Pin_Input();

    if (!Wait_Level(0u, 200u)) return 1u;
    if (!Wait_Level(1u, 200u)) return 1u;

    for (i = 0; i < 5u; i++)
    {
        for (j = 0; j < 8u; j++)
        {
            if (!Wait_Level(0u, 150u)) return 2u;
            if (!Wait_Level(1u, 150u)) return 2u;
            Delay_us(40);
            bytes[i] = (uint8_t)(bytes[i] << 1);
            if (GPIO_ReadInputDataBit(DHT_PORT, DHT_PIN) != 0u)
            {
                bytes[i] |= 1u;
            }
        }
    }

    if (bytes[4] != (uint8_t)(bytes[0] + bytes[1] + bytes[2] + bytes[3]))
    {
        return 3u;
    }

    data->humi_int = bytes[0];
    data->humi_dec = bytes[1];
    data->temp_int = bytes[2];
    data->temp_dec = bytes[3];
    return 0u;
}
