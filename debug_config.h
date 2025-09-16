#pragma once

/**
 * CHIP-8 Emulator Debug Configuration
 * Modify these constants to control debug output verbosity
 */

// Basic debug mode - show startup, shutdown, errors and important info
constexpr bool DEBUG_MODE = true;

// Verbose mode - show CPU instruction execution details (generates lots of output)
constexpr bool VERBOSE_MODE = false;

// Input debug - show keyboard input information
constexpr bool DEBUG_INPUT = true;

// Display debug - show screen update information
constexpr bool DEBUG_DISPLAY = true;

// Sound debug - show sound playback information
constexpr bool DEBUG_SOUND = true;

// CPU debug - show CPU cycle statistics
constexpr bool DEBUG_CPU = true;

// ROM debug - show ROM loading details
constexpr bool DEBUG_ROM = true;

// Instruction debug - show specific instruction execution (like draw instructions)
constexpr bool DEBUG_INSTRUCTIONS = true;

// Step-by-step instruction debug - show every single instruction (WARNING: generates massive output!)
constexpr bool DEBUG_STEP_BY_STEP = false;

// Register debug - show register status periodically
constexpr bool DEBUG_REGISTERS = false;

/**
 * Debug output macro definitions
 * These macros allow complete removal of debug code at compile time
 */
#define DEBUG_PRINT(condition, ...) do { if (condition) printf(__VA_ARGS__); } while(0)
#define DEBUG_PRINT_BASIC(...) DEBUG_PRINT(DEBUG_MODE, __VA_ARGS__)
#define DEBUG_PRINT_VERBOSE(...) DEBUG_PRINT(VERBOSE_MODE, __VA_ARGS__)
#define DEBUG_PRINT_INPUT(...) DEBUG_PRINT(DEBUG_INPUT, __VA_ARGS__)
#define DEBUG_PRINT_DISPLAY(...) DEBUG_PRINT(DEBUG_DISPLAY, __VA_ARGS__)
#define DEBUG_PRINT_SOUND(...) DEBUG_PRINT(DEBUG_SOUND, __VA_ARGS__)
#define DEBUG_PRINT_CPU(...) DEBUG_PRINT(DEBUG_CPU, __VA_ARGS__)
#define DEBUG_PRINT_ROM(...) DEBUG_PRINT(DEBUG_ROM, __VA_ARGS__)
#define DEBUG_PRINT_INSTR(...) DEBUG_PRINT(DEBUG_INSTRUCTIONS, __VA_ARGS__)
#define DEBUG_PRINT_STEP(...) DEBUG_PRINT(DEBUG_STEP_BY_STEP, __VA_ARGS__)
#define DEBUG_PRINT_REG(...) DEBUG_PRINT(DEBUG_REGISTERS, __VA_ARGS__) 