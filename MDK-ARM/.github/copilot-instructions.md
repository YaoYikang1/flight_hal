## 用途
此文件为在本仓库中工作的 AI 编码代理（如 GitHub Copilot/Agents）提供快速上手的项目上下文、约定与可执行示例，帮助代理在不反复询问人的情况下完成小到中等复杂度的改动。

## 项目概要（大局观）
- **目标平台**：STM32F1 系列（startup 文件 `startup_stm32f103xb.s`，CMSIS 设备头 `stm32f10x.h`）。
- **工程类型**：Keil MDK-ARM uVision 工程（项目文件：`flight_hal.uvprojx` / `flight_hal.uvoptx`），使用 STM32 HAL 驱动（`stm32f1xx_hal_*.c`）。
- **代码结构示例**：
  - 硬件抽象层与初始化在 `Core/Inc`（头文件，如 `usart.h`）和 `Core/Src`（实现文件，如 `usart.c`，由 CubeMX/STM32Cube 生成）
  - 应用級模塊在 `App/` 与 `Com/`（例如 `Com/Com_debug.c`、`Com_debug.h`）
  - 生成與構建產物位於 `flight_hal/`（`.axf`, `.hex`, `.o`, `.d` 等）
  - RTE/CMSIS 配置在 `RTE/_flight_hal/RTE_Components.h`

## 关键约定（项目特有）
- 许多初始化/驱动文件由 STM32Cube 或构建工具生成。请**仅在 `/* USER CODE BEGIN ... */` / `/* USER CODE END ... */` 区块中添加可保留的自定义代码**，以免被代码生成器覆盖。例：`Core/Inc/usart.h` 顶部存在用户代码标记。
- 严格使用工程内定义的 HAL 对象和初始化函数：例如串口使用 `UART_HandleTypeDef huart2` 与 `MX_USART2_UART_Init()`；调试打印通过 `Com/Com_debug.h` 中的 `DEBUG_PRINT` 宏（示例：`HAL_UART_Transmit(&huart2, ...)`）。
- 包含路径通常为相对路径（例如 `#include "usart.h"`），注意区分工作区根目录与生成目录（`flight_hal/`）。

## 构建 / 调试 工作流（可执行步骤）
- 打开 `flight_hal.uvprojx` 用 Keil uVision（推荐）进行构建与下载到设备。
- 可在工程输出目录 `flight_hal/` 找到构建产物：`flight_hal.axf`（可用于调试）、`flight_hal.hex`（可用于刷写）。
- 若无法使用 GUI，可参考 Keil 命令行工具链（视环境而定），但仓库没有提供跨平台 makefile，优先使用 Keil。

## 代码改动指南（AI 应遵守）
- 修改硬件初始化或外设驱动时：
  - 首先查找 `Core/Inc` 与 `Core/Src` 下对应的 `xxx.h` / `xxx.c`（例如 `usart.h` / `usart.c`），并在 `USER CODE` 区块内变更或新增函数。
  - 若需要新增外设，最好先在 PR 描述中说明需要变更的 CubeMX 配置或手动添加的初始化步骤，以便人工复核。
- 修改应用逻辑时：优先在 `App/` 或 `Com/` 下添加或修改文件，参考现有模块 `Com/Com_debug.c` 的风格：简单宏封装、使用 HAL API、避免直接修改生成器控制的代码块。

## 常见示例（可直接引用）
- 串口调试宏（位于 `Com/Com_debug.h`）
  - 用法示例：`DEBUG_PRINT("val=%d\\r\\n", value);` — 宏内部使用 `HAL_UART_Transmit(&huart2, ...)`，因此依赖 `huart2` 与 `usart.h`。
- 在 `Core/Inc/usart.h` 中查找并使用：`extern UART_HandleTypeDef huart2;` 与 `void MX_USART2_UART_Init(void);`。

## 集成点与外部依赖
- 依赖 Keil MDK-ARM 工具链與 STM32 HAL 库（工程中包含 `stm32f1xx_hal_*.c` 与 `system_stm32f1xx.c`）。
- RTE/CMSIS 由 `RTE/_flight_hal/RTE_Components.h` 控制设备头文件等宏定义。

## 编辑/提交注意事项
- 若变更可能影响硬件初始化或时序（如 UART、中断、DMA），在 PR 描述中注明测试步骤与硬件验证方法。
- 避免在生成器控制的文件中删除 `USER CODE` 标记，且在添加新导出符号时检查全局命名冲突（例如 `huart2`）。

---
请阅读上述要点并告诉我哪些部分需要更详细的示例（例如：具体 `usart.c` 内的代码片段、如何在 Keil 中导出 hex/axf、或如何在 CI 中自动化构建）。
