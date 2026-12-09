# Demo_Code —— 智能手环综合演示（合并版）

STM32F103 + 标准外设库 V3.5，Keil MDK（ARMCC V5.05）工程。
本工程把 12-05 至 12-09 期间分散在多个副本里的功能合并成一个可编译、可烧录的单一工程。

## 一、功能与按键

| 按键 | 引脚 | 功能 |
|---|---|---|
| K1 | PA0 | 短按切换模式：**RGB 全彩演示 → 红灯常亮 → 三色全灭 → 回到演示** |
| K2 | PC13 | 短按触发蜂鸣器 **SOS**（... --- ...），约 4 秒 |

**RGB 演示脚本**（共阳低电平点亮，每色 800ms）：
红 → 绿 → 蓝 → 黄（红+绿）→ 青（绿+蓝）→ 品红（红+蓝）→ 白（三色全亮）→ 全灭 300ms → 循环

按键在任何模式下都能立即响应，因为演示是按 20ms 节拍推进的，不是死等 800ms。

## 二、引脚定义

| 外设 | 引脚 | 有效电平 | 定义位置 |
|---|---|---|---|
| 红灯 R | PB5 | 低电平点亮 | `bsp/bsp_led.h` |
| 绿灯 G | PB1 | 低电平点亮 | `bsp/bsp_led.h` |
| 蓝灯 B | PB0 | 低电平点亮 | `bsp/bsp_led.h` |
| 蜂鸣器 | PA8 | 高电平发声（Q4 三极管驱动） | `beep/beep.h` |
| K1 | PA0 | 双方向自适应 | `key/bsp_key.h` |
| K2 | PC13 | 双方向自适应（后备域，需开 PWR/BKP 时钟） | `key/bsp_key.h` |

换板子只需改这三个头文件里的宏，业务代码不用动。

## 三、目录结构

```
Demo_Code/
├── User/
│   ├── main.c              主流程：模式状态机 + 演示节拍
│   ├── bsp/bsp_led.c/.h    RGB LED 驱动（LED_Set / LED_AllOff / LED_On/Off/Toggle）
│   ├── key/bsp_key.c/.h    按键扫描（软件消抖 + 双方向自适应 + 锁存）
│   ├── beep/beep.c/.h      蜂鸣器（两短一长 / SOS 两种节奏）
│   ├── delay/delay.c/.h    毫秒忙等延时（不用定时器、不占 SysTick）
│   └── stm32f10x_conf.h / stm32f10x_it.c/.h
├── Libraries/              CMSIS + 标准外设库
├── Project/RVMDK（uv4）/   Keil 工程文件
└── Output/                 编译产物（Hex_ZH.hex / Hex_ZH.axf）
```

## 四、编译与烧录

1. 打开 `Project/RVMDK（uv4）/iSO-STM32.uvprojx`
2. F7 编译，F8 下载（J-Link / ST-Link 按工程里已配的调试器）
3. 也可用命令行：`UV4.exe -r "Project\RVMDK（uv4）\iSO-STM32.uvprojx" -j0 -o build.log`

当前状态：**0 Error，0 Warning**，Code=1668 字节，RO-data=368，RW-data=8，ZI-data=1024。

## 五、合并来源

| 原位置 | 贡献的内容 |
|---|---|
| `D:\gongcheng\Demo_Code`（08:53 版） | RGB 演示脚本、三色融合顺序 |
| 桌面模板 `Demo_Code`（14:47 版） | bsp_led / bsp_key / delay 模块化拆分、SOS 完整实现 |
| 桌面模板 `Key_LED_Beep`（17:07 版） | 按键双方向自适应扫描算法 |
| `Git课程回放` | 无实际代码，未纳入 |

合并前的原始文件备份在 `D:\gongcheng\_历史备份\20261209_合并前\`。

## 六、注意事项

- 所有源文件为 **UTF-8 无 BOM** 编码。若 Keil 里中文注释显示乱码，去 Edit → Configuration → Encoding 改成 UTF-8 即可，不影响编译。
- 工程文件 `iSO-STM32.uvprojx` 目前被 `.gitignore` 排除，意味着克隆仓库后拿不到编译文件列表。建议把 `.gitignore` 里的 `*.uvprojx` 那一行去掉再提交，工程配置才能跟着走。
- `Output/`、`Listing/` 都是编译产物，`keilkill.bat` 可一键清空。