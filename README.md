# SYS1

基于 STM32F103 的简易抢占式多任务实时操作系统与窗口系统。

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)

## 特性

- **抢占式任务调度**：基于 SysTick 时钟节拍与 PendSV 异常实现任务切换，时间片 50ms，最多支持 16 个任务。
- **动态内存管理**：提供堆管理器（`heap_malloc` / `heap_free`），支持任务控制块与窗口对象的动态分配。
- **窗口系统**：支持窗口创建、销毁、调整大小、焦点切换与层级管理，最多 10 个窗口。
- **OLED 显示驱动**：基于 I2C 的 SSD1306 OLED (128×64)，支持字符、字符串、整数绘制与矩形、直线绘图。
- **键盘输入**：4×4 矩阵键盘扫描（`KEY_R1~R4`, `KEY_C1~C4`）。

## 硬件平台

| 项目 | 说明 |
|------|------|
| MCU | STM32F103 (Cortex-M3) |
| 主频 | 72 MHz (HSE × PLL) |
| OLED | SSD1306 128×64, I2C1 (地址 0x78) |
| 错误指示灯 | PC13 (板载 LED) |
| 矩阵键盘 | PA0~PA7 (行 PA0~PA3, 列 PA4~PA7) |

## 工程结构

```
SYS1/
├── Core/
│   ├── Inc/
│   │   ├── def.h        // 通用宏 (MAX/MIN)
│   │   ├── kernel.h     // 内核接口：任务、堆、调度
│   │   ├── window.h     // 窗口系统接口
│   │   ├── oled.h       // OLED 驱动接口
│   │   ├── gpio.h / i2c.h
│   │   └── stm32f1xx_it.h
│   └── Src/
│       ├── main.c       // 主程序入口、示例任务、BSOD
│       ├── kernel.c     // 内核实现：任务管理与上下文切换
│       ├── window.c     // 窗口系统实现
│       ├── oled.c       // OLED 驱动实现
│       ├── gpio.c / i2c.c
│       ├── pendsv.s     // PendSV 上下文切换汇编
│       └── stm32f1xx_it.c
└── Drivers/
    ├── CMSIS/
    └── STM32F1xx_HAL_Driver/
```

## 软件架构

### 内核 (kernel)

- **任务创建**：`new_task(func)` 从任务池分配 TCB 与栈空间，初始化为线程函数。
- **上下文切换**：通过 `PendSV` 异常触发，汇编代码保存/恢复 CPU 现场。
- **时间片轮转**：`SysTick_Handler` 周期性触发，达到时间片后调度器切换至下一任务。
- **让出 CPU**：任务可调用 `next_task()` 主动触发调度。

### 窗口系统 (window)

- 每个窗口拥有独立帧缓冲区，通过 `WindowRender`/`WindowRedraw` 合成到 OLED 主缓冲区。
- 支持窗口标志：可调整大小 (`WINDOW_FLAG_RESIZABLE`)、最小化 (`WINDOW_FLAG_MINIMIZED`)、最大化 (`WINDOW_FLAG_MAXIMIZED`)。
- `z_next` 指针维护窗口 Z 轴顺序，支持焦点切换 (`WindowFocus`)。

### OLED 驱动

- I2C 发送采用 LL 轮询方式，数据通过 `oled_buf` 显存缓冲区缓存，`OLED_Refresh()` 一次性写屏。
- 内置 5×7 ASCII 字体，支持字符、字符串、整数绘制。

## 使用说明

1. 使用 STM32CubeMX 打开 `SYS1.ioc`文件， 生成基础工程（I2C1、GPIO、SysTick、NVIC 配置）。
2. 将 `Core/Inc` 与 `Core/Src` 下的文件加入工程。
3. 编译并烧录到 STM32F103 开发板。
4. 上电后将自动启动内核，运行示例任务（计数显示、窗口绘制、LED 闪烁）。

## 关键配置

| 宏 | 位置 | 默认值 | 说明 |
|----|------|--------|------|
| `TASK_STACK_SIZE` | kernel.h | 128 | 每个任务栈大小 (word) |
| `TIME_SLICE` | kernel.h | 50 | 时间片 (ticks) |
| `MAX_TASKS` | kernel.h | 16 | 最大任务数 |
| `MAX_WINDOWS` | window.h | 10 | 最大窗口数 |
| `HEAP_BLOCK_SIZE` | kernel.h | 32 | 堆块大小 (word) |
| `HEAP_BLOCK_NUM` | kernel.h | 64 | 堆块数量 (最大 128) |

## 示例任务

- **task1**：在屏幕上显示递增计数 `x`，按键盘 bit7 退出。
- **task2**：创建窗口 `Win1` 并绘制 "Hello World!"。
- **task3**：周期性翻转 LED (PC13)。

## 许可

本项目基于 STM32 LL 库，遵循 STMicroelectronics 软件许可协议。

`Core` 目录下的 `oled.c/.h` `kernel.c/.h` `window.c/.h` `pendsv.s` 文件采用 MIT 许可证 - 查看 [LICENSE](LICENSE) 文件了解详情
