# STM32 ST7735 菜单系统开发方案

## 1. 项目目标

本项目基于 STM32F103C8T6、ST7735 TFT 彩屏、旋转编码器和三个按键，开发一个可扩展的嵌入式菜单系统。

设计目标：

- 使用 C 语言实现
- 不使用动态内存
- 菜单逻辑与屏幕驱动解耦
- 输入事件统一管理
- 支持多级菜单
- 支持数值项、开关项、功能项、子页面
- 避免频繁整屏清除，优先局部刷新
- 后续方便扩展更多菜单和外设功能

## 2. 当前工程情况

当前工程目录：

```text
C:\Demo\Menu
```

工程类型：

```text
STM32F103C8Tx
STM32 HAL
CMake
GCC ARM
```

原始工程只配置了：

- SWD 调试接口
- SysTick
- 基础 GPIO 时钟

当前已开始初始化并补充：

- 软件 SPI 屏幕输出
- `TIM1 Encoder Mode`
- ST7735 基础驱动
- 编码器输入模块
- 按键扫描模块
- 菜单状态机
- UI 绘制层
- 5x7 ASCII 字体和 16x16 中文子集字库
- 应用调度入口

## 3. 参考工程分析

参考工程目录：

```text
C:\baidunetdiskdownload\2024_1_21_单片机多级菜单_v1.8
```

参考工程特点：

- 使用标准外设库
- 使用 Keil 工程
- 使用 OLED 单色屏
- 菜单采用阻塞式循环
- 编码器使用 `TIM1`
- 菜单项使用结构体数组和函数指针组织

可复用思想：

- 菜单项数组
- 函数指针回调
- 菜单页面分层
- 光标选中逻辑
- 滚动窗口逻辑
- 编码器用于上下选择

不建议直接复用：

- OLED 驱动
- 标准库外设初始化代码
- 阻塞式菜单循环
- 中断内延时消抖
- 原工程按键映射

## 4. 硬件引脚规划

根据学习板原理图和引脚说明，推荐第一版使用以下引脚。

### 4.1 ST7735 TFT 屏幕

```text
ST7735_SCK   -> PB3   GPIO 输出，软件 SPI
ST7735_MOSI  -> PA15  GPIO 输出，软件 SPI
ST7735_CS    -> PB1   GPIO 输出
ST7735_DC    -> PC13  GPIO 输出
ST7735_RST   -> PA12  GPIO 输出
ST7735_BL    -> PB8   GPIO 输出
```

说明：

- `PA4 / PA5 / PA7` 已避开。
- 不使用硬件 `SPI1`，改用 GPIO 软件 SPI。
- `PB3 / PA15` 需要关闭 JTAG 后作为普通 GPIO 使用，当前工程保留 SWD，已关闭 JTAG。
- `PC13` 只用于 ST7735 的 DC 控制线，不用于背光或其他大电流输出。
- 软件 SPI 刷新速度比硬件 SPI 慢，但引脚冲突更少。

### 4.2 旋转编码器

```text
ENC_A   -> PA8   TIM1_CH1
ENC_B   -> PA9   TIM1_CH2
ENC_SW  -> PB15  GPIO 输入上拉
```

### 4.3 独立按键

```text
KEY_BACK -> PB12  GPIO 输入上拉
KEY_FUNC -> PB13  GPIO 输入上拉
```

按键功能分配：

- `PB15`：确认、进入、编辑确认
- `PB12`：确定、进入、编辑确认
- `PB13`：返回、退出编辑、长按回主菜单；测试页中退出测试页

### 4.4 板载外设

```text
ST7735_BL  -> PB8   TIM4_CH3 PWM，背光亮度
BEEP       -> PB9   TIM4_CH4 PWM，无源蜂鸣器
RGB_BLUE   -> PA6   GPIO 输出
RGB_GREEN  -> PA7   GPIO 输出
RGB_RED    -> PB0   GPIO 输出
```

说明：

- 背光和蜂鸣器共用 `TIM4`，当前 PWM 频率约 `1 kHz`。
- 蜂鸣器默认占空比 `20%`。
- RGB LED 当前按高电平点亮处理。

## 5. 推荐目录结构

```text
Core/
  Inc/
    app.h
    encoder.h
    font.h
    key.h
    main.h
    menu.h
    st7735.h
    ui.h

  Src/
    app.c
    board.c
    encoder.c
    font.c
    key.c
    main.c
    menu.c
    menu_data.c
    st7735.c
    ui.c
```

## 6. 文件职责

### 6.1 `main.c`

负责：

- HAL 初始化
- 系统时钟初始化
- GPIO 初始化
- 软件 SPI GPIO 初始化
- TIM1 编码器初始化
- 调用 `App_Init()`
- 在主循环中调用 `App_Task()`

`main.c` 不直接处理菜单细节。

### 6.2 `app.c / app.h`

应用调度层。

负责：

- 初始化屏幕、编码器、按键、菜单、UI
- 首屏 UI 绘制完成后再打开 ST7735 背光
- 读取输入事件
- 将输入转换成菜单事件
- 调用菜单事件处理
- 按 `刷新` 设置节流调用 UI 刷新任务
- 管理按键测试和编码器测试专用页面

### 6.2.1 `board.c / board.h`

学习板外设适配层。

负责：

- `PB8` 背光 PWM 输出，使用 `TIM4_CH3`
- `PB9` 无源蜂鸣器 PWM 输出，使用 `TIM4_CH4`
- `PA6 / PA7 / PB0` RGB LED GPIO 输出
- 提供背光百分比、蜂鸣器开关、短蜂鸣、RGB 颜色循环接口

### 6.3 `key.c / key.h`

按键输入层。

负责：

- 扫描 `PB12 / PB13 / PB15`
- 软件消抖
- 生成短按事件
- 生成长按事件
- 不使用中断内延时

### 6.4 `encoder.c / encoder.h`

编码器输入层。

负责：

- 启动 `TIM1 Encoder Mode`
- 读取 `TIM1` 计数变化
- 将编码器增量转换为 `-1 / 0 / +1`

### 6.5 `menu.c / menu.h`

菜单核心状态机。

负责：

- 当前页面状态
- 当前选中项
- 当前显示窗口起始项
- 多级菜单栈
- 进入子菜单
- 返回上级菜单
- 数值编辑模式
- 脏标记管理

### 6.6 `menu_data.c`

菜单数据定义层。

负责：

- 定义主菜单
- 定义子菜单
- 定义菜单项类型
- 绑定功能回调
- 绑定可编辑变量

### 6.7 `ui.c / ui.h`

UI 绘制层。

负责：

- 绘制标题栏
- 绘制菜单项
- 绘制选中行
- 绘制数值和开关状态
- 根据脏标记决定整页刷新还是局部刷新
- 整页刷新时分区覆盖标题栏、行区域和空白区，不先整屏刷黑

### 6.8 `st7735.c / st7735.h`

ST7735 屏幕驱动层。

负责：

- ST7735 初始化
- 软件 SPI 写命令
- 软件 SPI 写数据
- 设置显示窗口
- 填充屏幕
- 填充矩形
- 解析 UTF-8 文本，支持 ASCII 和 16x16 中文混排
- 使用连续窗口显示字符串，减少软件 SPI 刷新闪烁
- 控制 ST7735 背光开关

### 6.9 `font.c / font.h`

字体层。

负责：

- 提供 5x7 ASCII 字模
- 提供当前菜单用字的 16x16 中文子集字模
- 通过 Unicode 码点查找中文点阵，未收录汉字显示为 16x16 占位框

## 7. 菜单数据结构设计

### 7.1 菜单事件

```c
typedef enum {
  MENU_EVT_NONE = 0,
  MENU_EVT_UP,
  MENU_EVT_DOWN,
  MENU_EVT_ENTER,
  MENU_EVT_BACK,
  MENU_EVT_FUNC,
  MENU_EVT_HOME
} MenuEvent;
```

### 7.2 菜单项类型

```c
typedef enum {
  MENU_ITEM_ACTION = 0,
  MENU_ITEM_SUBPAGE,
  MENU_ITEM_VALUE,
  MENU_ITEM_TOGGLE,
  MENU_ITEM_BACK
} MenuItemType;
```

### 7.3 菜单项结构体

```c
typedef struct {
  const char *text;
  MenuItemType type;
  const struct MenuPage *child;
  MenuAction action;
  int32_t *value;
  int32_t min;
  int32_t max;
  int32_t step;
  const char *unit;
} MenuItem;
```

说明：

- `text`：菜单显示文本
- `type`：菜单项类型
- `child`：子页面指针
- `action`：功能回调
- `value`：可编辑变量指针
- `min/max/step`：数值范围和步进
- `unit`：单位字符串

### 7.4 菜单页面结构体

```c
typedef struct MenuPage {
  const char *title;
  const MenuItem *items;
  uint8_t count;
} MenuPage;
```

### 7.5 菜单栈节点

```c
typedef struct {
  const MenuPage *page;
  uint8_t selected;
  uint8_t top;
} MenuStackNode;
```

说明：

- `page`：当前页面
- `selected`：当前选中项
- `top`：当前显示窗口第一项

### 7.6 菜单状态

```c
typedef struct {
  MenuStackNode stack[MENU_MAX_DEPTH];
  uint8_t depth;
  uint8_t edit_mode;
  uint8_t dirty;
  uint8_t previous_selected;
  uint8_t previous_top;
} MenuState;
```

说明：

- 使用静态栈管理多级菜单
- 不使用 `malloc`
- `edit_mode` 表示当前是否正在编辑数值项
- `dirty` 用于 UI 局部刷新

## 8. 当前菜单页面设计

当前菜单结构：

```text
主菜单
  信息
  设置
  外设测试
  显示

信息
  MCU: STM32F103C8T6
  屏幕: ST7735 SPI
  编码器: TIM1
  返回

设置
  背光       -> PB8 PWM 占空比
  刷新       -> UI 最小刷新间隔
  蜂鸣器     -> PB9 PWM 持续开关
  返回

外设测试
  按键测试   -> 专用测试屏，实时显示 KEY1/KEY2/ENC
  编码器测试 -> 专用测试屏，实时显示累计增量和 ENC 状态
  RGB灯      -> 循环 关/红/绿/蓝/白
  蜂鸣器     -> 触发一次短蜂鸣
  返回

显示
  光标样式   -> 整行高亮/左侧色条/边框高亮
  主题       -> 三套颜色主题
  返回
```

## 9. 主循环调用流程

主循环结构：

```c
int main(void)
{
  HAL_Init();
  SystemClock_Config();

  MX_GPIO_Init();
  MX_TIM1_Init();

  App_Init();

  while (1)
  {
    App_Task();
  }
}
```

`App_Task()` 流程：

```text
App_Task
  -> Key_ScanTask()
  -> Board_PeripheralTask()
  -> Encoder_GetDelta()
  -> Key_GetEvent()
  -> 转换为 MenuEvent
  -> Menu_HandleEvent()
  -> 按刷新间隔调用 UI_Task()
```

测试模式流程：

```text
App_Task
  -> Key_ScanTask()
  -> Board_PeripheralTask()
  -> 按键测试或编码器测试页面刷新
  -> KEY2 / PB13 短按或长按退出测试页
```

## 10. 菜单事件流程

```text
编码器旋转
  -> 生成 MENU_EVT_UP / MENU_EVT_DOWN
  -> 修改 selected
  -> 必要时修改 top
  -> 标记 MENU_DIRTY_CURSOR 或 MENU_DIRTY_FULL
  -> UI 局部刷新

编码器按下
  -> MENU_EVT_ENTER
  -> 子页面：进入子菜单
  -> 功能项：执行回调
  -> 数值项：进入或退出编辑模式
  -> 开关项：切换数值

KEY2 / 返回键短按
  -> MENU_EVT_BACK
  -> 编辑模式：退出编辑
  -> 普通模式：返回上一级

KEY2 / 返回键长按
  -> MENU_EVT_HOME
  -> 回到主菜单

KEY1 短按
  -> MENU_EVT_ENTER
  -> 与编码器按键一样作为确定键

KEY2 短按
  -> MENU_EVT_BACK
  -> 编辑模式：退出编辑
  -> 普通模式：返回上一级

KEY2 长按
  -> MENU_EVT_HOME
  -> 回到主菜单
```

## 11. 刷新策略

ST7735 是彩屏，不能每次都整屏清除。

刷新策略：

- 页面切换：整页刷新，但不再先执行整屏黑场清除
- 光标移动且没有滚动：只刷新旧行和新行
- 数值变化：只刷新当前行
- 列表滚动：整页刷新当前可见窗口
- 标题栏只在页面切换时刷新
- 冷启动：屏幕初始化和首屏绘制期间保持背光关闭，首屏完成后打开背光

当前脏标记：

```c
typedef enum {
  MENU_DIRTY_NONE = 0,
  MENU_DIRTY_FULL = 1U << 0,
  MENU_DIRTY_CURSOR = 1U << 1,
  MENU_DIRTY_VALUE = 1U << 2
} MenuDirtyFlags;
```

当前抗闪烁实现：

- `UI_DrawPage()` 不调用 `ST7735_FillScreen()`，改为覆盖标题栏、标题和菜单行下方的空白区域。
- `ST7735_WriteString()` 解析 UTF-8，并对整段可见字符串设置一次显示窗口，按像素连续写入，避免旧版每个字符像素都调用 `FillRect()`。
- `ST7735_Init()` 保持背光关闭；`App_Init()` 在 `UI_Init()` 之后调用 `Board_SetBacklightPercent(100)`。
- 菜单 Home/返回/切页只更新菜单状态和脏标记，不重新调用 ST7735 复位初始化。

## 12. 当前已初始化内容

已完成：

- 软件 SPI GPIO 初始化
- `TIM1` 编码器初始化
- ST7735 GPIO 初始化
- 按键 GPIO 初始化
- `HAL_TIM_MODULE_ENABLED`
- 补齐 HAL TIM 驱动文件
- CMake 挂载新增源码
- 第一版菜单框架
- 第一版 UI 框架
- 第一版 ST7735 驱动
- 学习板外设适配层 `board.c`
- `TIM4_CH3 PB8` 背光 PWM 控制
- `TIM4_CH4 PB9` 蜂鸣器 PWM 控制和非阻塞短蜂鸣
- `PA6 / PA7 / PB0` RGB LED 颜色循环
- 按键测试和编码器测试专用页面
- 显示页光标样式和主题切换
- 局部刷新策略，避免普通选项切换整屏黑闪
- 字符串连续窗口绘制，降低软件 SPI 字符刷新开销
- 首屏绘制完成后再打开背光，减少冷启动可见闪烁
- UTF-8 中文菜单显示，内置 34 个 16x16 常用菜单汉字

构建验证：

```text
cmake --build --preset Debug
Build OK
RAM:   2296 B / 20 KB
FLASH: 21756 B / 64 KB
```

## 13. 后续开发步骤

### 第一步：硬件连线验证

确认 ST7735 接线：

```text
VCC  -> 3.3V
GND  -> GND
SCL  -> PB3
SDA  -> PA15
CS   -> PB1
DC   -> PC13
RST  -> PA12
BL   -> PB8
```

上电后应显示中文菜单。

### 第二步：验证输入

验证：

- 旋转编码器上下移动
- 编码器按键进入
- `PB12` 确定
- `PB13` 返回
- `PB13` 长按回主菜单

### 第三步：校准 ST7735 显示方向

如果显示方向、颜色或偏移不对，优先调整：

```c
ST7735_MADCTL
ST7735_INVON
ST7735_X_OFFSET
ST7735_Y_OFFSET
```

当前默认按常见 ST7735S 横屏模块设置：

```c
#define ST7735_X_OFFSET 1
#define ST7735_Y_OFFSET 2
```

### 第四步：扩展菜单功能

已实现：

- 按键测试页面
- 编码器测试页面
- 背光亮度控制
- 蜂鸣器开关
- RGB LED 测试
- 光标样式切换
- 主题切换

后续可继续实现：

- 背光设置掉电保存
- 蜂鸣器音调或提示音序列
- RGB LED 自动渐变或状态指示

### 第五步：中文字体

当前已实现：

- 16x16 中文点阵子集
- 当前菜单页面和菜单项中文化
- ASCII 与中文混排，例如 `屏幕: ST7735 SPI`
- 未收录中文显示为 16x16 占位框

后续可扩展：

- 为新增菜单项补充对应汉字点阵
- 增加 12x12 小号中文点阵
- 增加 GB2312 子集字库或外部字库读取

### 第六步：完善 UI

可扩展：

- 状态栏
- 电池/运行时间显示
- 图标
- 主题颜色
- 光标动画
- 页面切换动画

## 14. 注意事项

- 不建议在中断里做按键消抖延时。
- 不建议菜单内部写阻塞式 `while(1)`。
- 不建议频繁 `ST7735_FillScreen()`；页面刷新优先使用分区覆盖或行刷新。
- 不建议使用 `malloc`。
- 不建议让菜单层直接调用具体屏幕底层 SPI。
- 不建议在菜单 Home 或页面返回时重新调用 `ST7735_Init()`，否则会触发硬复位、软件复位和显存清空。
- 如果后续用 CubeMX 重新生成代码，需要同步 `.ioc`，避免覆盖手写初始化。

## 15. 当前建议

当前最优路线：

```text
先让屏幕显示菜单
再验证编码器和按键
再扩展具体外设功能
最后扩展中文字库和 UI 效果
```

第一版重点不是视觉复杂，而是把架构打稳。
