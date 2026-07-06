# 溅射仪真空度监测系统

基于龙芯 2K0300 + Qt5 的溅射仪真空度监测系统。

## 项目结构

```
SputterMeter/
├── CMakeLists.txt          # CMake 构建配置
├── main.cpp                # 程序入口
├── config/
│   └── calibration.json    # 标定数据
├── resources/
│   ├── resources.qrc       # Qt 资源文件
│   └── styles/
│       └── style.qss       # 界面样式表
└── src/
    ├── core/               # 核心算法
    │   ├── AdcInterpolation.h/cpp   # ADC 插值算法
    │   ├── DataFilter.h/cpp         # 数据滤波器
    │   └── VacuumCalculator.h/cpp   # 真空度计算器
    ├── communication/      # 通信模块
    │   ├── Protocol.h/cpp           # 通信协议
    │   └── SerialPortManager.h/cpp  # 串口管理
    └── ui/                 # 界面模块
        ├── MainWindow.h/cpp         # 主窗口
        ├── GaugeWidget.h/cpp        # 仪表盘组件
        └── ChartWidget.h/cpp        # 实时曲线图
```

## 编译方法

### 交叉编译（在 x86 主机上编译）

```bash
# 1. 创建构建目录
mkdir build && cd build

# 2. 配置 CMake（按 loong01 参考工程的交叉环境）
cmake .. -DCMAKE_TOOLCHAIN_FILE=../cmake/toolchains/ls2k0300-loongarch64.cmake

# 3. 编译
make -j$(nproc)

# 4. 部署到目标板
scp bin/SputterMeter root@<目标板IP>:/opt/
```

### 按 `loong01` 参考工程交叉编译

当前仓库已经按 `/home/xiaom/Qt_project/loong01` 的可运行环境补好一份 CMake 工具链：`cmake/toolchains/ls2k0300-loongarch64.cmake`。

这套环境对应：

- 交叉编译器：`/opt/ls_2k0300_env/loongson-gnu-toolchain-8.3-x86_64-loongarch64-linux-gnu-rc1.6`
- Qt：`/home/xiaom/loongnix/arm-qt`
- 目标架构：`loongarch64`
- 目标 ABI：`lp64d`

直接编译：

```bash
mkdir -p build-loongarch64 && cd build-loongarch64

cmake .. \
  -DCMAKE_TOOLCHAIN_FILE=../cmake/toolchains/ls2k0300-loongarch64.cmake

cmake --build . -j$(nproc)
```

如果你的工具链或 Qt 安装路径发生变化，也可以覆盖默认值：

```bash
cmake .. \
  -DCMAKE_TOOLCHAIN_FILE=../cmake/toolchains/ls2k0300-loongarch64.cmake \
  -DLS2K0300_TOOLCHAIN_ROOT=/opt/ls_2k0300_env/loongson-gnu-toolchain-8.3-x86_64-loongarch64-linux-gnu-rc1.6 \
  -DLS2K0300_QT_ROOT=/home/xiaom/loongnix/arm-qt
```

### 这套配置和 `loong01` 的对应关系

`loong01` 当前使用的是：

- `qmake`：`/home/xiaom/loongnix/arm-qt/bin/qmake`
- 编译器：`loongarch64-linux-gnu-gcc/g++`
- mkspec：`linux-loongarch64-gnu-g++`
- 编译选项：`-march=loongarch64 -mabi=lp64d`

当前仓库新增的 `cmake/toolchains/ls2k0300-loongarch64.cmake` 已按这几项保持一致。

### 交叉编译后的检查清单

1. `file build-loongarch64/bin/SputterMeter` 确认产物是 `LoongArch`
2. `readelf -d build-loongarch64/bin/SputterMeter` 检查依赖的 `Qt5Core`、`Qt5Widgets`、`Qt5SerialPort`、`Qt5Charts`
3. 部署到板子后执行 `ldd /opt/SputterMeter`，确认都能在板端解析到 `/usr/lib64` 或你的部署目录
4. 若板端没有 `Qt5Charts` 或 `Qt5SerialPort`，需要补齐运行库再启动

### 本地编译（在龙芯板上直接编译）

```bash
mkdir build && cd build
cmake ..
make -j4
./bin/SputterMeter
```

## 依赖

- Qt 5.15+
- Qt SerialPort 模块
- Qt Charts 模块

## 通信协议

### 帧格式

| 字段 | 长度 | 说明 |
|------|------|------|
| 帧头 | 2B | 0xAA 0x55 |
| 长度 | 1B | 数据区长度 |
| 命令 | 1B | 命令字 |
| 数据 | nB | 数据区 |
| 校验 | 1B | 累加和校验 |
| 帧尾 | 1B | 0x0D |

### 命令字

| 命令 | 值 | 说明 |
|------|-----|------|
| ADC_DATA | 0x01 | ADC 数据上报 |
| HEARTBEAT | 0x02 | 心跳包 |
| START_SAMPLE | 0x05 | 开始采样 |
| STOP_SAMPLE | 0x06 | 停止采样 |

## STM32 下位机配置

下位机需要按照上述协议格式发送 ADC 数据：

```c
// ADC 数据包结构
typedef struct {
    uint16_t adc1;      // ADC 通道1 值
    uint16_t adc2;      // ADC 通道2 值
    uint32_t timestamp; // 时间戳 (ms)
} AdcDataPacket;
```

## 功能特性

- ✅ 实时真空度显示（仪表盘）
- ✅ 电流/电阻监测
- ✅ 实时数据曲线
- ✅ 数据导出 (CSV)
- ✅ 现代化深色主题界面
- ✅ 自适应滤波算法
- ✅ 查表插值计算

## 许可证

MIT License
