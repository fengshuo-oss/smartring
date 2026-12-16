#include "stm32f10x.h"
#include "usart.h"
#include "dht11.h"

static volatile uint32_t s_ms_ticks = 0U;

uint32_t Board_GetTick(void)
{
    return s_ms_ticks;
}

void SysTick_Handler(void)
{
    s_ms_ticks++;
}

static void Delay_ms(uint32_t ms)
{
    uint32_t start = s_ms_ticks;
    while ((uint32_t)(s_ms_ticks - start) < ms)
    {
    }
}

int main(void)
{
    DHT11_Data data;
    uint8_t ret;

    SysTick_Config(SystemCoreClock / 1000U);
    USART1_Init(USART1_BAUDRATE);
    DHT11_Init();

    Delay_ms(1000U);
    printf("\r\nDHT11 ready (PE6), USART1 115200\r\n");

    while (1)
    {
        ret = DHT11_Read(&data);
        if (ret == 0U)
        {
            printf("Temperature: %d.%d C, Humidity: %d.%d %%RH\r\n",
                   data.temp_int, data.temp_dec, data.humi_int, data.humi_dec);
        }
        else
        {
            printf("DHT11 read failed: %d\r\n", ret);
        }
        Delay_ms(2000U);
    }
}
