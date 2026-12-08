#include "stm32f10x.h"
#include "beep.h"

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  *
  * 功能说明：
  *   BEEP_Set(1)：蜂鸣器按“短短长”节奏循环响
  *   BEEP_Set(0)：蜂鸣器立即静音
  *
  *   需要其他控制方式（按键/串口等）时，只需在相应位置调用 BEEP_Set(0/1)。
  */
int main(void)
{
    BEEP_Init();

    /* 上电后开始播放：短-短-长，循环 */
    BEEP_Set(1);

    while (1)
    {
        BEEP_Process();
    }
}

/*********************************************END OF FILE**********************/
