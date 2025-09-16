# CHIP-8 Emulator (C8EMU)

A lightweight and fully functional CHIP-8 emulator written in C++, featuring the classic PONG game by default.

## Features

- ✅ Complete CHIP-8 instruction set implementation (35 instructions)
- ✅ 64x32 pixel monochrome display
- ✅ 16-key keyboard input support
- ✅ Sound timer with beep alerts
- ✅ Delay timer functionality
- ✅ Default PONG game loading
- ✅ Native Windows GUI interface
- ✅ Double-buffered rendering for smooth display
- ✅ Comprehensive command-line debug logging system
- ✅ Configurable debug output levels

## System Requirements

- Windows 10/11
- Visual Studio 2022 (or higher)
- C++17 support

## Build and Run

1. Open `c8emu.sln` solution file in Visual Studio
2. Select Debug or Release configuration
3. Press F5 or click "Start Debugging" to build and run

## Usage

### Keyboard Mapping

CHIP-8 uses a 16-key keypad, mapped to PC keyboard as follows:

```
CHIP-8 Keypad Layout:  PC Keyboard Mapping:
1 2 3 C                1 2 3 4
4 5 6 D       =>       Q W E R  
7 8 9 E                A S D F
A 0 B F                Z X C V
```

### PONG Game Controls

Standard CHIP-8 PONG game controls:
- **Left paddle**: 1 (up) / Q (down)  
- **Right paddle**: 4 (up) / R (down)

**Note**: Different PONG ROM versions may use different control keys. If the above keys don't work, try:
- W/S combination or other key combinations
- Check the specific ROM documentation

## 项目结构

```
C8EMU/
├── c8emu.cpp          # 主程序和Windows GUI
├── c8emu.h            # 主程序头文件
├── chip8.h            # CHIP-8模拟器核心头文件
├── chip8_core.cpp     # CHIP-8模拟器核心实现
├── debug_config.h     # 调试配置文件
├── framework.h        # Windows框架头文件
├── Resource.h         # 资源定义
├── c8emu.rc           # 资源文件
├── c8emu.vcxproj      # Visual Studio项目文件
├── c8emu.sln          # Visual Studio解决方案文件
└── rom/
    └── PONG           # PONG游戏ROM文件
```

## 技术实现

### CHIP-8架构

- **内存**: 4KB (0x000-0xFFF)
- **寄存器**: 16个8位通用寄存器 (V0-VF)
- **索引寄存器**: 16位寄存器 I
- **程序计数器**: 16位 PC
- **堆栈**: 16层调用堆栈
- **计时器**: 延迟计时器和声音计时器
- **显示**: 64x32像素单色屏幕
- **字体集**: 内置0-F十六进制字符字体

### 指令集

支持完整的CHIP-8指令集，包括：
- 系统指令 (清屏、返回)
- 跳转和调用指令
- 条件跳转指令
- 寄存器操作指令
- 算术和逻辑运算指令
- 内存操作指令
- 显示指令
- 键盘输入指令
- 计时器指令

### 性能优化

- CPU频率: 600Hz
- 计时器频率: 60Hz
- 双缓冲渲染避免闪烁
- 高效的像素缓存系统

## ROM文件

项目包含一个PONG游戏ROM文件 (`rom/PONG`)。你也可以加载其他CHIP-8 ROM文件，只需替换该文件即可。

## 开发说明

### 代码结构

- `Chip8` 类：核心模拟器实现
- `WndProc`：Windows消息处理
- `RenderDisplay`：图形渲染
- `HandleKeyDown/Up`：键盘输入处理

### 添加新ROM

1. 将ROM文件复制到 `rom/` 目录
2. 重命名为 `PONG` 或修改代码中的文件名
3. 重新编译运行

### 调试功能

项目包含详细的调试日志系统，运行时会自动打开控制台窗口显示：

- **系统信息**: 启动、初始化、关闭过程
- **ROM加载**: 文件大小、内存地址、数据内容
- **CPU执行**: 指令周期统计、执行详情
- **显示更新**: 屏幕刷新统计
- **输入处理**: 按键映射信息
- **声音播放**: 蜂鸣声触发

#### 调试配置

可以通过修改 `debug_config.h` 文件来控制日志输出：

```cpp
// 基本调试模式 - 显示重要信息
constexpr bool DEBUG_MODE = true;

// 详细模式 - 显示CPU指令详情（大量输出）
constexpr bool VERBOSE_MODE = false;

// 各模块调试开关
constexpr bool DEBUG_INPUT = true;         // 输入调试
constexpr bool DEBUG_DISPLAY = true;       // 显示调试
constexpr bool DEBUG_SOUND = true;         // 声音调试
constexpr bool DEBUG_CPU = true;           // CPU调试
constexpr bool DEBUG_ROM = true;           // ROM调试
constexpr bool DEBUG_INSTRUCTIONS = true;  // 指令调试
constexpr bool DEBUG_STEP_BY_STEP = false; // 逐步指令调试（警告：会产生大量输出）
```

#### 日志输出示例

```
=== CHIP-8 Emulator Starting ===
Version: 1.0
Build: Release

[SYSTEM] Initializing CHIP-8 emulator...
[SYSTEM] CHIP-8 emulator initialized successfully
[ROM] Loading ROM file: rom/PONG
[ROM] File size: 44 bytes
[ROM] ROM data loaded to memory address 0x200-0x22B
[ROM] First 16 bytes: A2 2A 60 08 61 0C 62 04...
[ROM] ROM file loaded successfully
[WINDOW] Creating main window...
[WINDOW] Main window created successfully (640x320)
[SYSTEM] Initializing timer system...
[SYSTEM] CPU frequency: 600Hz, Timer frequency: 60Hz
[SYSTEM] Entering main loop, starting emulation...

[TIMER] Timer system started
[INSTR] 00E0 - Clear screen
[INSTR] D123 - Draw sprite: pos(8,12), height=4, I=0x22A
[INPUT] Key pressed: PC key=W -> CHIP-8 key=0x5
[CPU] Executed 1000 CPU cycles
[DISPLAY] Screen updated 60 times
[SOUND] Playing beep

# Step-by-step instruction debug (when enabled):
[CPU] #1 PC=0x200, Opcode=0xA22A [A22A] LD I, 0x22A - Set I = 0x22A -> PC=0x202
[CPU] #2 PC=0x202, Opcode=0x6008 [6008] LD V0, 0x08 - Set V0 = 0x08 -> PC=0x204
[CPU] #3 PC=0x204, Opcode=0x610C [610C] LD V1, 0x0C - Set V1 = 0x0C -> PC=0x206
```

## 许可证

本项目仅供学习和研究使用。

## 开发信息

本项目基于CHIP-8原始规格文档开发，遵循标准的CHIP-8虚拟机实现。

---

**享受经典的CHIP-8游戏体验！** 