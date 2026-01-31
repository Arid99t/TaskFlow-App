#pragma once

#include "timer.h"
#include "storage.h"
#include <string>

struct GLFWwindow;
struct ImFont;

class App {
public:
    App();
    ~App();

    bool init(GLFWwindow* window, ImFont* large_font);
    void update(double dt);
    void render();
    bool should_close() const { return should_close_; }

private:
    // Panels
    void render_timer_panel();
    void render_task_panel();
    void render_stats_panel();
    void render_settings_popup();
    void render_add_task_popup();
    void render_edit_task_popup();

    // Helpers
    void add_task();
    void delete_task(int index);
    void toggle_task(int index);
    std::string generate_id() const;
    void notify(const std::string& title, const std::string& message);
    void play_sound();

    // Core
    GLFWwindow*   window_     = nullptr;
    ImFont*       large_font_ = nullptr;
    PomodoroTimer timer_;
    Storage       storage_;

    // UI flags
    bool should_close_    = false;
    bool show_settings_   = false;
    bool show_add_task_   = false;
    bool show_edit_task_  = false;
    bool show_stats_      = false;

    // Add / edit task form buffers
    char task_title_buf_[256]    = {};
    char task_desc_buf_[1024]    = {};
    char task_category_buf_[128] = {};
    char task_due_buf_[32]       = {};
    int  task_priority_          = 1;
    int  editing_index_          = -1;

    // Search / filter
    char search_buf_[256] = {};
    int  filter_priority_ = -1;  // -1 = all
    bool show_completed_  = true;

    // Settings scratch copy (edited in popup, applied on OK)
    AppSettings settings_edit_;
    int work_min_edit_  = 25;
    int sbreak_min_edit_ = 5;
    int lbreak_min_edit_ = 15;
    int cycles_edit_     = 4;
    bool sound_edit_     = true;

    // Stats
    int today_sessions_ = 0;
    int today_minutes_  = 0;
};
