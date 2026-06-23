# STM32F103 ST7735 Menu

基于 STM32F103C8T6 学习板、ST7735 TFT 彩屏、旋转编码器和按键的嵌入式菜单工程。

当前工程已经实现：

- ST7735 软件 SPI 显示驱动
- UTF-8 中文菜单和 16x16 中文子集字库
- 旋转编码器菜单导航
- KEY1/KEY2/编码器按键输入
- 多级菜单、数值项、开关项、功能项
- 背光 PWM 亮度控制
- 蜂鸣器 PWM 开关和短鸣测试
- RGB LED 颜色循环测试
- 按键测试和编码器测试页面
- 三套 UI 主题和三种光标样式

## Hardware

目标芯片：

```text
STM32F103C8T6
```

主要引脚：

```text
ST7735_SCK   -> PB3
ST7735_MOSI  -> PA15
ST7735_CS    -> PB1
ST7735_DC    -> PC13
ST7735_RST   -> PA12
ST7735_BL    -> PB8 / TIM4_CH3

ENC_A        -> PA8 / TIM1_CH1
ENC_B        -> PA9 / TIM1_CH2
ENC_SW       -> PB15

KEY1         -> PB12  确定
KEY2         -> PB13  返回，长按回主菜单

BEEP         -> PB9 / TIM4_CH4
RGB_BLUE     -> PA6
RGB_GREEN    -> PA7
RGB_RED      -> PB0
```

更多硬件说明见：

- [引脚与接口说明.jpg](./%E5%BC%95%E8%84%9A%E4%B8%8E%E6%8E%A5%E5%8F%A3%E8%AF%B4%E6%98%8E.jpg)
- [学习板电路原理图.pdf](./%E5%AD%A6%E4%B9%A0%E6%9D%BF%E7%94%B5%E8%B7%AF%E5%8E%9F%E7%90%86%E5%9B%BE.pdf)

## Build

需要安装：

- CMake 3.22+
- Ninja
- GNU Arm Embedded Toolchain，提供 `arm-none-eabi-gcc`

构建 Debug：

```powershell
cmake --preset Debug
cmake --build --preset Debug
```

构建 Release：

```powershell
cmake --preset Release
cmake --build --preset Release
```

构建产物位于：

```text
build/Debug/Menu.elf
build/Debug/Menu.hex
build/Debug/Menu.bin
```

这些产物不会提交到 Git。

## Project Layout

```text
Core/                 应用源码和 STM32 用户代码
Drivers/              CMSIS 和 STM32 HAL 驱动
cmake/                CMake 工具链和 CubeMX 生成配置
CMakeLists.txt        顶层 CMake 工程
CMakePresets.json     Debug / Release 预设
Menu.ioc              STM32CubeMX 配置
STM32F103XX_FLASH.ld  链接脚本
startup_stm32f103xb.s 启动文件
STM32_ST7735_Menu_开发方案.md  开发记录和设计说明
```

## Notes

- 当前工程使用软件 SPI 驱动 ST7735，优先保证引脚兼容。
- `build/`、`tmp/` 和固件产物已在 `.gitignore` 中排除。
- 上传 GitHub 前可以参考 [docs/GITHUB_UPLOAD_CHECKLIST.md](./docs/GITHUB_UPLOAD_CHECKLIST.md)。
- 当前未指定开源许可证；公开仓库前建议先确定许可证。
