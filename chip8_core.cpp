#include "chip8.h"
#include "debug_config.h"
#include <fstream>
#include <random>
#include <cstring>

// CHIP-8 字体集数据（0-F的十六进制字符）
const std::array<uint8_t, FONTSET_SIZE> Chip8::fontset = {
    0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
    0x20, 0x60, 0x20, 0x20, 0x70, // 1
    0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
    0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
    0x90, 0x90, 0xF0, 0x10, 0x10, // 4
    0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
    0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
    0xF0, 0x10, 0x20, 0x40, 0x40, // 7
    0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
    0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
    0xF0, 0x90, 0xF0, 0x90, 0x90, // A
    0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
    0xF0, 0x80, 0x80, 0x80, 0xF0, // C
    0xE0, 0x90, 0x90, 0x90, 0xE0, // D
    0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
    0xF0, 0x80, 0xF0, 0x80, 0x80  // F
};

/**
 * 构造函数
 */
Chip8::Chip8() {
    Initialize();
}

/**
 * 初始化CHIP-8系统
 */
void Chip8::Initialize() {
    pc = START_ADDRESS;  // 程序计数器从0x200开始
    opcode = 0;
    I = 0;
    sp = 0;
    
    // 清空内存、寄存器、堆栈
    memory.fill(0);
    V.fill(0);
    stack.fill(0);
    keypad.fill(false);
    
    // 清空显示缓冲区
    for (auto& row : display) {
        row.fill(false);
    }
    
    // 重置计时器
    delay_timer = 0;
    sound_timer = 0;
    draw_flag = false;
    
    // 加载字体集到内存
    std::copy(fontset.begin(), fontset.end(), memory.begin() + FONTSET_START_ADDRESS);
}

/**
 * 加载ROM文件到内存
 */
bool Chip8::LoadROM(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary | std::ios::ate);
    
    if (!file.is_open()) {
        DEBUG_PRINT_ROM("[ROM] ERROR: Cannot open file %s\n", filename.c_str());
        return false;
    }
    
    // 获取文件大小
    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);
    
    DEBUG_PRINT_ROM("[ROM] File size: %lld bytes\n", size);
    
    // 检查ROM大小是否合法
    if (size > (MEMORY_SIZE - START_ADDRESS)) {
        DEBUG_PRINT_ROM("[ROM] ERROR: ROM file too large (%lld > %d)\n", size, MEMORY_SIZE - START_ADDRESS);
        file.close();
        return false;
    }
    
    // 读取ROM数据到内存
    file.read(reinterpret_cast<char*>(&memory[START_ADDRESS]), size);
    file.close();
    
    DEBUG_PRINT_ROM("[ROM] ROM data loaded to memory address 0x%03X-0x%03X\n", 
           START_ADDRESS, START_ADDRESS + (int)size - 1);
    
    // 显示前16字节的内容
    DEBUG_PRINT_ROM("[ROM] First 16 bytes: ");
    for (int i = 0; i < 16 && i < size; i++) {
        DEBUG_PRINT_ROM("%02X ", memory[START_ADDRESS + i]);
    }
    DEBUG_PRINT_ROM("\n");
    
    return true;
}

/**
 * 执行一个CPU周期
 */
void Chip8::EmulateCycle() {
    // 获取指令（2字节，大端序）
    opcode = (memory[pc] << 8u) | memory[pc + 1];
    
    // 每1000条指令输出一次详细信息
    static int instructionCount = 0;
    instructionCount++;
    
    if (DEBUG_STEP_BY_STEP || (VERBOSE_MODE && (instructionCount <= 10 || instructionCount % 1000 == 0))) {
        DEBUG_PRINT_STEP("[CPU] #%d PC=0x%03X, Opcode=0x%04X", instructionCount, pc, opcode);
    }
    
    // 增加程序计数器
    pc += 2;
    
    // 执行指令
    ExecuteInstruction(opcode);
    
    if (DEBUG_STEP_BY_STEP || (VERBOSE_MODE && (instructionCount <= 10 || instructionCount % 1000 == 0))) {
        DEBUG_PRINT_STEP(" -> PC=0x%03X\n", pc);
    }
}

/**
 * 更新计时器
 */
void Chip8::UpdateTimers() {
    if (delay_timer > 0) {
        --delay_timer;
    }
    
    if (sound_timer > 0) {
        --sound_timer;
    }
}

/**
 * 获取显示缓冲区
 */
const std::array<std::array<bool, DISPLAY_WIDTH>, DISPLAY_HEIGHT>& Chip8::GetDisplay() const {
    return display;
}

/**
 * 设置按键状态
 */
void Chip8::SetKey(int key, bool pressed) {
    if (key >= 0 && key < KEYPAD_SIZE) {
        keypad[key] = pressed;
    }
}

/**
 * 检查是否需要重绘
 */
bool Chip8::NeedRedraw() const {
    return draw_flag;
}

/**
 * 重置重绘标志
 */
void Chip8::ResetDrawFlag() {
    draw_flag = false;
}

/**
 * 检查是否需要播放声音
 */
bool Chip8::NeedSound() const {
    return sound_timer > 0;
}

/**
 * 执行指令
 */
void Chip8::ExecuteInstruction(uint16_t opcode) {
    // 解析指令参数
    uint8_t x = (opcode & 0x0F00u) >> 8u;
    uint8_t y = (opcode & 0x00F0u) >> 4u;
    uint8_t kk = opcode & 0x00FFu;
    uint16_t nnn = opcode & 0x0FFFu;
    uint8_t n = opcode & 0x000Fu;
    
    switch (opcode & 0xF000u) {
        case 0x0000:
            switch (opcode & 0x000Fu) {
                case 0x0000: // 00E0
                    DEBUG_PRINT_STEP(" [00E0] CLS - Clear screen");
                    OP_00E0();
                    break;
                case 0x000E: // 00EE
                    DEBUG_PRINT_STEP(" [00EE] RET - Return from subroutine");
                    OP_00EE();
                    break;
            }
            break;
        case 0x1000: // 1nnn
            DEBUG_PRINT_STEP(" [1%03X] JP 0x%03X - Jump to address", nnn, nnn);
            OP_1nnn();
            break;
        case 0x2000: // 2nnn
            DEBUG_PRINT_STEP(" [2%03X] CALL 0x%03X - Call subroutine", nnn, nnn);
            OP_2nnn();
            break;
        case 0x3000: // 3xkk
            DEBUG_PRINT_STEP(" [3%X%02X] SE V%X, 0x%02X - Skip if V%X == 0x%02X (V%X=%02X)", x, kk, x, kk, x, kk, x, V[x]);
            OP_3xkk();
            break;
        case 0x4000: // 4xkk
            DEBUG_PRINT_STEP(" [4%X%02X] SNE V%X, 0x%02X - Skip if V%X != 0x%02X (V%X=%02X)", x, kk, x, kk, x, kk, x, V[x]);
            OP_4xkk();
            break;
        case 0x5000: // 5xy0
            DEBUG_PRINT_STEP(" [5%X%X0] SE V%X, V%X - Skip if V%X == V%X (V%X=%02X, V%X=%02X)", x, y, x, y, x, y, x, V[x], y, V[y]);
            OP_5xy0();
            break;
        case 0x6000: // 6xkk
            DEBUG_PRINT_STEP(" [6%X%02X] LD V%X, 0x%02X - Set V%X = 0x%02X", x, kk, x, kk, x, kk);
            OP_6xkk();
            break;
        case 0x7000: // 7xkk
            DEBUG_PRINT_STEP(" [7%X%02X] ADD V%X, 0x%02X - Set V%X = V%X + 0x%02X (V%X=%02X)", x, kk, x, kk, x, x, kk, x, V[x]);
            OP_7xkk();
            break;
        case 0x8000:
            switch (opcode & 0x000Fu) {
                case 0x0000: // 8xy0
                    DEBUG_PRINT_STEP(" [8%X%X0] LD V%X, V%X - Set V%X = V%X (V%X=%02X)", x, y, x, y, x, y, y, V[y]);
                    OP_8xy0();
                    break;
                case 0x0001: // 8xy1
                    DEBUG_PRINT_STEP(" [8%X%X1] OR V%X, V%X - Set V%X = V%X OR V%X", x, y, x, y, x, x, y);
                    OP_8xy1();
                    break;
                case 0x0002: // 8xy2
                    DEBUG_PRINT_STEP(" [8%X%X2] AND V%X, V%X - Set V%X = V%X AND V%X", x, y, x, y, x, x, y);
                    OP_8xy2();
                    break;
                case 0x0003: // 8xy3
                    DEBUG_PRINT_STEP(" [8%X%X3] XOR V%X, V%X - Set V%X = V%X XOR V%X", x, y, x, y, x, x, y);
                    OP_8xy3();
                    break;
                case 0x0004: // 8xy4
                    DEBUG_PRINT_STEP(" [8%X%X4] ADD V%X, V%X - Set V%X = V%X + V%X, VF = carry", x, y, x, y, x, x, y);
                    OP_8xy4();
                    break;
                case 0x0005: // 8xy5
                    DEBUG_PRINT_STEP(" [8%X%X5] SUB V%X, V%X - Set V%X = V%X - V%X, VF = NOT borrow", x, y, x, y, x, x, y);
                    OP_8xy5();
                    break;
                case 0x0006: // 8xy6
                    DEBUG_PRINT_STEP(" [8%X%X6] SHR V%X - Set V%X = V%X SHR 1", x, y, x, x, x);
                    OP_8xy6();
                    break;
                case 0x0007: // 8xy7
                    DEBUG_PRINT_STEP(" [8%X%X7] SUBN V%X, V%X - Set V%X = V%X - V%X, VF = NOT borrow", x, y, x, y, x, y, x);
                    OP_8xy7();
                    break;
                case 0x000E: // 8xyE
                    DEBUG_PRINT_STEP(" [8%X%XE] SHL V%X - Set V%X = V%X SHL 1", x, y, x, x, x);
                    OP_8xyE();
                    break;
            }
            break;
        case 0x9000: // 9xy0
            DEBUG_PRINT_STEP(" [9%X%X0] SNE V%X, V%X - Skip if V%X != V%X (V%X=%02X, V%X=%02X)", x, y, x, y, x, y, x, V[x], y, V[y]);
            OP_9xy0();
            break;
        case 0xA000: // Annn
            DEBUG_PRINT_STEP(" [A%03X] LD I, 0x%03X - Set I = 0x%03X", nnn, nnn, nnn);
            OP_Annn();
            break;
        case 0xB000: // Bnnn
            DEBUG_PRINT_STEP(" [B%03X] JP V0, 0x%03X - Jump to 0x%03X + V0 (V0=%02X)", nnn, nnn, nnn, V[0]);
            OP_Bnnn();
            break;
        case 0xC000: // Cxkk
            DEBUG_PRINT_STEP(" [C%X%02X] RND V%X, 0x%02X - Set V%X = random AND 0x%02X", x, kk, x, kk, x, kk);
            OP_Cxkk();
            break;
        case 0xD000: // Dxyn
            DEBUG_PRINT_STEP(" [D%X%X%X] DRW V%X, V%X, %d - Draw sprite at (V%X=%02X, V%X=%02X), height=%d, I=0x%03X", x, y, n, x, y, n, x, V[x], y, V[y], n, I);
            OP_Dxyn();
            break;
        case 0xE000:
            switch (opcode & 0x00FFu) {
                case 0x009E: // Ex9E
                    DEBUG_PRINT_STEP(" [E%X9E] SKP V%X - Skip if key V%X (0x%02X) is pressed", x, x, x, V[x]);
                    OP_Ex9E();
                    break;
                case 0x00A1: // ExA1
                    DEBUG_PRINT_STEP(" [E%XA1] SKNP V%X - Skip if key V%X (0x%02X) is not pressed", x, x, x, V[x]);
                    OP_ExA1();
                    break;
            }
            break;
        case 0xF000:
            switch (opcode & 0x00FFu) {
                case 0x0007: // Fx07
                    DEBUG_PRINT_STEP(" [F%X07] LD V%X, DT - Set V%X = delay_timer (%d)", x, x, x, delay_timer);
                    OP_Fx07();
                    break;
                case 0x000A: // Fx0A
                    DEBUG_PRINT_STEP(" [F%X0A] LD V%X, K - Wait for key press, store in V%X", x, x, x);
                    OP_Fx0A();
                    break;
                case 0x0015: // Fx15
                    DEBUG_PRINT_STEP(" [F%X15] LD DT, V%X - Set delay_timer = V%X (%02X)", x, x, x, V[x]);
                    OP_Fx15();
                    break;
                case 0x0018: // Fx18
                    DEBUG_PRINT_STEP(" [F%X18] LD ST, V%X - Set sound_timer = V%X (%02X)", x, x, x, V[x]);
                    OP_Fx18();
                    break;
                case 0x001E: // Fx1E
                    DEBUG_PRINT_STEP(" [F%X1E] ADD I, V%X - Set I = I + V%X (I=0x%03X, V%X=%02X)", x, x, x, I, x, V[x]);
                    OP_Fx1E();
                    break;
                case 0x0029: // Fx29
                    DEBUG_PRINT_STEP(" [F%X29] LD F, V%X - Set I = location of sprite for digit V%X (%02X)", x, x, x, V[x]);
                    OP_Fx29();
                    break;
                case 0x0033: // Fx33
                    DEBUG_PRINT_STEP(" [F%X33] LD B, V%X - Store BCD of V%X (%02X) at I (0x%03X)", x, x, x, V[x], I);
                    OP_Fx33();
                    break;
                case 0x0055: // Fx55
                    DEBUG_PRINT_STEP(" [F%X55] LD [I], V%X - Store V0-V%X at I (0x%03X)", x, x, x, I);
                    OP_Fx55();
                    break;
                case 0x0065: // Fx65
                    DEBUG_PRINT_STEP(" [F%X65] LD V%X, [I] - Read V0-V%X from I (0x%03X)", x, x, x, I);
                    OP_Fx65();
                    break;
            }
            break;
    }
}

// =============== 指令实现 ===============

/**
 * 00E0 - CLS: 清屏
 */
void Chip8::OP_00E0() {
    DEBUG_PRINT_INSTR("[INSTR] 00E0 - Clear screen\n");
    for (auto& row : display) {
        row.fill(false);
    }
    draw_flag = true;
}

/**
 * 00EE - RET: 从子程序返回
 */
void Chip8::OP_00EE() {
    --sp;
    pc = stack[sp];
}

/**
 * 1nnn - JP addr: 跳转到地址nnn
 */
void Chip8::OP_1nnn() {
    uint16_t address = opcode & 0x0FFFu;
    pc = address;
}

/**
 * 2nnn - CALL addr: 调用子程序
 */
void Chip8::OP_2nnn() {
    uint16_t address = opcode & 0x0FFFu;
    stack[sp] = pc;
    ++sp;
    pc = address;
}

/**
 * 3xkk - SE Vx, byte: 如果Vx == kk则跳过下一条指令
 */
void Chip8::OP_3xkk() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    uint8_t byte = opcode & 0x00FFu;
    
    if (V[Vx] == byte) {
        pc += 2;
    }
}

/**
 * 4xkk - SNE Vx, byte: 如果Vx != kk则跳过下一条指令
 */
void Chip8::OP_4xkk() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    uint8_t byte = opcode & 0x00FFu;
    
    if (V[Vx] != byte) {
        pc += 2;
    }
}

/**
 * 5xy0 - SE Vx, Vy: 如果Vx == Vy则跳过下一条指令
 */
void Chip8::OP_5xy0() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    uint8_t Vy = (opcode & 0x00F0u) >> 4u;
    
    if (V[Vx] == V[Vy]) {
        pc += 2;
    }
}

/**
 * 6xkk - LD Vx, byte: 设置Vx = kk
 */
void Chip8::OP_6xkk() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    uint8_t byte = opcode & 0x00FFu;
    
    V[Vx] = byte;
}

/**
 * 7xkk - ADD Vx, byte: 设置Vx = Vx + kk
 */
void Chip8::OP_7xkk() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    uint8_t byte = opcode & 0x00FFu;
    
    V[Vx] += byte;
}

/**
 * 8xy0 - LD Vx, Vy: 设置Vx = Vy
 */
void Chip8::OP_8xy0() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    uint8_t Vy = (opcode & 0x00F0u) >> 4u;
    
    V[Vx] = V[Vy];
}

/**
 * 8xy1 - OR Vx, Vy: 设置Vx = Vx OR Vy
 */
void Chip8::OP_8xy1() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    uint8_t Vy = (opcode & 0x00F0u) >> 4u;
    
    V[Vx] |= V[Vy];
}

/**
 * 8xy2 - AND Vx, Vy: 设置Vx = Vx AND Vy
 */
void Chip8::OP_8xy2() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    uint8_t Vy = (opcode & 0x00F0u) >> 4u;
    
    V[Vx] &= V[Vy];
}

/**
 * 8xy3 - XOR Vx, Vy: 设置Vx = Vx XOR Vy
 */
void Chip8::OP_8xy3() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    uint8_t Vy = (opcode & 0x00F0u) >> 4u;
    
    V[Vx] ^= V[Vy];
}

/**
 * 8xy4 - ADD Vx, Vy: 设置Vx = Vx + Vy，VF = carry
 */
void Chip8::OP_8xy4() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    uint8_t Vy = (opcode & 0x00F0u) >> 4u;
    
    uint16_t sum = V[Vx] + V[Vy];
    
    if (sum > 255u) {
        V[0xF] = 1;
    } else {
        V[0xF] = 0;
    }
    
    V[Vx] = sum & 0xFFu;
}

/**
 * 8xy5 - SUB Vx, Vy: 设置Vx = Vx - Vy，VF = NOT borrow
 */
void Chip8::OP_8xy5() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    uint8_t Vy = (opcode & 0x00F0u) >> 4u;
    
    if (V[Vx] > V[Vy]) {
        V[0xF] = 1;
    } else {
        V[0xF] = 0;
    }
    
    V[Vx] -= V[Vy];
}

/**
 * 8xy6 - SHR Vx: 设置Vx = Vx SHR 1
 */
void Chip8::OP_8xy6() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    
    // 保存最低位
    V[0xF] = (V[Vx] & 0x1u);
    
    V[Vx] >>= 1;
}

/**
 * 8xy7 - SUBN Vx, Vy: 设置Vx = Vy - Vx，VF = NOT borrow
 */
void Chip8::OP_8xy7() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    uint8_t Vy = (opcode & 0x00F0u) >> 4u;
    
    if (V[Vy] > V[Vx]) {
        V[0xF] = 1;
    } else {
        V[0xF] = 0;
    }
    
    V[Vx] = V[Vy] - V[Vx];
}

/**
 * 8xyE - SHL Vx: 设置Vx = Vx SHL 1
 */
void Chip8::OP_8xyE() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    
    // 保存最高位
    V[0xF] = (V[Vx] & 0x80u) >> 7u;
    
    V[Vx] <<= 1;
}

/**
 * 9xy0 - SNE Vx, Vy: 如果Vx != Vy则跳过下一条指令
 */
void Chip8::OP_9xy0() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    uint8_t Vy = (opcode & 0x00F0u) >> 4u;
    
    if (V[Vx] != V[Vy]) {
        pc += 2;
    }
}

/**
 * Annn - LD I, addr: 设置I = nnn
 */
void Chip8::OP_Annn() {
    uint16_t address = opcode & 0x0FFFu;
    I = address;
}

/**
 * Bnnn - JP V0, addr: 跳转到地址nnn + V0
 */
void Chip8::OP_Bnnn() {
    uint16_t address = opcode & 0x0FFFu;
    pc = V[0] + address;
}

/**
 * Cxkk - RND Vx, byte: 设置Vx = random byte AND kk
 */
void Chip8::OP_Cxkk() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    uint8_t byte = opcode & 0x00FFu;
    
    V[Vx] = GetRandomByte() & byte;
}

/**
 * Dxyn - DRW Vx, Vy, nibble: 在(Vx, Vy)处绘制n字节的精灵图
 */
void Chip8::OP_Dxyn() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    uint8_t Vy = (opcode & 0x00F0u) >> 4u;
    uint8_t height = opcode & 0x000Fu;
    
    // 环绕坐标
    uint8_t xPos = V[Vx] % DISPLAY_WIDTH;
    uint8_t yPos = V[Vy] % DISPLAY_HEIGHT;
    
    static int drawCallCount = 0;
    drawCallCount++;
    
    if (drawCallCount <= 5) {
        DEBUG_PRINT_INSTR("[INSTR] D%X%X%X - Draw sprite: pos(%d,%d), height=%d, I=0x%03X\n", 
               Vx, Vy, height, xPos, yPos, height, I);
    }
    
    V[0xF] = 0;
    
    for (unsigned int row = 0; row < height; ++row) {
        uint8_t spriteByte = memory[I + row];
        
        for (unsigned int col = 0; col < 8; ++col) {
            uint8_t spritePixel = spriteByte & (0x80u >> col);
            uint8_t screenX = (xPos + col) % DISPLAY_WIDTH;
            uint8_t screenY = (yPos + row) % DISPLAY_HEIGHT;
            
            if (spritePixel) {
                // 如果屏幕像素已经设置，则发生碰撞
                if (display[screenY][screenX]) {
                    V[0xF] = 1;
                    if (drawCallCount <= 5) {
                        DEBUG_PRINT_INSTR("[DRAW] Collision detected at pos(%d,%d)\n", screenX, screenY);
                    }
                }
                
                // XOR操作
                display[screenY][screenX] ^= true;
            }
        }
    }
    
    draw_flag = true;
}

/**
 * Ex9E - SKP Vx: 如果按下Vx键则跳过下一条指令
 */
void Chip8::OP_Ex9E() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    uint8_t key = V[Vx];
    
    if (keypad[key]) {
        pc += 2;
    }
}

/**
 * ExA1 - SKNP Vx: 如果没按下Vx键则跳过下一条指令
 */
void Chip8::OP_ExA1() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    uint8_t key = V[Vx];
    
    if (!keypad[key]) {
        pc += 2;
    }
}

/**
 * Fx07 - LD Vx, DT: 设置Vx = delay timer value
 */
void Chip8::OP_Fx07() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    V[Vx] = delay_timer;
}

/**
 * Fx0A - LD Vx, K: 等待按键，存储在Vx中
 */
void Chip8::OP_Fx0A() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    
    bool keyPressed = false;
    
    for (int i = 0; i < KEYPAD_SIZE; ++i) {
        if (keypad[i]) {
            V[Vx] = i;
            keyPressed = true;
            break;
        }
    }
    
    if (!keyPressed) {
        // 重复此指令直到按键被按下
        pc -= 2;
    }
}

/**
 * Fx15 - LD DT, Vx: 设置delay timer = Vx
 */
void Chip8::OP_Fx15() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    delay_timer = V[Vx];
}

/**
 * Fx18 - LD ST, Vx: 设置sound timer = Vx
 */
void Chip8::OP_Fx18() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    sound_timer = V[Vx];
}

/**
 * Fx1E - ADD I, Vx: 设置I = I + Vx
 */
void Chip8::OP_Fx1E() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    I += V[Vx];
}

/**
 * Fx29 - LD F, Vx: 设置I = Vx字符的字体位置
 */
void Chip8::OP_Fx29() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    uint8_t digit = V[Vx];
    
    I = FONTSET_START_ADDRESS + (5 * digit);
}

/**
 * Fx33 - LD B, Vx: 存储Vx的BCD表示
 */
void Chip8::OP_Fx33() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    uint8_t value = V[Vx];
    
    // 个位
    memory[I + 2] = value % 10;
    value /= 10;
    
    // 十位
    memory[I + 1] = value % 10;
    value /= 10;
    
    // 百位
    memory[I] = value % 10;
}

/**
 * Fx55 - LD [I], Vx: 存储寄存器V0到Vx到内存
 */
void Chip8::OP_Fx55() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    
    for (uint8_t i = 0; i <= Vx; ++i) {
        memory[I + i] = V[i];
    }
}

/**
 * Fx65 - LD Vx, [I]: 从内存读取到寄存器V0到Vx
 */
void Chip8::OP_Fx65() {
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    
    for (uint8_t i = 0; i <= Vx; ++i) {
        V[i] = memory[I + i];
    }
}

/**
 * 生成随机字节
 */
uint8_t Chip8::GetRandomByte() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 255);
    
    return dis(gen);
}

/**
 * 打印寄存器状态（调试用）
 */
void Chip8::PrintRegisters() const {
    DEBUG_PRINT_BASIC("[DEBUG] Register Status:\n");
    DEBUG_PRINT_BASIC("        PC=0x%03X, I=0x%03X, SP=%02X\n", pc, I, sp);
    DEBUG_PRINT_BASIC("        DT=%02X, ST=%02X\n", delay_timer, sound_timer);
    DEBUG_PRINT_BASIC("        V0=%02X V1=%02X V2=%02X V3=%02X V4=%02X V5=%02X V6=%02X V7=%02X\n",
                     V[0], V[1], V[2], V[3], V[4], V[5], V[6], V[7]);
    DEBUG_PRINT_BASIC("        V8=%02X V9=%02X VA=%02X VB=%02X VC=%02X VD=%02X VE=%02X VF=%02X\n",
                     V[8], V[9], V[10], V[11], V[12], V[13], V[14], V[15]);
    
    // 显示按键状态
    DEBUG_PRINT_BASIC("        Keys pressed: ");
    bool anyKeyPressed = false;
    for (int i = 0; i < KEYPAD_SIZE; ++i) {
        if (keypad[i]) {
            DEBUG_PRINT_BASIC("0x%X ", i);
            anyKeyPressed = true;
        }
    }
    if (!anyKeyPressed) {
        DEBUG_PRINT_BASIC("None");
    }
    DEBUG_PRINT_BASIC("\n");
} 