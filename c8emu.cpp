// c8emu.cpp : CHIP-8模拟器 - 定义应用程序的入口点
//

#include "framework.h"
#include "c8emu.h"
#include "chip8.h"
#include "debug_config.h"
#include <memory>
#include <chrono>

#define MAX_LOADSTRING 100

// 全局变量:
HINSTANCE hInst;                                // 当前实例
WCHAR szTitle[MAX_LOADSTRING];                  // 标题栏文本
WCHAR szWindowClass[MAX_LOADSTRING];            // 主窗口类名

// CHIP-8模拟器相关变量
std::unique_ptr<Chip8> chip8;                   // CHIP-8模拟器实例
HDC hBackBufferDC;                              // 后台缓冲区设备上下文
HBITMAP hBackBufferBitmap;                      // 后台缓冲区位图
HBRUSH hWhiteBrush, hBlackBrush;                // 画刷
constexpr int PIXEL_SIZE = 10;                  // 每个CHIP-8像素的实际像素大小
constexpr int WINDOW_WIDTH = DISPLAY_WIDTH * PIXEL_SIZE;   // 窗口宽度
constexpr int WINDOW_HEIGHT = DISPLAY_HEIGHT * PIXEL_SIZE; // 窗口高度

// 计时器相关
std::chrono::steady_clock::time_point lastCycleTime;
std::chrono::steady_clock::time_point lastTimerUpdate;
constexpr int CPU_FREQUENCY = 600;             // CPU频率 (Hz)
constexpr int TIMER_FREQUENCY = 60;            // 计时器频率 (Hz)

// 调试模式设置已移至debug_config.h

// 按键映射已移至GetChip8Key函数中实现

// 此代码模块中包含的函数的前向声明:
ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);
void                InitializeGraphics(HWND hWnd);
void                CleanupGraphics();
void                RenderDisplay(HWND hWnd);
void                HandleKeyDown(WPARAM wParam);
void                HandleKeyUp(WPARAM wParam);
int                 GetChip8Key(WPARAM virtualKey);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    // 分配控制台窗口用于调试输出
    AllocConsole();
    FILE* pCout;
    freopen_s(&pCout, "CONOUT$", "w", stdout);
    
    DEBUG_PRINT_BASIC("=== CHIP-8 Emulator Starting ===\n");
    DEBUG_PRINT_BASIC("Version: 1.0\n");
    DEBUG_PRINT_BASIC("Build: Release\n\n");
    
    // 初始化CHIP-8模拟器
    DEBUG_PRINT_BASIC("[SYSTEM] Initializing CHIP-8 emulator...\n");
    chip8 = std::make_unique<Chip8>();
    DEBUG_PRINT_BASIC("[SYSTEM] CHIP-8 emulator initialized successfully\n");
    
    // 加载默认ROM (PONG游戏)
    DEBUG_PRINT_ROM("[ROM] Loading ROM file: D:\\projects\\vstudio\\C8EMU\\rom\\PONG\n");
    if (!chip8->LoadROM("D:\\projects\\vstudio\\C8EMU\\rom\\PONG")) {
        DEBUG_PRINT_BASIC("[ERROR] Failed to load ROM file!\n");
        MessageBoxA(nullptr, "Failed to load ROM file: rom/PONG\nPlease ensure the ROM file exists!", "Error", MB_OK | MB_ICONERROR);
        return FALSE;
    }
    DEBUG_PRINT_ROM("[ROM] ROM file loaded successfully\n");

    // 初始化全局字符串
    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_C8EMU, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    // 执行应用程序初始化:
    DEBUG_PRINT_BASIC("[WINDOW] Creating main window...\n");
    if (!InitInstance (hInstance, nCmdShow))
    {
        DEBUG_PRINT_BASIC("[ERROR] Window creation failed!\n");
        return FALSE;
    }
    DEBUG_PRINT_BASIC("[WINDOW] Main window created successfully (640x320)\n");

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_C8EMU));

    MSG msg;
    
    // 初始化计时器
    DEBUG_PRINT_BASIC("[SYSTEM] Initializing timer system...\n");
    lastCycleTime = std::chrono::steady_clock::now();
    lastTimerUpdate = std::chrono::steady_clock::now();
    DEBUG_PRINT_BASIC("[SYSTEM] CPU frequency: %dHz, Timer frequency: %dHz\n", CPU_FREQUENCY, TIMER_FREQUENCY);

    // 主消息循环:
    DEBUG_PRINT_BASIC("[SYSTEM] Entering main loop, starting emulation...\n");
    DEBUG_PRINT_BASIC("[INFO] Keyboard mapping:\n");
    DEBUG_PRINT_BASIC("       PC Keys -> CHIP-8 Keys\n");
    DEBUG_PRINT_BASIC("       1 2 3 4 -> 1 2 3 C\n");
    DEBUG_PRINT_BASIC("       Q W E R -> 4 5 6 D\n");
    DEBUG_PRINT_BASIC("       A S D F -> 7 8 9 E\n");
    DEBUG_PRINT_BASIC("       Z X C V -> A 0 B F\n");
    DEBUG_PRINT_BASIC("[INFO] For PONG: Try 1/Q (left paddle) and 4/R (right paddle)\n\n");
    
    int cycleCount = 0;
    int timerCount = 0;
    bool firstRun = true;
    
    while (true)
    {
        // 处理Windows消息
        if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT) {
                DEBUG_PRINT_BASIC("\n[SYSTEM] Received quit message, shutting down...\n");
                break;
            }
                
            if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
            {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
        }
        
        // CHIP-8模拟循环
        auto currentTime = std::chrono::steady_clock::now();
        
        // CPU周期执行 (600Hz)
        auto cycleDelta = std::chrono::duration_cast<std::chrono::microseconds>(currentTime - lastCycleTime);
        if (cycleDelta.count() >= 1000000 / CPU_FREQUENCY) {
            chip8->EmulateCycle();
            lastCycleTime = currentTime;
            cycleCount++;
            
            // 每1000个周期输出一次统计
            if (cycleCount % 1000 == 0) {
                DEBUG_PRINT_CPU("[CPU] Executed %d CPU cycles\n", cycleCount);
                
                // 打印寄存器状态（如果启用）
                if (DEBUG_REGISTERS && cycleCount % 5000 == 0) {
                    chip8->PrintRegisters();
                }
            }
        }
        
        // 计时器更新 (60Hz)
        auto timerDelta = std::chrono::duration_cast<std::chrono::microseconds>(currentTime - lastTimerUpdate);
        if (timerDelta.count() >= 1000000 / TIMER_FREQUENCY) {
            chip8->UpdateTimers();
            lastTimerUpdate = currentTime;
            timerCount++;
            
            if (firstRun) {
                DEBUG_PRINT_BASIC("[TIMER] Timer system started\n");
                firstRun = false;
            }
        }
        
        // 如果需要重绘，更新显示
        if (chip8->NeedRedraw()) {
            HWND hWnd = GetActiveWindow();
            if (hWnd) {
                InvalidateRect(hWnd, nullptr, FALSE);
                chip8->ResetDrawFlag();
                
                // 输出显示更新信息（但不要太频繁）
                static int drawCount = 0;
                drawCount++;
                if (drawCount % 60 == 0) {  // 每秒输出一次
                    DEBUG_PRINT_DISPLAY("[DISPLAY] Screen updated %d times\n", drawCount);
                }
            }
        }
        
        // 播放声音提示
        if (chip8->NeedSound()) {
            static bool soundPlaying = false;
            if (!soundPlaying) {
                DEBUG_PRINT_SOUND("[SOUND] Playing beep\n");
                soundPlaying = true;
            }
            Beep(800, 50);  // 简单的蜂鸣声
        } else {
            static bool soundPlaying = false;
            if (soundPlaying) {
                soundPlaying = false;
            }
        }
        
        // 避免CPU占用过高
        Sleep(1);
    }
    
    // 清理资源
    DEBUG_PRINT_BASIC("[SYSTEM] Cleaning up resources...\n");
    CleanupGraphics();
    
    DEBUG_PRINT_BASIC("[SYSTEM] Total CPU cycles executed: %d\n", cycleCount);
    DEBUG_PRINT_BASIC("[SYSTEM] Total timer updates: %d\n", timerCount);
    DEBUG_PRINT_BASIC("[SYSTEM] CHIP-8 emulator closed\n");
    DEBUG_PRINT_BASIC("=== Thank you for using ===\n");
    
    // 保持控制台窗口打开一段时间
    if (DEBUG_MODE) {
        printf("\nPress any key to exit...\n");
        system("pause");
    }
    FreeConsole();

    return (int) msg.wParam;
}



//
//  函数: MyRegisterClass()
//
//  目标: 注册窗口类。
//
ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style          = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc    = WndProc;
    wcex.cbClsExtra     = 0;
    wcex.cbWndExtra     = 0;
    wcex.hInstance      = hInstance;
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_C8EMU));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = (HBRUSH)(COLOR_WINDOW+1);
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_C8EMU);
    wcex.lpszClassName  = szWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

//
//   函数: InitInstance(HINSTANCE, int)
//
//   目标: 保存实例句柄并创建主窗口
//
//   注释:
//
//        在此函数中，我们在全局变量中保存实例句柄并
//        创建和显示主程序窗口。
//
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   hInst = hInstance; // 将实例句柄存储在全局变量中

   // 创建固定大小的窗口，适合CHIP-8显示
   HWND hWnd = CreateWindowW(szWindowClass, szTitle, 
      WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
      CW_USEDEFAULT, 0, WINDOW_WIDTH + 16, WINDOW_HEIGHT + 59, // 考虑边框和标题栏
      nullptr, nullptr, hInstance, nullptr);

   if (!hWnd)
   {
      return FALSE;
   }
   
   // 初始化图形资源
   InitializeGraphics(hWnd);

   ShowWindow(hWnd, nCmdShow);
   UpdateWindow(hWnd);

   return TRUE;
}

//
//  函数: WndProc(HWND, UINT, WPARAM, LPARAM)
//
//  目标: 处理主窗口的消息。
//
//  WM_COMMAND  - 处理应用程序菜单
//  WM_PAINT    - 绘制主窗口
//  WM_DESTROY  - 发送退出消息并返回
//
//
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            // 分析菜单选择:
            switch (wmId)
            {
            case IDM_ABOUT:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
                break;
            case IDM_EXIT:
                DestroyWindow(hWnd);
                break;
            default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;
    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            
            // 渲染CHIP-8显示
            RenderDisplay(hWnd);
            
            EndPaint(hWnd, &ps);
        }
        break;
    case WM_KEYDOWN:
        HandleKeyDown(wParam);
        break;
    case WM_KEYUP:
        HandleKeyUp(wParam);
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

// “关于”框的消息处理程序。
INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}

/**
 * 初始化图形资源
 */
void InitializeGraphics(HWND hWnd)
{
    HDC hdc = GetDC(hWnd);
    
    // 创建后台缓冲区
    hBackBufferDC = CreateCompatibleDC(hdc);
    hBackBufferBitmap = CreateCompatibleBitmap(hdc, WINDOW_WIDTH, WINDOW_HEIGHT);
    SelectObject(hBackBufferDC, hBackBufferBitmap);
    
    // 创建画刷
    hWhiteBrush = CreateSolidBrush(RGB(255, 255, 255));  // 白色（像素开启）
    hBlackBrush = CreateSolidBrush(RGB(0, 0, 0));        // 黑色（像素关闭）
    
    ReleaseDC(hWnd, hdc);
}

/**
 * 清理图形资源
 */
void CleanupGraphics()
{
    if (hBackBufferDC) DeleteDC(hBackBufferDC);
    if (hBackBufferBitmap) DeleteObject(hBackBufferBitmap);
    if (hWhiteBrush) DeleteObject(hWhiteBrush);
    if (hBlackBrush) DeleteObject(hBlackBrush);
}

/**
 * 渲染CHIP-8显示到窗口
 */
void RenderDisplay(HWND hWnd)
{
    if (!chip8 || !hBackBufferDC) return;
    
    HDC hdc = GetDC(hWnd);
    
    // 获取显示缓冲区
    const auto& display = chip8->GetDisplay();
    
    // 绘制到后台缓冲区
    for (int y = 0; y < DISPLAY_HEIGHT; ++y) {
        for (int x = 0; x < DISPLAY_WIDTH; ++x) {
            HBRUSH brush = display[y][x] ? hWhiteBrush : hBlackBrush;
            RECT rect = {
                x * PIXEL_SIZE,
                y * PIXEL_SIZE,
                (x + 1) * PIXEL_SIZE,
                (y + 1) * PIXEL_SIZE
            };
            FillRect(hBackBufferDC, &rect, brush);
        }
    }
    
    // 将后台缓冲区复制到前台
    BitBlt(hdc, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, hBackBufferDC, 0, 0, SRCCOPY);
    
    ReleaseDC(hWnd, hdc);
}

/**
 * 处理按键按下事件
 */
void HandleKeyDown(WPARAM wParam)
{
    if (!chip8) return;
    
    int chip8Key = GetChip8Key(wParam);
    if (chip8Key != -1) {
        DEBUG_PRINT_INPUT("[INPUT] Key pressed: PC key=%c -> CHIP-8 key=0x%X\n", (char)wParam, chip8Key);
        chip8->SetKey(chip8Key, true);
    }
}

/**
 * 处理按键释放事件
 */
void HandleKeyUp(WPARAM wParam)
{
    if (!chip8) return;
    
    int chip8Key = GetChip8Key(wParam);
    if (chip8Key != -1) {
        DEBUG_PRINT_INPUT("[INPUT] Key released: PC key=%c -> CHIP-8 key=0x%X\n", (char)wParam, chip8Key);
        chip8->SetKey(chip8Key, false);
    }
}

/**
 * 将Windows虚拟键码转换为CHIP-8键码
 * CHIP-8键盘布局:
 * 1 2 3 C
 * 4 5 6 D
 * 7 8 9 E
 * A 0 B F
 * 
 * 映射到PC键盘:
 * 1 2 3 4
 * Q W E R
 * A S D F
 * Z X C V
 */
int GetChip8Key(WPARAM virtualKey)
{
    switch (virtualKey) {
        case '1': return 0x1;
        case '2': return 0x2;
        case '3': return 0x3;
        case '4': return 0xC;
        case 'Q': return 0x4;
        case 'W': return 0x5;
        case 'E': return 0x6;
        case 'R': return 0xD;
        case 'A': return 0x7;
        case 'S': return 0x8;
        case 'D': return 0x9;
        case 'F': return 0xE;
        case 'Z': return 0xA;
        case 'X': return 0x0;
        case 'C': return 0xB;
        case 'V': return 0xF;
        default: return -1;
    }
}
