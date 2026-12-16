# STM32 裸机工程 → FreeRTOS 移植对照说明

> 工程：野火指南者 STM32F103VET6（STM32F103ZE 目标），Keil MDK / ARMCC V5.05
> 移植内核：**FreeRTOS Kernel V10.5.1（MIT）**，移植层 `RVDS/ARM_CM3`，堆管理 `heap_4.c`
> 编译结果：**0 Error(s), 0 Warning(s)**；Code=15204, RO=596, RW=180, ZI=13516 字节
> 可直接烧录文件：`FreeRTOS_DHT11_PE6_USART1_115200.hex`

---

## 一、一句话总结改造

| 维度 | 裸机版 | FreeRTOS 版 |
| --- | --- | --- |
| 调度者 | `main.c` 的 `while(1)` 顺序轮询 | FreeRTOS 内核（抢占 + 时间片） |
| 时基 | 自己写 `SysTick_Handler` + `Board_GetTick()` + `Delay_ms()` | 内核 SysTick，业务用 `vTaskDelay` / `vTaskDelayUntil` |
| 并发模型 | 单线程状态机，任何一处阻塞全系统卡死 | 5 个独立任务，阻塞时自动让出 CPU |
| 事件传递 | `volatile` 全局标志位 | 任务通知（task notification）+ 队列 + 互斥锁 |
| 模块文件 | `led.c / beep.c / key.c / usart.c / dht11.c` | `LED_task.c / BEEP_task.c / KEY_task.c / UART_task.c / DHT11_task.c` + `task.c` |
| 中断向量 | 用户自己定义 `SysTick_Handler` | `port.c` 提供 SVC/PendSV/SysTick，用户不得重复定义 |

---

## 二、目录结构变化

```
Demo_Code/
├── FreeRTOS/                       ★ 新增：内核 + 配置 + 许可证
│   ├── LICENSE.md                  FreeRTOS 官方 MIT 许可原文
│   ├── README.md                   组件来源与商用合规说明
│   ├── Config/FreeRTOSConfig.h     ★ 本工程定制配置（10ms 时间片）
│   └── Source/                     内核源码（tasks/queue/list/timers...）
│       ├── portable/RVDS/ARM_CM3/  Keil Cortex-M3 移植层
│       └── portable/MemMang/heap_4.c
├── User/
│   ├── main.c                      ★ 重写：只初始化 + 创建主任务 + 启动调度器
│   ├── task.c / app_task.h         ★ 新增：主任务创建 5 个子任务
│   ├── LED_task.c / .h             ← led.c 改名 + 任务化
│   ├── BEEP_task.c / .h            ← beep.c 改名 + 任务化
│   ├── KEY_task.c / .h             ← key.c 改名 + 任务化
│   ├── UART_task.c / .h            ← usart.c 改名 + 任务化
│   └── DHT11_task.c / .h           ← dht11.c 改名 + 任务化
├── Reference/BareMetal/            ★ 新增：旧裸机源码归档（不参与编译，供对照）
│   ├── led.c / beep.c / key.c / usart.c / dht11.c（含 .h）
│   ├── main_04all_裸机版.c         完整 5 模块综合版 main.c（K1/K2 + 串口命令）
│   └── main_DHT11_裸机版.c         改造前当前 main.c（只做 DHT11 周期打印）
└── Project/RVMDK（uv4）/iSO-STM32.uvprojx   ★ 更新：新增 3 个 FreeRTOS 分组 + 头文件路径
```

> 说明：旧 BSP 文件没有删除而是移到 `Reference/BareMetal/`，方便你逐行对照；它们**不在 Keil 工程里**，不会参与编译。

---

## 三、关键改动逐项对照

### 3.1 `main.c`：大循环 → 三行式入口

**裸机版**（`Reference/BareMetal/main_04all_裸机版.c`）：

```c
static volatile uint32_t s_ms_ticks = 0U;
uint32_t Board_GetTick(void) { return s_ms_ticks; }
void SysTick_Handler(void) { s_ms_ticks++; }       // ★自己接管 SysTick
static void Delay_ms(uint32_t ms) { ... }          // ★自己写阻塞延时

int main(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    SysTick_Config(SystemCoreClock / 1000U);
    KEY_Init(); LED_Init(); BEEP_Init(); USART1_Init(USART1_BAUDRATE);
    while (1)                                       // ★唯一的任务调度器
    {
        if (KEY_ReadKey1())  { LED_ToggleRun(); ... }
        if (KEY_ReadKey2())  { BEEP_Toggle();  ... }
        if (USART1_GetChar(&cmd)) USART_CommandProcess(cmd);
        LED_Process();                              // 必须 constantly 被调用
        DHT11_Read(&data); Delay_ms(2000);          // 一处阻塞，全体停摆
    }
}
```

**FreeRTOS 版**（`User/main.c`）：

```c
int main(void)
{
    /* ① 硬件初始化 */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);   // ★Group_2 → Group_4
    LED_Task_Init(); BEEP_Task_Init(); KEY_Task_Init();
    UART_Task_Init(USART1_BAUDRATE); DHT11_Task_Init();

    /* ② 创建主任务（主任务再创建 5 个业务子任务） */
    App_TaskCreate();

    /* ③ 启动调度器，从此不再返回 */
    vTaskStartScheduler();
    for (;;) {}
}
```

**要点**
1. `SysTick_Handler` / `Board_GetTick` / `Delay_ms` **全部删除**——它们由内核 `port.c` 与 `vTaskDelay()` 取代。
2. **NVIC 必须改成 `NVIC_PriorityGroup_4`**（4 位全部为抢占优先级）。原来 Group_2 有 2 位子优先级，会破坏 FreeRTOS 的 `BASEPRI` 掩中断机制。
3. 所有外设 ISR 的抢占优先级设为 **6**（≥ `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY = 5`），才能在 ISR 里调用 `xxxFromISR()` API。

---

### 3.2 系统时基与延时

| 用途 | 裸机 | FreeRTOS |
| --- | --- | --- |
| 1ms/10ms 时基 | `SysTick_Config(SystemCoreClock/1000)` + 自维护计数 | 内核 `vPortSetupTimerInterrupt()`，`configTICK_RATE_HZ = 100` |
| 500ms LED 节奏 | `Board_GetTick()` 比较时间戳 + 状态机 | `xTaskNotifyWait(..., pdMS_TO_TICKS(500), ...)` 超时推进 |
| 2000ms DHT11 周期 | `Delay_ms(2000)` 忙等 | `vTaskDelayUntil(..., pdMS_TO_TICKS(2000))` 阻塞 |
| 20ms 按键消抖 | ISR 里 `Board_GetTick()` 比较 | 任务里 `xTaskGetTickCount()` 比较 |

**关键收益**：裸机 `Delay_ms()` 是 `while` 空转，CPU 100% 被占用；RTOS 的 `vTaskDelay()` 会把任务置为**阻塞态**并触发任务切换，CPU 立刻交给别的任务。

---

### 3.3 LED 模块 → `LED_task`

**裸机**：`LED_Process()` 必须被主循环不断调用，靠 `s_last_change` 时间戳推进 6 个状态。

```c
void LED_Process(void) {
    now = Board_GetTick();
    if ((now - s_last_change) >= 500) {
        s_last_change += 500;
        s_state_index++;  LED_SetColor(...);
    }
}
```

**RTOS**（`User/LED_task.c`）：

```c
void LED_Task(void *argument)
{
    for (;;)
    {
        /* 运行时 500ms 超时；停止时 portMAX_DELAY 永久阻塞 */
        waitTicks = s_led_running ? pdMS_TO_TICKS(500) : portMAX_DELAY;

        if (xTaskNotifyWait(0, 0xFFFFFFFF, &notifyValue, waitTicks) == pdTRUE)
        {
            /* 收到 K1 / 串口命令 → 启动 / 停止 / 翻转 */
            ...
        }
        else if (s_led_running)
        {
            s_state_index = (s_state_index + 1) % LED_STATE_COUNT;  /* 500ms 到点换色 */
            LED_SetColor(...);
        }
    }
}
```

**要点**：一个 `xTaskNotifyWait` 同时完成“等命令”和“计时”两件事；停止时任务彻底阻塞，不再消耗任何 CPU。

---

### 3.4 蜂鸣器模块 → `BEEP_task`

**裸机**：`BEEP_Toggle()` 由主循环调用，纯同步。

**RTOS**（`User/BEEP_task.c`）：

```c
void BEEP_Task(void *argument)
{
    for (;;)
    {
        /* 永久阻塞，只有 K2 / 串口命令能唤醒 */
        if (xTaskNotifyWait(0, 0xFFFFFFFF, &notifyValue, portMAX_DELAY) == pdTRUE)
        {
            command = notifyValue & APP_CMD_MASK;
            source  = notifyValue & APP_SRC_MASK;
            switch (command) {
                case BEEP_CMD_ON:     s_beep_enable = 1; BEEP_Hardware_On();  break;
                case BEEP_CMD_OFF:    s_beep_enable = 0; BEEP_Hardware_Off(); break;
                case BEEP_CMD_TOGGLE: s_beep_enable ^= 1; /* ... */          break;
            }
            BEEP_Task_PrintState(source);   /* 打印与裸机完全相同的反馈文字 */
        }
    }
}
```

**要点**：典型的**事件驱动型任务**——没有事件时 0% CPU，非常适合 buzzer/继电器这类低频外设。

---

### 3.5 按键模块 → `KEY_task`

**裸机**：中断里置标志 → 主循环轮询。

```c
/* key.c */
void EXTI0_IRQHandler(void) {
    if (...>= KEY_DEBOUNCE_MS) s_key1_event = 1U;   // volatile 标志
}
/* main.c while(1) */
if (KEY_ReadKey1()) { LED_ToggleRun(); ... }
```

**RTOS**（`User/KEY_task.c`）：中断里直接**通知任务**，任务里消抖并分发命令。

```c
/* ① ISR：只做通知，不做业务 */
void EXTI0_IRQHandler(void)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    if (EXTI_GetITStatus(KEY1_EXTI_LINE) != RESET)
    {
        xTaskNotifyFromISR(g_keyTaskHandle, KEY1_EVENT_BIT, eSetBits,
                           &xHigherPriorityTaskWoken);
        EXTI_ClearITPendingBit(KEY1_EXTI_LINE);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}

/* ② 任务：消抖 + 分发 */
void KEY_Task(void *argument)
{
    for (;;)
    {
        xTaskNotifyWait(0, KEY_EVENT_BITS, &events, portMAX_DELAY);
        if (events & KEY1_EVENT_BIT) {
            now = xTaskGetTickCount();
            if ((now - s_key1_last_tick) >= pdMS_TO_TICKS(20)) {
                s_key1_last_tick = now;
                xTaskNotify(g_ledTaskHandle, LED_CMD_TOGGLE | APP_SRC_KEY,
                            eSetValueWithOverwrite);
            }
        }
        /* K2 同理 → BEEP_CMD_TOGGLE */
    }
}
```

**要点**
- `volatile` 标志位被任务通知取代——通知是**核对象**，带唤醒能力，不需要轮询。
- ISR 抢占优先级必须从 1 改成 **6**，否则在 ISR 调 FreeRTOS API 会触发 `configASSERT`。

---

### 3.6 串口模块 → `UART_task`

**裸机**：中断置 `s_rx_flag` → 主循环 `USART1_GetChar()` 取字符 → `switch` 解析命令。

**RTOS**（`User/UART_task.c`）：

```c
/* ① 接收中断：投队列 */
void USART1_IRQHandler(void)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)
    {
        char ch = (char)USART_ReceiveData(USART1);
        if (g_uartRxQueue != NULL)
            xQueueSendFromISR(g_uartRxQueue, &ch, &xHigherPriorityTaskWoken);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}

/* ② 串口任务：阻塞在队列上 */
void UART_Task(void *argument)
{
    for (;;)
    {
        if (xQueueReceive(g_uartRxQueue, &cmd, portMAX_DELAY) == pdTRUE)
        {
            switch (cmd) {
                case '1': xTaskNotify(g_ledTaskHandle,
                             LED_CMD_START | APP_SRC_UART, eSetValueWithOverwrite); break;
                case '2': ... break;
                case '3': xTaskNotify(g_beepTaskHandle,
                             BEEP_CMD_ON | APP_SRC_UART, eSetValueWithOverwrite); break;
                case '4': ... break;
                case '?': UART_Print(help); break;
            }
        }
    }
}

/* ③ 全局线程安全打印（新增） */
void UART_Print(const char *str)
{
    xSemaphoreTake(g_uartPrintMutex, portMAX_DELAY);
    USART1_SendString(str);
    xSemaphoreGive(g_uartPrintMutex);
}
```

**要点**
- 队列长度 16，可缓冲多个字符，比裸机单字节 `s_rx_flag` 更可靠（快速连发不丢字符）。
- 新增 `UART_Print()` 互斥锁：多任务同时 `printf` 会造成字符交错（例如 `Temperature: 25[KEY1] LED: RUN.0 C`）；所有任务统一走这个接口后输出整行原子。
- 命令 `1/2/3/4` 的反馈文字由 `LED_task` / `BEEP_task` 打印（`[CMD] LED: ON` 等），**与裸机输出完全一致**，且保证反馈状态就是实际状态。

---

### 3.7 DHT11 模块 → `DHT11_task`

**裸机**：主循环里阻塞读 + `Delay_ms(2000)`。

**RTOS**（`User/DHT11_task.c`）：

```c
void DHT11_Task(void *argument)
{
    vTaskDelay(pdMS_TO_TICKS(1000));                 /* 替代 Delay_ms(1000) */
    UART_Print("\r\nDHT11 ready (PE6), USART1 115200\r\n");
    xLastWakeTime = xTaskGetTickCount();

    for (;;)
    {
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(2000));  /* 严格 2s 周期 */

        vTaskSuspendAll();        /* ★保护单总线位时序，不被同优先级任务抢占 */
        ret = DHT11_Read(&data);
        xTaskResumeAll();         /* 不关 SysTick → 系统节拍不丢失 */

        sprintf(buf, "Temperature: %d.%d C, Humidity: %d.%d %%RH\r\n", ...);
        UART_Print(buf);
    }
}
```

**要点（重要）**
- DHT11 的 40bit 位时序是**微秒级**的，用 `DWT_CYCCNT` 精确控制，这部分代码保持原样。
- 为什么用 `vTaskSuspendAll()` 而不是 `taskENTER_CRITICAL()`？因为关中断（BASEPRI）会连带屏蔽 SysTick，一次 DHT11 读取约 25ms，会漏掉 2 个 10ms 节拍，导致系统时钟变慢；挂起调度器只阻止任务切换，SysTick 照常计数并在恢复时补偿，节拍准确。
- 中断仍保持开启，与裸机版本的抗干扰能力一致。

---

### 3.8 新增 `task.c`：主任务

```c
TaskHandle_t g_ledTaskHandle, g_beepTaskHandle, g_keyTaskHandle, g_uartTaskHandle;
SemaphoreHandle_t g_uartPrintMutex;
QueueHandle_t     g_uartRxQueue;

void App_TaskCreate(void)
{
    xTaskCreate(App_MainTask, "AppMain", APP_MAIN_STACK_SIZE, NULL,
                APP_MAIN_TASK_PRIO, NULL);          /* 主任务优先级 4 */
}

void App_MainTask(void *argument)
{
    /* 1. 先建共享对象，后建任务 */
    g_uartPrintMutex = xSemaphoreCreateMutex();
    g_uartRxQueue    = xQueueCreate(16, sizeof(char));

    /* 2. ★5 个业务任务，优先级全部 = APP_BUSINESS_PRIO (3) */
    xTaskCreate(LED_Task,   "LED",   LED_TASK_STACK_SIZE,   NULL, 3, &g_ledTaskHandle);
    xTaskCreate(BEEP_Task,  "BEEP",  BEEP_TASK_STACK_SIZE,  NULL, 3, &g_beepTaskHandle);
    xTaskCreate(KEY_Task,   "KEY",   KEY_TASK_STACK_SIZE,   NULL, 3, &g_keyTaskHandle);
    xTaskCreate(UART_Task,  "UART",  UART_TASK_STACK_SIZE,  NULL, 3, &g_uartTaskHandle);
    xTaskCreate(DHT11_Task, "DHT11", DHT11_TASK_STACK_SIZE, NULL, 3, NULL);

    /* 3. 主任务功成身退 */
    vTaskDelete(NULL);
}
```

> `app_task.h` 特意不叫 `task.h`——FreeRTOS 内核自带 `Source/include/task.h`，同名会造成头文件冲突。

---

## 四、为什么不会“假死机”（任务切换与上下文保存）

本次配置：

```c
#define configUSE_PREEMPTION   1   // 固定优先级 + 抢占式
#define configUSE_TIME_SLICING 1   // 同优先级时间片轮转
#define configTICK_RATE_HZ     100 // 1 tick = 10ms ⇒ 时间片 = 10ms
#define configMAX_PRIORITIES   5
/* 5 个业务任务全部：uxPriority = 3 */
```

运行机理：

1. 5 个任务优先级相同，都处于**就绪态**时，内核按 10ms 一个时间片轮流运行（`xTaskIncrementTick()` 在时间片到点触发 `taskYIELD_IF_USING_PREEMPTION()`）。
2. 每个任务拥有**独立的栈**。时间片到点或任务阻塞时，PendSV 异常把当前任务的寄存器（R0-R3、R12、LR、PC、xPSR 等）压入**自己的栈**，再从下一个任务的栈中恢复——这就是“依靠栈保存上下文”。
3. 任务调用 `vTaskDelay()` / `xTaskNotifyWait()` / `xQueueReceive()` 且无事件时立刻进入**阻塞态**，主动让出 CPU；CPU 交给其它任务或空闲任务。
4. 因此不会出现裸机版本里 `Delay_ms(2000)` 空转导致按键/串口 2 秒无响应的“假死”现象。

> 代码中 `UART_Print()` 内部是 `while(TXE==RESET)` 的忙等，但串口发送 1 个字符在 115200 下约 87µs，一整行约 3ms，远小于 10ms 时间片，不会造成卡顿。若后续要打印长日志，建议改成 DMA + 队列。

---

## 五、`FreeRTOSConfig.h` 关键配置速查

| 宏 | 值 | 说明 |
| --- | --- | --- |
| `configUSE_PREEMPTION` | 1 | 抢占式调度 |
| `configUSE_TIME_SLICING` | 1 | 同优先级时间片轮转 |
| `configTICK_RATE_HZ` | 100 | SysTick 10ms，**时间片 = 10ms** |
| `configCPU_CLOCK_HZ` | 72000000 | 主频 72MHz |
| `configMAX_PRIORITIES` | 5 | 可用优先级 0~4 |
| `configMINIMAL_STACK_SIZE` | 128 | 空闲任务栈（字） |
| `configTOTAL_HEAP_SIZE` | 12*1024 | heap_4 堆大小（字节） |
| `configUSE_MUTEXES` | 1 | 打印互斥锁 |
| `configUSE_TASK_NOTIFICATIONS` | 1 | 按键/命令通知 |
| `configCHECK_FOR_STACK_OVERFLOW` | 2 | 栈溢出钩子（`task.c` 实现） |
| `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY` | 5 | ISR 调 API 的优先级下限 |
| `configKERNEL_INTERRUPT_PRIORITY` | 15<<4 | SysTick/PendSV 最低优先级 |
| `vPortSVCHandler → SVC_Handler` 等 3 个宏 | — | 把内核异常入口映射到 CMSIS 启动文件向量名 |

> 想改为 1ms 时间片：把 `configTICK_RATE_HZ` 改成 `1000`，所有 `pdMS_TO_TICKS(ms)` 会自动换算，业务代码无需改动；按键消抖会自动变成 20 个 tick。

---

## 六、Keil 工程改动清单（`iSO-STM32.uvprojx`）

1. **IncludePath** 新增：
   ```
   ..\..\FreeRTOS\Source\include
   ..\..\FreeRTOS\Source\portable\RVDS\ARM_CM3
   ..\..\FreeRTOS\Config
   ```
   （同时删掉了原来指向不存在目录的 `User\Led`、`User\SysTick`、`User\ds18b20` 等路径）
2. **USER 分组**：`beep.c / dht11.c / led.c / key.c / usart.c` → `main.c / task.c / LED_task.c / BEEP_task.c / KEY_task.c / UART_task.c / DHT11_task.c`
3. **新增分组**：
   - `FreeRTOS_Core`：tasks.c、queue.c、list.c、event_groups.c、timers.c、stream_buffer.c、croutine.c
   - `FreeRTOS_Port`：port.c（RVDS/ARM_CM3）、heap_4.c
   - `FreeRTOS_Config`：FreeRTOSConfig.h
4. `stm32f10x_it.c` 本来就没加入 USER 分组，**保持不要加入**——它里面空的 `SysTick_Handler/PendSV_Handler/SVC_Handler` 会和 `port.c` 冲突。

验证结果（链接 map）：
```
startup_stm32f10x_hd.o(RESET) refers to port.o(.emb_text) for SVC_Handler
startup_stm32f10x_hd.o(RESET) refers to port.o(i.SysTick_Handler) for SysTick_Handler
SVC_Handler      0x08000145  port.o(.emb_text)
PendSV_Handler   0x08000189  port.o(.emb_text)
SysTick_Handler  0x080010fd  port.o(i.SysTick_Handler)
```
说明 3 个关键异常向量都已正确指向 FreeRTOS 移植层。

---

## 七、协议与商用合规

- FreeRTOS Kernel V10.5.1 采用 **MIT License**，允许闭源商用、修改、再发布；**条件是分发时保留版权声明与许可声明**。
- 本工程已原样保留：
  - `FreeRTOS/LICENSE.md`（官方许可原文）
  - 每个内核 `.c/.h` 文件头部的 `SPDX-License-Identifier: MIT` 与版权注释（未做任何删改）
- 组件来源：`https://github.com/FreeRTOS/FreeRTOS-Kernel/tree/V10.5.1`
- 产品化时建议在文档/About 页写明：`Contains FreeRTOS Kernel V10.5.1 (MIT License)`。
- 本工程未使用 FreeRTOS+TCP / FAT / AWS IoT 等**非 MIT** 组件，无需额外授权。

---

## 八、烧录与功能验证

1. 用 Keil 打开 `Project/RVMDK（uv4）/iSO-STM32.uvprojx`，Rebuild（已验证 0 Error / 0 Warning）。
2. 或直接烧录根目录 `FreeRTOS_DHT11_PE6_USART1_115200.hex`。
3. 串口助手设置 **115200 8N1**，复位开发板后应看到：
   ```
   ===== FreeRTOS Guide Board Ready =====
   K1: LED (500ms R/off/G/off/B/off)  K2: BEEP
   Serial: 1=LED ON  2=LED OFF  3=BEEP ON  4=BEEP OFF  ?=help

   DHT11 ready (PE6), USART1 115200
   Temperature: 26.0 C, Humidity: 58.0 %RH        （每 2 秒一行）
   ```
4. 功能对照：

| 操作 | 期望串口反馈 | 对应任务 |
| --- | --- | --- |
| 按 K1 | `[KEY1] LED: RUN` / `[KEY1] LED: OFF` | KEY → LED |
| 按 K2 | `[KEY2] BEEP: ON` / `[KEY2] BEEP: OFF` | KEY → BEEP |
| 发 `1` / `2` | `[CMD] LED: ON` / `[CMD] LED: OFF` | UART → LED |
| 发 `3` / `4` | `[CMD] BEEP: ON` / `[CMD] BEEP: OFF` | UART → BEEP |
| 发 `?` | 帮助菜单 | UART |
| 每 2 秒 | 温湿度行 | DHT11 |

> 与原裸机版相比：**LED 500ms 红绿蓝循环、K1/K2 翻转、串口 1/2/3/4/? 命令、DHT11 2 秒打印、上电 1 秒稳定延时、全部输出文字**均保持不变；改变的只有底层调度方式。

---

## 九、踩坑提示（学习重点）

1. **NVIC 分组必须是 `NVIC_PriorityGroup_4`**。用回 Group_2 会出现 `configASSERT` 或随机 HardFault。
2. **不要在 `main.c` 里再定义 `SysTick_Handler`**，也不要把 `stm32f10x_it.c` 加进工程；三者（SVC/PendSV/SysTick）只能由 `port.c` 提供。本项目用 `FreeRTOSConfig.h` 里的 3 个宏完成名字映射，启动文件无需修改。
3. **ISR 里调用 FreeRTOS API 必须以 `FromISR` 结尾**，并且中断优先级数值 ≥ 5（数值越大优先级越低）。
4. **`vTaskDelay()` 的形参是 tick 不是 ms**，务必用 `pdMS_TO_TICKS()` 转换；改成 1000Hz 时旧代码无需改动正是靠这个宏。
5. **不要在 `taskENTER_CRITICAL()` 里调用可能阻塞的 API**（如 `xSemaphoreTake`、`vTaskDelay`）；DHT11 位时序这里用 `vTaskSuspendAll()` 更合适。
6. **任务栈单位是“字”（4 字节）**，`128` = 512 字节。`configCHECK_FOR_STACK_OVERFLOW=2` 会在溢出时进入 `vApplicationStackOverflowHook()` 死循环，调试时可在这里打断点。
7. **`printf` 在多任务下不安全**，统一用 `UART_Print()`；若某任务拿到互斥锁后被更高优先级任务长期抢占，其它任务打印会等待——这也是优先级设计要均衡的原因。
