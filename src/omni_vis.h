#ifndef OMNI_VIS_H
#define OMNI_VIS_H

#include <graphics.h>
#include <vector>
#include <string>
#include <tchar.h>
#include "omni_config.h"

// Window Configuration
extern int WINDOW_W;
extern int WINDOW_H;
extern int SPLIT_X;
extern int SIM_CENTER_X;
extern int SIM_CENTER_Y;
extern float SCALE; 

struct Point {
    float x, y;
};

// Input Field Structure
struct InputField {
    int x, y, w, h;
    TCHAR buffer[32]; // Changed to TCHAR for easier drawing
    float value;
    bool is_focused;
    const TCHAR* label;
};

// Trajectory Management
class Trajectory {
public:
    void add_point(float x, float y);
    void draw(int origin_x, int origin_y, float scale);
    void reset();
private:
    std::vector<Point> points;
    const int MAX_POINTS = 3000; 
};

// Speed Graph (Oscilloscope)
class SpeedGraph {
public:
    void update(float n1, float n2, float n3, float n4);
    void draw(int x, int y, int w, int h);
    void reset();
private:
    std::vector<float> history[4];
    const int MAX_HISTORY = 200; // History length
    float max_val = 20.0f; // Initial vertical scale
};

// Visualization Functions
void draw_ui(float x, float y, float vx, float vy, float w, float n1, float n2, float n3, float n4, InputField* inputs, bool reset_highlight = false, SpeedGraph* graph = nullptr);
void draw_robot(float x, float y, float theta, float n1, float n2, float n3, float n4, float vx, float vy, float w);
void draw_arrow(int cx, int cy, float angle, float length, COLORREF color, float value = 0.0f, bool show_val = false, float start_offset = 0.0f);
void draw_grid();

#endif // OMNI_VIS_H
