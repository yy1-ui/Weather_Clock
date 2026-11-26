# 天气时钟 | STM32F407 + FreeRTOS + ST7789

基于 STM32F407VET6 的桌面天气时钟。240×320 彩屏上显示三块内容：

- **时间与日期**：RTC 本地走时，上电后由网络 SNTP 校时，此后每小时校准一次（失败则 1 秒后重试）
- **室内温湿度**：SHT30 传感器，走 I2C
- **室外天气**：ESP32-C3 通过 WiFi 请求心知天气 API，STM32 经 USART2 用 AT 指令取回

```
ESP32-C3 ──USART2──┐
                   ├──► STM32F407 ──SPI2──► ST7789 240×320
SHT30 ─────I2C1────┘
```

## 功能

- 三页面切换：开机欢迎页 → WiFi 连接状态页 → 主页面
- WiFi 每 5 秒巡检一次，掉线自动重连
- 时间、温湿度、天气分区局部刷新，避免整屏重绘
- 全屏刷新约 118 ms：240×320×2 字节 ÷ SPI2 10.5 Mbit/s
- 串口 log 输出（USART1，115200）

## 硬件清单

| 部件 | 型号 | 说明 |
| --- | --- | --- |
| 主控 | STM32F407VET6 | 512 KB Flash / 192 KB RAM，168 MHz |
| 屏幕 | 2.4 寸 TFT，ST7789 驱动 | 240×320，SPI 接口 |
| 温湿度 | SHT30 | I2C 接口 |
| 联网模块 | ESP32-C3 | 需预先烧录 **AT 固件**，以 115200 波特率串口通信 |

## 接线

### ST7789 屏幕（SPI2）

| 屏幕引脚 | STM32 引脚 | 说明 |
| --- | --- | --- |
| SCL | PB13 | SPI2_SCK |
| SDA / MOSI | PC3 | SPI2_MOSI |
| SDO / MISO | PC2 | SPI2_MISO |
| CS | PE2 | 片选，软件控制 |
| RES | PE3 | 复位 |
| DC | PE4 | 数据/命令选择 |
| BL | PE5 | 背光 |
| VCC / GND | 3.3V / GND | 共地 |

### SHT30（I2C1）

| 传感器引脚 | STM32 引脚 | 说明 |
| --- | --- | --- |
| SCL | PB8 | I2C1_SCL，AF4 开漏，外部需上拉 |
| SDA | PB7 | I2C1_SDA |
| VCC / GND | 3.3V / GND | |

### ESP32-C3（USART2）

| ESP32 引脚 | STM32 引脚 | 说明 |
| --- | --- | --- |
| TX | PA3 | USART2_RX（交叉接线） |
| RX | PA2 | USART2_TX |
| GND | GND | 必须共地 |

### 调试串口（USART1）

PA9 = TX，PA10 = RX，115200 8N1，接 USB-TTL 看 printf 日志。

## 软件架构

分四层，依赖单向：`app/` → `driver/` → `firmware/` + `third_lib/`。

运行时是 5 个任务 + 2 条队列，核心原则是**事件源只管投递，执行者独享硬件**：

| 任务 | 职责 |
| --- | --- |
| init | 开机流程：外设初始化 → 欢迎页 → 连接 WiFi → 主页面，完成后自我删除 |
| ui | 全系统唯一能操作 LCD 的任务，从 UI 队列取绘制命令并执行 |
| work | 串行执行业务：校时、查天气、读传感器输入 |
| 定时器服务 | 运行 5 个软件定时器的回调 |
| 空闲 | FreeRTOS 空闲任务 |

- **UI 队列**：页面只投递"画什么"（填色 / 写字 / 画图，用 struct + union + struct 的变体消息表达），由 ui 任务统一刷屏，SPI 访问天然互斥，不需要额外互斥锁。
- **work 队列**：定时器回调只把"函数指针 + 参数"打包入队，由 work 任务逐个执行，保证同一时刻只有一个执行者在操作外设。
- 字符串入队前深拷贝（`pvPortMalloc`），画完释放，避免栈上临时数组的悬垂指针。

## 目录结构

```
.
├── app/                  应用层
│   ├── page/             各页面绘制（欢迎页 / WiFi 页 / 主页面）
│   ├── font/  image/     字模与图片资源
│   ├── bord/             板上资源初始化
│   ├── app.c  ui.c       开机流程、UI 任务与队列
│   ├── workqueue.c       work 队列
│   ├── weather.c         天气 JSON 解析
│   ├── wifi.c            WiFi 连接与巡检
│   └── secrets.h.example WiFi / API 配置模板
├── driver/               外设驱动
│   ├── st7789/           LCD，SPI2 + DMA 分块传输
│   ├── esp_at/           ESP32 AT 指令封装
│   ├── SHT30/  rtc/  key/  led/  usart/  time_delay/
├── firmware/             ST 标准外设库 + CMSIS
├── third_lib/freertos/   FreeRTOS 10.4.3
└── mdk/                  Keil MDK 工程（stm32f407.uvprojx）
```

## 快速开始

1. 克隆仓库：

   ```bash
   git clone https://github.com/yy1-ui/Weather_Clock.git
   ```

2. 配置个人信息（**必须**，否则编译不过）：

   ```bash
   cd Weather_Clock/app
   cp secrets.h.example secrets.h
   ```

   然后编辑 `app/secrets.h`，填入自己的 WiFi 和心知天气配置：

   ```c
   #define WIFI_SSID   "your_wifi_ssid"
   #define WIFI_PASSWD "your_wifi_password"
   #define WEATHER_URL "https://api.seniverse.com/v3/weather/now.json?key=YOUR_API_KEY&location=YOUR_CITY_CODE&language=en&unit=c"
   ```

   > `secrets.h` 已被 `.gitignore` 忽略，不会进入版本库。

3. 用 Keil MDK 打开 `mdk/stm32f407.uvprojx`，编译并下载到板子。

4. 给 ESP32-C3 烧录官方 AT 固件（本工程依赖 `AT+CWMODE` / `AT+CWJAP` / `AT+HTTPCLIENT` / `AT+CIPSNTPTIME?` 等指令）。

5. 接上 USART1 的 USB-TTL，115200 波特率查看启动日志。

## 实现要点

- **AT 通信**：DMA 发送命令 → RXNE 中断逐字节接收 → 按行匹配 ACK（OK / ERROR / busy / ready）→ 二值信号量唤醒等待中的任务。每次发命令前先清空接收缓冲和遗留信号量，防止上下条命令的回答串到一起；遇到 busy 重试 3 次，ERROR 直接判定失败。
- **屏幕传输**：DMA 计数器是 16 位，单次最多 65535 次传输，一帧 153600 字节装不下，因此按块发送、块间用 DMA 完成中断的信号量衔接，单块超时 100 ms 则放弃本帧。单色填充时源地址不递增，省一半带宽。
- **校时防抖**：从 RTC 连读两次时间，两次一致才采用，避免"秒进位撕裂"导致日期和时间不一致。
- **失败自恢复**：SNTP 校时失败 1 秒后重试，WiFi 断线 5 秒内被巡检发现并重连。

## License

MIT
