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
│   ├── main.c              主流程：DHT11 采样周期 + 串口打印
│   ├── bsp/bsp_led.c/.h    RGB LED 驱动（LED_Set / LED_AllOff / LED_On/Off/Toggle）
│   ├── bsp/bsp_dht11.c/.h  DHT11 单总线温湿度驱动（DATA->PE6）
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

当前状态：**0 Error，0 Warning**，Code=6184 字节，RO-data=1880，RW-data=68，ZI-data=1476。

## 四之二、DHT11 温湿度实时监测（串口输出）

- 驱动：`User/bsp/bsp_dht11.c/.h`；主流程在 `User/main.c`
- 接线：DHT11 `DATA -> PE6`（野火指南者板载温湿度接口，模块有网格孔的一面朝板外插），
  VCC 3.3V、GND；裸传感器要在 DATA 与 VCC 之间加 4.7k 上拉
- 输出：USART1 PA9/PA10，**115200-8-N-1**，每 2.5s 一行
  `#12  T=23.4C  H=45.0%RH`（设备只发 ASCII，串口助手不会乱码）
- 时序按奥松 DHT11 说明书对齐：起始拉低 20ms、应答 83us+87us、
  bit0=26~28us 高电平 / bit1=70us、温度低字节 bit7 为符号位
- 说明书的三条硬约束都遵守了：上电等 2s 再通信、两次间隔 ≥2s、
  上电连读两次（第一次丢弃，第二次才是当前环境值）
- 失败的读会打印 `FAIL: no response / checksum error`，并重试 3 次
- 微秒延时用 DWT 周期计数器（0xE0001004），不占定时器、不受 1ms 中断影响
- K1(PA0) 仍可提前采样一次（守 2s 最小间隔），K2(PC13) 保留蜂鸣器档位切换

> 加 DHT11 之前的 `main.c` 备份在 `User/main_before_dht11.c`。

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

## 七、FreeRTOS 改造（当前版本，以此节为准）

内核：FreeRTOS-Kernel **V10.4.6**，源码在 `FreeRTOS/`，移植层 `portable/RVDS/ARM_CM3`（配合 Keil ARMCC5），内存管理 `heap_4.c`。配置文件 `User/FreeRTOSConfig.h`：1kHz 节拍、7 个优先级、堆 8KB、开启栈溢出与 malloc 失败钩子。

**原来靠中断/主循环干的活，现在全在任务里**（`User/app_tasks.c`）：

| 任务 | 优先级 | 周期 | 接管了什么 |
|---|---|---|---|
| `UART` | 3 | 20ms 轮询 + 队列阻塞 | 原 `main` 里 `while(1)` 调 `USART_Process()`；顺带打印 DHT11 结果 |
| `DHT11` | 2 | 2.5s 或 K1 通知 | 原 2.5s 轮询采样，结果走队列交给 UART 任务 |
| `KEY` | 2 | 20ms | 原 EXTI0 / EXTI15_10 中断（改为轮询扫描，20ms 兼作消抖） |
| `LED` | 1 | 500ms | 原 SysTick 1ms 计数翻转 PB5 |
| `BEEP` | 1 | 500ms | 原 TIM3 更新中断，间歇鸣叫节拍 |

要点：

- `SysTick_Handler` / `PendSV_Handler` / `SVC_Handler` 已由移植层接管（`FreeRTOSConfig.h` 里做了宏映射），业务代码**不能**再自己配 SysTick 或写这三个中断函数。
- `main.c` 只做 `NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4)` → 外设初始化 → `App_TasksStart()` → `vTaskStartScheduler()`。
- `USART1_IRQHandler` 保留在 `main.c`，中断里只搬字节、不调 RTOS 接口，优先级 1（高于 `configMAX_SYSCALL_INTERRUPT_PRIORITY=5`），所以 DHT11 收码的 4ms 临界区里串口也不会丢字节。
- DHT11 起始信号拉低 20ms 改成 `vTaskDelay(20)` 让出 CPU，只有约 4ms 的收码段用 `taskENTER_CRITICAL()` 包住。
- Keil 里新增了一个 **FreeRTOS 分组**（只是工程树里的归类，磁盘上对应 `Demo_Code/FreeRTOS/`，没有新建副本工程），只编译 `tasks.c`、`queue.c`、`list.c`、`port.c`、`heap_4.c`；`configUSE_TIMERS=0`、`configQUEUE_REGISTRY_SIZE=0`（后者是因为 ARMCC5 按 C90 编译，注册表那段代码是 C99 写法会报 `#268`）。
- 全量重建结果：**0 Error / 0 Warning，Code=12088，ZI-data=9908**（含 8KB 堆）。
