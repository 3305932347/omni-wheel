#include "omni_vis.h"
#include <cmath>
#include <cstdio>
#include <tchar.h>

// Define Globals
int WINDOW_W = 1000;
int WINDOW_H = 600;
int SPLIT_X = 250;
int SIM_CENTER_X = 625;
int SIM_CENTER_Y = 300;
float SCALE = 3.0f;

void Trajectory::add_point(float x, float y) {
    if (points.empty()) {
        points.push_back({x, y});
        return;
    }
    float last_x = points.back().x;
    float last_y = points.back().y;
    float dist = sqrt(pow(x - last_x, 2) + pow(y - last_y, 2));
    if (dist > 0.5f) { 
        points.push_back({x, y});
        if (points.size() > MAX_POINTS) {
            points.erase(points.begin());
        }
    }
}

void Trajectory::draw(int origin_x, int origin_y, float scale) {
    setlinecolor(RGB(100, 149, 237)); 
    setlinestyle(PS_SOLID, 2);
    
    if (points.size() < 2) return;
    
    POINT* pts = new POINT[points.size()];
    for (size_t i = 0; i < points.size(); ++i) {
        pts[i].x = origin_x + (int)(points[i].x * scale);
        pts[i].y = origin_y - (int)(points[i].y * scale);
    }
    polyline(pts, (int)points.size());
    delete[] pts;
}

void Trajectory::reset() {
    points.clear();
}

// SpeedGraph Implementation
void SpeedGraph::update(float n1, float n2, float n3, float n4) {
    float vals[4] = {n1, n2, n3, n4};
    
    // Dynamic scaling check
    for(int i=0; i<4; ++i) {
        if(fabs(vals[i]) > max_val) max_val = fabs(vals[i]) * 1.2f;
    }
    if (max_val < 10.0f) max_val = 10.0f; // Minimum scale
    
    for (int i = 0; i < 4; ++i) {
        history[i].push_back(vals[i]);
        if (history[i].size() > MAX_HISTORY) {
            history[i].erase(history[i].begin());
        }
    }
}

void SpeedGraph::reset() {
    for (int i = 0; i < 4; ++i) history[i].clear();
    max_val = 20.0f;
}

void SpeedGraph::draw(int x, int y, int w, int h) {
    // Draw Background
    setfillcolor(RGB(30, 30, 30));
    fillrectangle(x, y, x + w, y + h);
    setlinecolor(RGB(100, 100, 100));
    rectangle(x, y, x + w, y + h);
    
    // Draw Grid (Horizontal lines)
    setlinestyle(PS_DOT, 1);
    setlinecolor(RGB(60, 60, 60));
    int cy = y + h / 2;
    line(x, cy - h/4, x + w, cy - h/4);
    line(x, cy + h/4, x + w, cy + h/4);
    
    // Draw Center Line (0 axis)
    setlinestyle(PS_DASH, 1);
    setlinecolor(RGB(150, 150, 150));
    line(x, cy, x + w, cy);
    setlinestyle(PS_SOLID, 1);
    
    // Draw Scale Labels
    settextstyle(12, 0, _T("Arial"));
    settextcolor(RGB(150, 150, 150));
    TCHAR scale_buf[16];
    _stprintf_s(scale_buf, _T("%.1f"), max_val);
    outtextxy(x + 2, y + 2, scale_buf); // Top Max
    outtextxy(x + 2, cy + 2, _T("0"));  // Center
    _stprintf_s(scale_buf, _T("-%.1f"), max_val);
    outtextxy(x + 2, y + h - 14, scale_buf); // Bottom Min

    // Draw Legend
    COLORREF colors[4] = {RGB(255, 100, 100), RGB(100, 255, 100), RGB(100, 100, 255), RGB(255, 255, 100)};
    const TCHAR* labels[4] = {_T("1"), _T("2"), _T("3"), _T("4")};
    
    int legend_x = x + w - 80;
    for(int i=0; i<4; ++i) {
        settextcolor(colors[i]);
        outtextxy(legend_x + i*20, y + 5, labels[i]);
    }
    
    // Draw Lines
    if (history[0].empty()) return;
    
    float x_step = (float)w / (MAX_HISTORY - 1);
    
    for (int i = 0; i < 4; ++i) {
        if (history[i].size() < 2) continue;
        
        setlinecolor(colors[i]);
        setlinestyle(PS_SOLID, 2); // Thicker lines for visibility
        
        for (size_t k = 1; k < history[i].size(); ++k) {
            int x1 = x + (int)((k-1) * x_step);
            int x2 = x + (int)(k * x_step);
            
            int y1 = cy - (int)((history[i][k-1] / max_val) * (h / 2 - 10));
            int y2 = cy - (int)((history[i][k] / max_val) * (h / 2 - 10));
            
            // Clamp
            if (y1 < y) y1 = y; if (y1 > y + h) y1 = y + h;
            if (y2 < y) y2 = y; if (y2 > y + h) y2 = y + h;
            
            line(x1, y1, x2, y2);
        }
    }
    setlinestyle(PS_SOLID, 1); // Reset style
}

void draw_arrow(int cx, int cy, float angle, float length, COLORREF color, float value, bool show_val, float start_offset) {
    if (fabs(value) < 0.05f && show_val) return;
    
    float rad = angle;
    float cos_a = cos(rad);
    float sin_a = sin(rad);

    int sx = cx + (int)(cos_a * start_offset);
    int sy = cy - (int)(sin_a * start_offset);

    float draw_len = length;
    if (draw_len < 20.0f) draw_len = 20.0f; 
    if (draw_len > 150.0f) draw_len = 150.0f;

    int ex = sx + (int)(cos_a * draw_len);
    int ey = sy - (int)(sin_a * draw_len); 
    
    setlinecolor(color);
    setfillcolor(color);
    setlinestyle(PS_SOLID, 2);
    line(sx, sy, ex, ey);
    
    float arrow_len = 12.0f;
    float arrow_angle = 0.5f; 
    
    int p1x = ex - (int)(cos(rad - arrow_angle) * arrow_len);
    int p1y = ey + (int)(sin(rad - arrow_angle) * arrow_len);
    int p2x = ex - (int)(cos(rad + arrow_angle) * arrow_len);
    int p2y = ey + (int)(sin(rad + arrow_angle) * arrow_len);
    
    int pts[] = {ex, ey, p1x, p1y, p2x, p2y};
    fillpoly(3, pts);

    if (show_val) {
        TCHAR buf[32];
        _stprintf_s(buf, _T("%.1f"), fabs(value));
        settextcolor(color);
        settextstyle(16, 0, _T("Arial"));
        outtextxy(ex + 10, ey, buf);
    }
}

void draw_grid() {
    setlinecolor(RGB(230, 230, 230)); 
    setlinestyle(PS_SOLID, 1);
    
    int grid_step = (int)(50 * SCALE);
    
    for (int x = SIM_CENTER_X; x < WINDOW_W; x += grid_step) line(x, 0, x, WINDOW_H);
    for (int x = SIM_CENTER_X; x > SPLIT_X; x -= grid_step) line(x, 0, x, WINDOW_H);
    
    for (int y = SIM_CENTER_Y; y < WINDOW_H; y += grid_step) line(SPLIT_X, y, WINDOW_W, y);
    for (int y = SIM_CENTER_Y; y > 0; y -= grid_step) line(SPLIT_X, y, WINDOW_W, y);

    setlinecolor(RGB(50, 50, 50));
    setlinestyle(PS_SOLID, 2);
    line(SPLIT_X, SIM_CENTER_Y, WINDOW_W, SIM_CENTER_Y); 
    line(SIM_CENTER_X, 0, SIM_CENTER_X, WINDOW_H);

    settextcolor(RGB(50, 50, 50));
    setbkmode(TRANSPARENT);
    settextstyle(16, 0, _T("Arial"));
    outtextxy(WINDOW_W - 20, SIM_CENTER_Y + 5, _T("X"));
    outtextxy(SIM_CENTER_X + 5, 5, _T("Y"));
}

void draw_ui(float x, float y, float vx, float vy, float w, float n1, float n2, float n3, float n4, InputField* inputs, bool reset_highlight, SpeedGraph* graph) {
    setfillcolor(RGB(245, 245, 250)); 
    solidrectangle(0, 0, SPLIT_X, WINDOW_H);
    setlinecolor(RGB(200, 200, 200));
    line(SPLIT_X, 0, SPLIT_X, WINDOW_H);
    
    settextcolor(RGB(30, 30, 30));
    setbkmode(TRANSPARENT);
    
    int px = 20;
    int py = 20;
    
    settextstyle(24, 0, _T("Microsoft YaHei UI"));
    outtextxy(px, py, _T("Omni Robot")); py += 40;
    
    settextstyle(18, 0, _T("Microsoft YaHei UI"));
    outtextxy(px, py, _T("Target Speeds:")); py += 30;
    
    settextstyle(16, 0, _T("Consolas"));
    for (int i = 0; i < 3; ++i) {
        settextcolor(RGB(30, 30, 30));
        outtextxy(px, inputs[i].y - 20, inputs[i].label);
        
        if (inputs[i].is_focused) {
            setlinecolor(RGB(0, 120, 215)); 
            setfillcolor(WHITE);
        } else {
            setlinecolor(RGB(150, 150, 150));
            setfillcolor(RGB(255, 255, 255));
        }
        fillrectangle(inputs[i].x, inputs[i].y, inputs[i].x + inputs[i].w, inputs[i].y + inputs[i].h);
        rectangle(inputs[i].x, inputs[i].y, inputs[i].x + inputs[i].w, inputs[i].y + inputs[i].h);
        
        settextcolor(BLACK);
        outtextxy(inputs[i].x + 5, inputs[i].y + 5, inputs[i].buffer);
    }
    py = inputs[2].y + 40;
    
    settextcolor(RGB(100, 100, 100));
    settextstyle(14, 0, _T("Arial"));
    outtextxy(px, py, _T("* Click box to edit, Enter to apply")); py += 30;

    settextcolor(RGB(30, 30, 30));
    settextstyle(18, 0, _T("Microsoft YaHei UI"));
    outtextxy(px, py, _T("Real-time Data:")); py += 25;
    
    settextstyle(16, 0, _T("Consolas"));
    TCHAR buf[64];
    _stprintf_s(buf, _T("Pos X: %6.2f cm"), x); outtextxy(px+10, py, buf); py += 20;
    _stprintf_s(buf, _T("Pos Y: %6.2f cm"), y); outtextxy(px+10, py, buf); py += 30;
    
    _stprintf_s(buf, _T("Vel X: %6.2f cm/s"), vx); outtextxy(px+10, py, buf); py += 20;
    _stprintf_s(buf, _T("Vel Y: %6.2f cm/s"), vy); outtextxy(px+10, py, buf); py += 20;
    _stprintf_s(buf, _T("Omega: %6.2f rad/s"), w); outtextxy(px+10, py, buf); py += 30;
    
    outtextxy(px, py, _T("Wheel Speeds (rad/s):")); py += 20;
    _stprintf_s(buf, _T("1(LF): %6.2f"), n1); outtextxy(px+10, py, buf); py += 20;
    _stprintf_s(buf, _T("2(RF): %6.2f"), n2); outtextxy(px+10, py, buf); py += 20;
    _stprintf_s(buf, _T("3(RR): %6.2f"), n3); outtextxy(px+10, py, buf); py += 20;
    _stprintf_s(buf, _T("4(LR): %6.2f"), n4); outtextxy(px+10, py, buf); py += 30;
    
    // Draw Speed Graph if provided
    if (graph) {
        int graph_h = 100;
        int graph_w = SPLIT_X - 40;
        int graph_y = py + 10;
        
        // Ensure it doesn't overlap with reset button
        int btn_y = WINDOW_H - 100;
        if (graph_y + graph_h > btn_y - 30) { // More padding
            graph_h = btn_y - graph_y - 30;
        }
        
        if (graph_h > 30) {
            graph->draw(px, graph_y, graph_w, graph_h);
        }
        
        // Controls Help
        int help_y = btn_y - 20;
        settextcolor(RGB(80, 80, 80));
        settextstyle(12, 0, _T("Arial"));
        outtextxy(px, help_y, _T("Controls: WASD=Move QE=Turn Space=Stop"));
    }
    
    int btn_y = WINDOW_H - 100;
    
    if (reset_highlight) {
        setfillcolor(RGB(180, 200, 255)); // Highlight color
        setlinecolor(RGB(50, 100, 200));
    } else {
        setfillcolor(RGB(220, 220, 220)); // Normal color
        setlinecolor(RGB(100, 100, 100));
    }
    
    fillrectangle(px, btn_y, px + 150, btn_y + 40);
    rectangle(px, btn_y, px + 150, btn_y + 40); // Draw border
    
    settextcolor(BLACK);
    settextstyle(18, 0, _T("Microsoft YaHei UI"));
    outtextxy(px + 35, btn_y + 10, _T("RESET (R)"));
}

void draw_robot(float x, float y, float theta, float n1, float n2, float n3, float n4, float vx, float vy, float w) {
    draw_grid();

    int scx = SIM_CENTER_X + (int)(x * SCALE);
    int scy = SIM_CENTER_Y - (int)(y * SCALE); 
    
    float cos_t = cos(theta);
    float sin_t = sin(theta);
    
    // Transform Local Velocity (vx, vy) to Global Velocity (gvx, gvy)
    float gvx = vx * cos_t - vy * sin_t;
    float gvy = vx * sin_t + vy * cos_t;
    
    int center_r = (int)(WHEEL_D/2 * SCALE);
    setlinecolor(RGB(200, 50, 50));
    setfillcolor(RGB(255, 100, 100));
    fillcircle(scx, scy, center_r);
    
    // Draw Center Velocity Arrow (using Global Velocity)
    float speed = sqrt(gvx*gvx + gvy*gvy);
    if (speed > 0.1f) {
        float angle = atan2(gvy, gvx); 
        draw_arrow(scx, scy, angle, speed * 8.0f, RGB(200, 0, 0), speed, true, (float)center_r);
    }

    // Draw Angular Velocity Text
    TCHAR w_buf[32];
    _stprintf_s(w_buf, _T("w: %.2f"), w);
    settextcolor(RGB(100, 0, 100));
    settextstyle(16, 0, _T("Arial"));
    outtextxy(scx + center_r + 10, scy - 10, w_buf);
    
    float half_L = ROBOT_L / 2.0f;
    float wheel_offsets[4][2] = {
        { half_L,  half_L}, 
        { half_L, -half_L}, 
        {-half_L, -half_L}, 
        {-half_L,  half_L} 
    };
    
    int wheel_r = (int)(WHEEL_D/2 * SCALE);

    for (int i = 0; i < 4; ++i) {
        float lx = wheel_offsets[i][0];
        float ly = wheel_offsets[i][1];
        
        // Relative position rotated
        float rx = lx * cos_t - ly * sin_t;
        float ry = lx * sin_t + ly * cos_t;
        
        // Screen coordinates of wheel center
        int wcx = scx + (int)(rx * SCALE);
        int wcy = scy - (int)(ry * SCALE);
        
        // Draw Wheel
        setlinecolor(RGB(0, 100, 200));
        setfillcolor(RGB(100, 200, 255));
        fillcircle(wcx, wcy, wheel_r); 
        
        // Wheel ID
        TCHAR id[2];
        _stprintf_s(id, _T("%d"), i + 1);
        settextcolor(BLACK);
        setbkmode(TRANSPARENT);
        settextstyle(16, 0, _T("Arial"));
        outtextxy(wcx - 4, wcy - 8, id);
        
        // Draw Local Coordinate System (Small)
        int axis_len = 25;
        // Local X (Red) - Aligned with Robot Heading
        setlinecolor(RGB(255, 0, 0)); 
        line(wcx, wcy, wcx + (int)(cos_t * axis_len), wcy - (int)(sin_t * axis_len));
        // Local Y (Green) - Perpendicular to Robot Heading
        setlinecolor(RGB(0, 200, 0));
        line(wcx, wcy, wcx + (int)(-sin_t * axis_len), wcy - (int)(cos_t * axis_len)); // Rotated 90 deg (x -> -y, y -> x)
        
        // Calculate Velocity Vector of this wheel center in Global Frame
        // V_point = V_cm + w x r
        // Cross product w(0,0,w) x r(rx, ry, 0) = (-w*ry, w*rx, 0)
        // Use GLOBAL robot velocity here
        float v_wx = gvx - w * ry;
        float v_wy = gvy + w * rx;
        
        float v_w_speed = sqrt(v_wx*v_wx + v_wy*v_wy);
        
        if (v_w_speed > 0.1f) {
            float v_w_angle = atan2(v_wy, v_wx);
            // Draw velocity arrow from wheel center
            draw_arrow(wcx, wcy, v_w_angle, v_w_speed * 8.0f, RGB(180, 0, 180), v_w_speed, true, 0.0f);
        }
    }
}
