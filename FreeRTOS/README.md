# FreeRTOS 组件说明（商用合规必读）

## 1. 组件来源

| 项目 | 内容 |
| --- | --- |
| 组件名称 | FreeRTOS Kernel |
| 版本 | V10.5.1（2022-11 发布） |
| 官方仓库 | https://github.com/FreeRTOS/FreeRTOS-Kernel/tree/V10.5.1 |
| 许可协议 | **MIT License**（`FreeRTOS/LICENSE.md`） |
| 版权所有 | Copyright (C) 2021 Amazon.com, Inc. or its affiliates. All Rights Reserved. |
| 移植层 | `Source/portable/RVDS/ARM_CM3`（Keil MDK / ARMCC + ARM Cortex-M3） |
| 堆管理 | `Source/portable/MemMang/heap_4.c`（支持碎片整理） |
| 配置文件 | `Config/FreeRTOSConfig.h`（本工程按课程要求定制） |

## 2. 商用合规说明

MIT 协议允许闭源商用、可修改、可再发布，**前提是产品分发时必须保留版权声明和许可声明**：

- 固件产品：建议在 `About` / `README` / 产品文档里注明 “Contains FreeRTOS Kernel V10.5.1 (MIT License)”。
- 源码分发：保留 `FreeRTOS/LICENSE.md` 及每个内核源文件头部的 SPDX 注释（均已原样保留，未删改）。
- 本工程新增的 `task.c`、`LED_task.c` 等业务代码为课程示例代码，可自行决定授权方式。

> 注意：FreeRTOS 内核是 MIT，但 **FreeRTOS+TCP、FreeRTOS FAT SL、免费版之外的组件**（本工程均未使用）许可条款不同，商用前需另行确认。

## 3. 目录结构

```
FreeRTOS/
├── LICENSE.md                         # FreeRTOS 官方 MIT 许可原文
├── README.md                          # 本文件
├── Config/
│   └── FreeRTOSConfig.h               # ★本工程定制配置（10ms 时间片等）
└── Source/
    ├── tasks.c queue.c list.c         # 内核核心
    ├── event_groups.c timers.c
    ├── stream_buffer.c croutine.c
    ├── include/                       # 内核头文件
    └── portable/
        ├── RVDS/ARM_CM3/port.c, portmacro.h   # Keil Cortex-M3 移植
        └── MemMang/heap_4.c                   # 堆管理方案
```

## 4. 本工程实际参与编译的内核文件

`tasks.c`、`queue.c`、`list.c`、`port.c`、`heap_4.c` 以及 `FreeRTOSConfig.h`。
其余 `event_groups.c / timers.c / stream_buffer.c / croutine.c` 一并保留供学习参考，
在 `FreeRTOSConfig.h` 中相关功能已关闭，是否加入工程不影响功能。
