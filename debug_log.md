# STM32 温湿度采集与 OLED 显示系统——调试日志

## 1. 文档说明

本文档记录“基于 STM32F103C8T6 的温湿度采集与 OLED 显示系统”开发过程中实际遇到的问题、分析过程、解决方法及验证结果。

开发时间线：

- **2026-12-10（Day 1）**：环境搭建、CubeMX 最小工程、Keil AC5 切换 AC6
- **2026-12-14（Day 2）**：ST-Link 排错、驱动文件链接错误、LED 点灯、OLED 初步显示 `88`
- **2026-12-15（Day 3）**：接入 DHT11、供电掉线排查、PA13 锁 SWD 恢复、基础温湿度显示（16℃ / 54%）
- **2026-12-16（Day 4）**：OLED 界面优化上板验证（19℃ / 63%）与文档整理

## 2. 调试记录

### 2.1 Keil 默认 AC5 编译器缺失（2026-12-10，Day 1）

**现象：**

CubeMX 生成工程后在 Keil 中 Rebuild，报错：

```text
Target 'F103_Minimal' uses ARM-Compiler 'Default Compiler Version 5' which is not available.
Rebuild aborted.
```

**原因分析：**

新版 Keil MDK 不再默认自带 ARM Compiler 5（AC5），而 CubeMX 生成工程默认配置指向 AC5。

**解决方法：**

打开 Options for Target → Target，将 ARM Compiler 从默认 AC5 切换为 ARM Compiler 6（AC6），保存后重新编译。

**验证结果：**

重新编译达到 0 Error，工程可正常编译与后续烧录。

---

### 2.2 ST-Link 无法识别目标芯片（2026-12-14，Day 2）

**现象：**

连接 ST-Link 后，Keil 提示：

```text
No target connected
Cannot enter Debug Mode
```

**原因分析：**

初始连接过程中，ST-Link 接线插错接口，导致 SWD 通信无法正常建立。

**定位过程：**

1. 检查 ST-Link 与核心板之间的连接。
2. 核对 SWD 接口线序。
3. 检查 SWDIO、SWCLK 和 GND 是否正确连接。
4. 对 ST-Link 固件进行升级。
5. 重新尝试连接目标芯片。

**解决方法：**

纠正接线，并升级 ST-Link 固件。

**验证结果：**

ST-Link 成功识别芯片，读取到 IDCODE：

```text
0x1BA01477
```

说明 SWD 通信恢复正常。

---

### 2.3 OLED 和 DHT11 驱动加入后出现链接错误（2026-12-14，Day 2）

**现象：**

将 `oled.c` 和 `dht11.c` 加入项目后，Keil 编译出现以下错误：

```text
L6218E Undefined symbol OLED_Init
L6218E Undefined symbol OLED_Clear
L6218E Undefined symbol OLED_ShowNum
```

**原因分析：**

虽然驱动源文件已经放入工程目录，但没有通过 Keil 的工程管理功能将对应 `.c` 文件加入工程组，导致编译链接阶段无法找到相关函数实现。

**定位过程：**

1. 检查函数声明及调用位置。
2. 确认驱动文件是否存在。
3. 检查 Keil 工程组中的源文件列表。
4. 发现对应驱动文件没有加入工程组。

**解决方法：**

使用 Keil 的 `Add Existing Files to Group`，将 `oled.c`、`dht11.c` 添加到 `Application/User/Core` 工程组。

**验证结果：**

重新编译后，相关 Undefined symbol 链接错误得到解决。

---

### 2.4 接入 OLED 和 DHT11 后下载失败（2026-12-15，Day 3）

**现象：**

连接 OLED 和 DHT11 后，程序下载过程中出现：

```text
ST-LINK USB communication error
Flash Download failed
```

**原因分析：**

判断可能与 ST-Link 3.3V 供电能力不足或接线松动有关。接入外设后，原有供电方式无法满足整个系统的稳定工作需求。

**定位过程：**

1. 检查 ST-Link 与核心板之间的连接。
2. 排查外设接入后出现的供电问题。
3. 重点考虑 ST-Link 3.3V 输出带载能力不足的可能性。
4. 调整核心板供电方式进行验证。

**解决方法：**

改为核心板 Type-C 独立供电。ST-Link 只保留：

- GND
- SWDIO
- SWCLK

不再使用 ST-Link 3.3V 为核心板和外设供电。

**验证结果：**

调整供电方式后，下载调试恢复正常。

---

### 2.5 PA13 配置错误导致 SWD 调试接口失效（2026-12-15，Day 3）

**现象：**

在 STM32CubeMX 中误将 PA13（SWDIO）配置为普通 GPIO，并生成、烧录了程序。之后 Keil 再次连接芯片时提示：

```text
No target connected
```

无法正常进行 SWD 调试。

**原因分析：**

PA13 是 STM32F103C8T6 的 SWDIO 调试数据引脚。将其配置为普通 GPIO 并烧录后，芯片上电时关闭了原有 SWD 调试功能，导致 ST-Link 无法正常连接。

**定位过程：**

1. 检查 ST-Link 接线。
2. 确认下载器与核心板之间的连接没有明显问题，且电脑能识别 ST-Link、OLED 仍可运行，判断芯片未损坏。
3. 回溯此前 CubeMX 中 PA13 的 GPIO 配置修改。
4. 判断问题由 SWD 调试接口被用户程序关闭导致。

**解决方法：**

采用 BOOT0 启动方式恢复芯片识别：

1. 断电。
2. 将 BOOT0 临时连接到 3.3V。
3. 重新上电，进入系统 Bootloader，绕过用户程序。
4. 使用 ST-Link 重新识别芯片。
5. 确认可以读取 IDCODE `0x1BA01477`。
6. 返回 CubeMX，将 SYS Debug 重新设置为 Serial Wire。
7. 重新生成工程并烧录修复后的程序。
8. 将 BOOT0 恢复连接至 GND。

**验证结果：**

ST-Link 恢复识别，SWD 下载调试功能恢复，芯片能够正常启动运行。

---

### 2.6 OLED 黑屏及 I2C 地址排查（2026-12-15，Day 3）

**现象：**

OLED 显示功能调试过程中，需要排查显示屏黑屏及软件 I2C 通信问题。

**原因分析与排查重点：**

主要关注两个方面：

1. I2C 地址格式问题。
2. SSD1306 电荷泵初始化问题。

I2C 地址需要区分：

- 7 位地址：`0x3C`
- 左移一位后的 8 位写地址：`0x78`

另外，SSD1306 初始化时需要配置电荷泵开启命令：

```c
0x8D
0x14
```

如果电荷泵没有正确开启，会导致 OLED 无法正常显示。

**解决方法：**

核对软件 I2C 地址使用方式，将 PB6/PB7 配置为开漏输出并开启上拉，检查 SSD1306 初始化命令中的电荷泵配置。

**验证结果：**

确认接线、地址与初始化序列后，OLED 成功显示固定数字 `88`，说明软件 I2C 与 OLED 初始化链路正常；随后接入 DHT11，显示基础温湿度 `16℃ / 54%`。

---

### 2.7 界面优化上板验证（2026-12-16，Day 4）

**优化内容：**

1. 5×7 字库做 2 倍点阵扩展，放大温湿度主数据。
2. 增加标题 `ENV MONITOR`、状态行 `Status: OK` 和底部 `T:`、`H:` 进度条。
3. 批量 I2C 写入，减少 Start/Stop 次数。
4. 固定宽度字符串覆盖刷新，避免整屏清屏闪烁。
5. 读取失败显示 `--` 和 `ERROR`。

**验证结果：**

烧录优化版程序后，实物 OLED 正常显示：

- `ENV MONITOR`
- `Temp:19 C`
- `Humi:63 %`
- `Status: OK`
- 两条温湿度进度条

对 DHT11 哈气后，湿度数值上升，确认数据为实时采集。

---

## 3. 调试结果汇总

| 序号 | 日期 | 问题 | 处理方式 | 验证结果 |
|---|---|---|---|---|
| 1 | 2026-12-10 | Keil 默认 AC5 缺失 | Target 切换为 AC6 | 0 Error 编译通过 |
| 2 | 2026-12-14 | ST-Link 提示 No target connected | 核对线序并升级 ST-Link 固件 | 读取到 IDCODE `0x1BA01477` |
| 3 | 2026-12-14 | OLED/DHT11 驱动 Undefined symbol | 将驱动 `.c` 文件加入 Keil 工程组 | 链接错误解决 |
| 4 | 2026-12-15 | ST-LINK USB communication error、Flash Download failed | 核心板 Type-C 独立供电，ST-Link 仅连接 GND、SWDIO、SWCLK | 下载调试恢复 |
| 5 | 2026-12-15 | PA13 配置为 GPIO 后 SWD 失效 | BOOT0 拉高进入系统 Bootloader，恢复 Serial Wire 配置 | 芯片重新识别，SWD 恢复 |
| 6 | 2026-12-15 | OLED 黑屏及地址疑问 | 排查 `0x3C/0x78` 地址格式和 SSD1306 电荷泵初始化 | 显示 `88`，后续正常显示温湿度 |
| 7 | 2026-12-16 | 界面优化验证 | 2 倍字库、批量写入、覆盖刷新、进度条 | 实测 `Temp:19 C / Humi:63 %` |

## 4. 项目最终运行验证

- 2026-12-15 基础显示阶段实测：温度 16℃、湿度 54%。
- 2026-12-16 界面优化后实测：温度 19℃、湿度 63%。
- 对传感器哈气后，OLED 显示的湿度数值上升。
- 显示界面实现了温湿度主数据、单位、标题、状态行及进度条；读取失败时显示 `--` 和 `ERROR`，避免将无效数据误显示为 99。

## 5. 调试总结

本项目开发过程中，除了完成基本功能，还经历了硬件连接、供电、工程配置、编译链接和调试接口等多个层面的问题排查。

通过实际操作，逐步熟悉了：

- ST-Link 与 SWD 接口连接及芯片识别。
- Keil 工程组管理和源文件链接。
- STM32 外设接入后的供电排查。
- PA13/SWDIO 配置错误后的芯片恢复。
- 软件 I2C 地址格式及 SSD1306 初始化配置。
- DHT11 单总线通信时序和异常处理。

这些调试过程构成了本项目从搭建、驱动实现、问题定位到功能验证的实际开发记录。