#include "usart.h"

/* 接收中断缓存：收到一个字符就置标志，主循环取走后清 0 */
static volatile uint8_t s_rx_flag  = 0U;
static volatile char    s_rx_byte  = 0;

/**
  * @brief  初始化 USART1：TX=PA9 复用推挽，RX=PA10 浮空输入，115200 8N1
  * @note   使能接收中断，优先级分组在 main.c 中已配置
  */
void USART1_Init(uint32_t baudrate)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* 开启 GPIOA、USART1、AFIO 时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA |
                           RCC_APB2Periph_USART1 |
                           RCC_APB2Periph_AFIO, ENABLE);

    /* PA9：USART1_TX，复用功能推挽输出 */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* PA10：USART1_RX，浮空输入 */
    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    USART_InitStructure.USART_BaudRate            = baudrate;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Tx | USART_Mode_Rx;
    USART_Init(USART1, &USART_InitStructure);

    /* NVIC：使能 USART1 接收中断 */
    NVIC_InitStructure.NVIC_IRQChannel                   = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x01;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0x03;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
    USART_Cmd(USART1, ENABLE);

    s_rx_flag = 0U;
    s_rx_byte = 0;
}

/**
  * @brief  发送一个字符（char 型）
  */
void USART1_SendByte(char ch)
{
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET)
    {
    }
    USART_SendData(USART1, (uint16_t)ch);
}

/**
  * @brief  发送字符串
  */
void USART1_SendString(const char *str)
{
    while (*str != '\0')
    {
        USART1_SendByte(*str);
        str++;
    }
}

/**
  * @brief  读取中断接收到的一个字符
  * @retval 1: 收到新字符，数据写入 *ch；0: 暂无数据
  */
uint8_t USART1_GetChar(char *ch)
{
    if (s_rx_flag != 0U)
    {
        *ch = s_rx_byte;
        s_rx_flag = 0U;
        return 1U;
    }
    return 0U;
}

/**
  * @brief  USART1 中断服务函数：接收上位机字符
  */
void USART1_IRQHandler(void)
{
    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)
    {
        s_rx_byte = (char)USART_ReceiveData(USART1);
        s_rx_flag = 1U;
        USART_ClearITPendingBit(USART1, USART_IT_RXNE);
    }
}

/**
  * @brief  printf 重定向到 USART1
  */
int fputc(int ch, FILE *f)
{
    USART1_SendByte((char)ch);
    return ch;
}
