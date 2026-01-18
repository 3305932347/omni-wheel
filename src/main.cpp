#include <graphics.h>
#include <conio.h>
#include <windows.h>
#include <string>
#include <time.h>
#include <tchar.h> 
#include "omni_config.h"
#include "omni_kinematics.h"
#include "omni_vis.h"

// Global State
float g_x = 0.0f;
float g_y = 0.0f;
float g_theta = 0.0f;

float g_vx = 0.0f;
float g_vy = 0.0f;
float g_w = 0.0f;

Trajectory g_traj;
SpeedGraph g_speed_graph;

// Input State
InputField g_inputs[3] = {
    {0, 0, 100, 30, _T("0.0"), 0.0f, false, _T("Target Vx (cm/s):")},
    {0, 0, 100, 30, _T("0.0"), 0.0f, false, _T("Target Vy (cm/s):")},
    {0, 0, 100, 30, _T("0.0"), 0.0f, false, _T("Target w (rad/s):")}
};
int g_focused_input = -1;

void reset_simulation() {
    g_x = 0.0f;
    g_y = 0.0f;
    g_theta = 0.0f;
    g_vx = 0.0f;
    g_vy = 0.0f;
    g_w = 0.0f;
    g_traj.reset();
    g_speed_graph.reset();
    
    // Reset inputs
    _tcscpy_s(g_inputs[0].buffer, _T("0.0"));
    _tcscpy_s(g_inputs[1].buffer, _T("0.0"));
    _tcscpy_s(g_inputs[2].buffer, _T("0.0"));
}

int main() {
    // 1. Get Screen Resolution
    int screen_w = GetSystemMetrics(SM_CXSCREEN);
    int screen_h = GetSystemMetrics(SM_CYSCREEN);
    
    WINDOW_W = screen_w;
    WINDOW_H = screen_h;
    SPLIT_X = WINDOW_W / 4; 
    if (SPLIT_X < 300) SPLIT_X = 300; 
    
    SIM_CENTER_X = SPLIT_X + (WINDOW_W - SPLIT_X) / 2;
    SIM_CENTER_Y = WINDOW_H / 2;
    
    // Init Inputs Positions
    int input_start_y = 100;
    for (int i = 0; i < 3; ++i) {
        g_inputs[i].x = 20;
        g_inputs[i].y = input_start_y + i * 70; 
        g_inputs[i].w = 200;
        g_inputs[i].h = 30;
    }

    // Init Graphics
    initgraph(WINDOW_W, WINDOW_H);
    
    // Fullscreen borderless
    HWND hwnd = GetHWnd();
    SetWindowLong(hwnd, GWL_STYLE, GetWindowLong(hwnd, GWL_STYLE) & ~WS_CAPTION & ~WS_THICKFRAME);
    SetWindowPos(hwnd, HWND_TOP, 0, 0, WINDOW_W, WINDOW_H, SWP_SHOWWINDOW);
    
    setbkcolor(WHITE);
    cleardevice();
    
    BeginBatchDraw();
    
    const float dt = 0.016f; // 60 FPS physics step
    
    int last_mx = 0;
    int last_my = 0;
    bool is_mouse_down = false;

    while (true) {
        DWORD start_tick = GetTickCount();

        // --- SIMPLIFIED & ROBUST INPUT HANDLING (InputBox style) ---
        
        while (MouseHit()) {
            MOUSEMSG m = GetMouseMsg();
            last_mx = m.x;
            last_my = m.y;
            
            if (m.uMsg == WM_LBUTTONDOWN) is_mouse_down = true;
            if (m.uMsg == WM_LBUTTONUP) is_mouse_down = false;

            if (m.uMsg == WM_LBUTTONDOWN) {
                // 1. Check Input Fields
                bool clicked_input = false;
                for (int i = 0; i < 3; ++i) {
                    if (m.x >= g_inputs[i].x && m.x <= g_inputs[i].x + g_inputs[i].w &&
                        m.y >= g_inputs[i].y && m.y <= g_inputs[i].y + g_inputs[i].h) {
                        
                        // Set Focus Visual
                        g_focused_input = i;
                        for(int k=0; k<3; ++k) g_inputs[k].is_focused = (k == i);
                        
                        // Draw immediately to show focus
                        cleardevice();
                        float n1, n2, n3, n4;
                        calc_wheel_speed(g_vx, g_vy, g_w, &n1, &n2, &n3, &n4);
                        draw_ui(g_x, g_y, g_vx, g_vy, g_w, n1, n2, n3, n4, g_inputs, false, &g_speed_graph);
                        setfillcolor(WHITE);
                        solidrectangle(SPLIT_X, 0, WINDOW_W, WINDOW_H);
                        g_traj.draw(SIM_CENTER_X, SIM_CENTER_Y, SCALE);
                        draw_robot(g_x, g_y, g_theta, n1, n2, n3, n4, g_vx, g_vy, g_w);
                        FlushBatchDraw();

                        // --- USE NATIVE INPUT BOX ---
                        // This pauses the loop, gets input, then resumes. Reliable.
                        TCHAR temp_buf[32];
                        InputBox(temp_buf, 32, _T("Enter Value:"), _T("Set Speed"), g_inputs[i].buffer);
                        
                        // Update Buffer
                        if (_tcslen(temp_buf) > 0) {
                            _tcscpy_s(g_inputs[i].buffer, temp_buf);
                            
                            // Apply Immediately
                            try {
                                g_vx = (float)_ttof(g_inputs[0].buffer);
                                g_vy = (float)_ttof(g_inputs[1].buffer);
                                g_w = (float)_ttof(g_inputs[2].buffer);
                            } catch(...) {}
                        }
                        
                        // Unfocus
                        g_focused_input = -1;
                        for(int k=0; k<3; ++k) g_inputs[k].is_focused = false;
                        
                        clicked_input = true;
                        // Reset mouse down state as interaction is done
                        is_mouse_down = false; 
                    }
                }
                
                if (!clicked_input) {
                    // Check Reset Button
                    int btn_y = WINDOW_H - 100;
                    if (m.x >= 20 && m.x <= 170 && m.y >= btn_y && m.y <= btn_y + 40) {
                        reset_simulation();
                    }
                }
            }
        }

        // --- Keyboard Control (WASD) ---
        // Always active if we are not in the modal input box (which blocks execution anyway)
        if (GetAsyncKeyState('W') & 0x8000) g_vx += 0.5f; 
        if (GetAsyncKeyState('S') & 0x8000) g_vx -= 0.5f;
        if (GetAsyncKeyState('A') & 0x8000) g_vy += 0.5f; 
        if (GetAsyncKeyState('D') & 0x8000) g_vy -= 0.5f;
        
        if (GetAsyncKeyState('Q') & 0x8000) g_w += 0.05f; 
        if (GetAsyncKeyState('E') & 0x8000) g_w -= 0.05f;
        
        if (GetAsyncKeyState(VK_SPACE) & 0x8000) {
            g_vx = 0; g_vy = 0; g_w = 0;
        }
        
        bool r_key = (GetAsyncKeyState('R') & 0x8000) != 0;
        if (r_key) reset_simulation();
        
        // Calculate Reset Highlight State
        int btn_y = WINDOW_H - 100;
        bool mouse_on_btn = (last_mx >= 20 && last_mx <= 170 && last_my >= btn_y && last_my <= btn_y + 40);
        bool reset_highlight = r_key || (is_mouse_down && mouse_on_btn);
        
        // Limits
        if (g_vx > MAX_V) g_vx = MAX_V;
        if (g_vx < -MAX_V) g_vx = -MAX_V;
        if (g_vy > MAX_V) g_vy = MAX_V;
        if (g_vy < -MAX_V) g_vy = -MAX_V;
        if (g_w > MAX_W) g_w = MAX_W;
        if (g_w < -MAX_W) g_w = -MAX_W;
        
        // --- Physics ---
        float world_vx = g_vx * cos(g_theta) - g_vy * sin(g_theta);
        float world_vy = g_vx * sin(g_theta) + g_vy * cos(g_theta);
        
        g_x += world_vx * dt;
        g_y += world_vy * dt;
        g_theta += g_w * dt;
        
        g_traj.add_point(g_x, g_y);
        
        float n1, n2, n3, n4;
        calc_wheel_speed(g_vx, g_vy, g_w, &n1, &n2, &n3, &n4);
        
        g_speed_graph.update(n1, n2, n3, n4);
        
        // --- Draw ---
        cleardevice();
        
        draw_ui(g_x, g_y, g_vx, g_vy, g_w, n1, n2, n3, n4, g_inputs, reset_highlight, &g_speed_graph);
        
        setfillcolor(WHITE);
        solidrectangle(SPLIT_X, 0, WINDOW_W, WINDOW_H);
        
        g_traj.draw(SIM_CENTER_X, SIM_CENTER_Y, SCALE);
        draw_robot(g_x, g_y, g_theta, n1, n2, n3, n4, g_vx, g_vy, g_w);
        
        FlushBatchDraw();
        
        // Frame Pacing
        DWORD end_tick = GetTickCount();
        DWORD frame_time = end_tick - start_tick;
        if (frame_time < 16) {
            Sleep(16 - frame_time);
        }
        
        if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) break;
    }
    
    EndBatchDraw();
    closegraph();
    return 0;
}
