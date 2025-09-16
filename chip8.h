#pragma once
#include <cstdint>
#include <array>
#include <string>
#include <cstdio>  // 用于printf调试输出

// CHIP-8 系统常量定义
constexpr int MEMORY_SIZE = 4096;      // 4KB 内存
constexpr int REGISTER_COUNT = 16;     // 16个通用寄存器 V0-VF
constexpr int STACK_SIZE = 16;         // 16层堆栈
constexpr int KEYPAD_SIZE = 16;        // 16键键盘
constexpr int DISPLAY_WIDTH = 64;      // 显示宽度
constexpr int DISPLAY_HEIGHT = 32;     // 显示高度
constexpr int FONTSET_SIZE = 80;       // 字体集大小
constexpr int FONTSET_START_ADDRESS = 0x50;  // 字体集起始地址
constexpr int START_ADDRESS = 0x200;   // 程序起始地址

/**
 * CHIP-8 模拟器核心类
 * 实现了完整的CHIP-8虚拟机功能
 */
class Chip8 {
public:
    // 构造函数
    Chip8();
    
    // 初始化系统
    void Initialize();
    
    // 加载ROM文件
    bool LoadROM(const std::string& filename);
    
    // 执行一个CPU周期
    void EmulateCycle();
    
    // 更新计时器
    void UpdateTimers();
    
    // 获取显示缓冲区（用于渲染）
    const std::array<std::array<bool, DISPLAY_WIDTH>, DISPLAY_HEIGHT>& GetDisplay() const;
    
    // 设置按键状态
    void SetKey(int key, bool pressed);
    
    // 检查是否需要重绘
    bool NeedRedraw() const;
    
    // 重置重绘标志
    void ResetDrawFlag();
    
    // 检查是否需要播放声音
    bool NeedSound() const;
    
    // 调试功能：打印寄存器状态
    void PrintRegisters() const;

private:
    // 系统内存
    std::array<uint8_t, MEMORY_SIZE> memory;
    
    // CPU寄存器
    std::array<uint8_t, REGISTER_COUNT> V;  // V0-VF 寄存器
    uint16_t I;                             // 索引寄存器
    uint16_t pc;                            // 程序计数器
    
    // 堆栈
    std::array<uint16_t, STACK_SIZE> stack;
    uint8_t sp;                             // 堆栈指针
    
    // 计时器
    uint8_t delay_timer;                    // 延迟计时器
    uint8_t sound_timer;                    // 声音计时器
    
    // 输入/输出
    std::array<bool, KEYPAD_SIZE> keypad;   // 键盘状态
    std::array<std::array<bool, DISPLAY_WIDTH>, DISPLAY_HEIGHT> display; // 显示缓冲区
    
    // 系统状态
    bool draw_flag;                         // 重绘标志
    uint16_t opcode;                        // 当前指令
    
    // 字体集数据
    static const std::array<uint8_t, FONTSET_SIZE> fontset;
    
    // 指令执行函数
    void ExecuteInstruction(uint16_t opcode);
    
    // 各类指令的具体实现
    void OP_00E0();  // CLS - 清屏
    void OP_00EE();  // RET - 从子程序返回
    void OP_1nnn();  // JP addr - 跳转到地址nnn
    void OP_2nnn();  // CALL addr - 调用子程序
    void OP_3xkk();  // SE Vx, byte - 如果Vx == kk则跳过下一条指令
    void OP_4xkk();  // SNE Vx, byte - 如果Vx != kk则跳过下一条指令
    void OP_5xy0();  // SE Vx, Vy - 如果Vx == Vy则跳过下一条指令
    void OP_6xkk();  // LD Vx, byte - 设置Vx = kk
    void OP_7xkk();  // ADD Vx, byte - 设置Vx = Vx + kk
    void OP_8xy0();  // LD Vx, Vy - 设置Vx = Vy
    void OP_8xy1();  // OR Vx, Vy - 设置Vx = Vx OR Vy
    void OP_8xy2();  // AND Vx, Vy - 设置Vx = Vx AND Vy
    void OP_8xy3();  // XOR Vx, Vy - 设置Vx = Vx XOR Vy
    void OP_8xy4();  // ADD Vx, Vy - 设置Vx = Vx + Vy，VF = carry
    void OP_8xy5();  // SUB Vx, Vy - 设置Vx = Vx - Vy，VF = NOT borrow
    void OP_8xy6();  // SHR Vx {, Vy} - 设置Vx = Vx SHR 1
    void OP_8xy7();  // SUBN Vx, Vy - 设置Vx = Vy - Vx，VF = NOT borrow
    void OP_8xyE();  // SHL Vx {, Vy} - 设置Vx = Vx SHL 1
    void OP_9xy0();  // SNE Vx, Vy - 如果Vx != Vy则跳过下一条指令
    void OP_Annn();  // LD I, addr - 设置I = nnn
    void OP_Bnnn();  // JP V0, addr - 跳转到地址nnn + V0
    void OP_Cxkk();  // RND Vx, byte - 设置Vx = random byte AND kk
    void OP_Dxyn();  // DRW Vx, Vy, nibble - 在(Vx, Vy)处绘制n字节的精灵图
    void OP_Ex9E();  // SKP Vx - 如果按下Vx键则跳过下一条指令
    void OP_ExA1();  // SKNP Vx - 如果没按下Vx键则跳过下一条指令
    void OP_Fx07();  // LD Vx, DT - 设置Vx = delay timer value
    void OP_Fx0A();  // LD Vx, K - 等待按键，存储在Vx中
    void OP_Fx15();  // LD DT, Vx - 设置delay timer = Vx
    void OP_Fx18();  // LD ST, Vx - 设置sound timer = Vx
    void OP_Fx1E();  // ADD I, Vx - 设置I = I + Vx
    void OP_Fx29();  // LD F, Vx - 设置I = Vx字符的字体位置
    void OP_Fx33();  // LD B, Vx - 存储Vx的BCD表示
    void OP_Fx55();  // LD [I], Vx - 存储寄存器V0到Vx到内存
    void OP_Fx65();  // LD Vx, [I] - 从内存读取到寄存器V0到Vx
    
    // 随机数生成器
    uint8_t GetRandomByte();
}; 