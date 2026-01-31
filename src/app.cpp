#include "app.h"
#include "imgui.h"
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <random>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

// ── Colour helpers ──────────────────────────────────────────────────────────

static ImVec4 priority_color(int p) {
    switch (p) {
    case 2:  return {0.90f, 0.30f, 0.30f, 1.0f}; // high – red
    case 1:  return {0.95f, 0.75f, 0.20f, 1.0f}; // med  – amber
    default: return {0.40f, 0.80f, 0.45f, 1.0f}; // low  – green
    }
}

static const char* priority_label(int p) {
    switch (p) {
    case 2:  return "High";
    case 1:  return "Medium";
    default: return "Low";
    }
}

static std::string today_string() {
    std::time_t t  = std::time(nullptr);
    std::tm*    tm = std::localtime(&t);
    char buf[16];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d", tm);
    return buf;
}

static std::string now_string() {
    std::time_t t  = std::time(nullptr);
    std::tm*    tm = std::localtime(&t);
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", tm);
    return buf;
}

// ── App lifecycle ───────────────────────────────────────────────────────────

App::App() = default;
App::~App() { storage_.save(); }

bool App::init(GLFWwindow* window, ImFont* large_font) {
    window_     = window;
    large_font_ = large_font;

    storage_.load();

    // Apply stored settings to timer
    TimerSettings ts;
    auto& s    = storage_.settings();
    ts.work_seconds        = s.work_seconds;
    ts.short_break_seconds = s.short_break_seconds;
    ts.long_break_seconds  = s.long_break_seconds;
    ts.sessions_before_long_break = s.sessions_before_long_break;
    timer_.set_settings(ts);

    timer_.set_callback([this](TimerState new_state, const std::string& msg) {
        if (new_state == TimerState::ShortBreak || new_state == TimerState::LongBreak) {
            // a work session just finished
            int mins = storage_.settings().work_seconds / 60;
            storage_.record_session(mins);
            storage_.save();
        }
        if (storage_.settings().sound_enabled) play_sound();
        notify("TaskFlow", msg);
    });

    // Calculate today's stats
    std::string today = today_string();
    for (auto& r : storage_.history()) {
        if (r.date == today) {
            today_sessions_ = r.sessions;
            today_minutes_  = r.work_minutes;
            break;
        }
    }
    return true;
}

void App::update(double dt) {
    timer_.update(dt);
}

// ── ID generation ───────────────────────────────────────────────────────────

std::string App::generate_id() const {
    static std::mt19937 rng(static_cast<unsigned>(std::time(nullptr)));
    static std::uniform_int_distribution<int> dist(100000, 999999);
    auto t = std::time(nullptr);
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%lld_%d", static_cast<long long>(t), dist(rng));
    return buf;
}

// ── Platform notifications ──────────────────────────────────────────────────

void App::play_sound() {
#ifdef _WIN32
    MessageBeep(MB_ICONINFORMATION);
#elif __APPLE__
    std::system("afplay /System/Library/Sounds/Glass.aiff &");
#else
    // Linux: try paplay or aplay
    std::system("paplay /usr/share/sounds/freedesktop/stereo/complete.oga 2>/dev/null &");
#endif
}

void App::notify(const std::string& title, const std::string& message) {
    // Flash the window title
    std::string flash_title = "*** " + message + " ***";
    glfwSetWindowTitle(window_, flash_title.c_str());

    // Platform notification
#ifdef __APPLE__
    std::string cmd = "osascript -e 'display notification \"" + message +
                      "\" with title \"" + title + "\" sound name \"Glass\"' &";
    std::system(cmd.c_str());
#endif
    // On Windows the MessageBeep + title flash is sufficient
}

// ── Main render ─────────────────────────────────────────────────────────────

void App::render() {
    // Update today stats
    std::string today = today_string();
    today_sessions_ = 0;
    today_minutes_  = 0;
    for (auto& r : storage_.history()) {
        if (r.date == today) {
            today_sessions_ = r.sessions;
            today_minutes_  = r.work_minutes;
            break;
        }
    }

    // Restore title if timer is running and we previously flashed it
    if (timer_.is_running()) {
        glfwSetWindowTitle(window_, "TaskFlow");
    }

    // Full-window ImGui frame
    ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGui::Begin("##Main", nullptr,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoBringToFrontOnFocus |
        ImGuiWindowFlags_MenuBar);

    // ── Menu bar ──
    if (ImGui::BeginMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("Save"))  storage_.save();
            ImGui::Separator();
            if (ImGui::MenuItem("Exit"))  should_close_ = true;
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("View")) {
            ImGui::MenuItem("Statistics", nullptr, &show_stats_);
            ImGui::MenuItem("Show Completed Tasks", nullptr, &show_completed_);
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Timer")) {
            if (ImGui::MenuItem("Start / Resume", nullptr, false, !timer_.is_running()))
                timer_.start();
            if (ImGui::MenuItem("Pause", nullptr, false, timer_.is_running()))
                timer_.pause();
            if (ImGui::MenuItem("Reset"))  timer_.reset();
            if (ImGui::MenuItem("Skip"))   timer_.skip();
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Options")) {
            if (ImGui::MenuItem("Settings...")) {
                auto& s = storage_.settings();
                work_min_edit_   = s.work_seconds / 60;
                sbreak_min_edit_ = s.short_break_seconds / 60;
                lbreak_min_edit_ = s.long_break_seconds / 60;
                cycles_edit_     = s.sessions_before_long_break;
                sound_edit_      = s.sound_enabled;
                show_settings_   = true;
            }
            ImGui::EndMenu();
        }
        ImGui::EndMenuBar();
    }

    // ── Two-column layout ──
    float total_w = ImGui::GetContentRegionAvail().x;
    float timer_w = 300.0f;

    // Left: Timer
    ImGui::BeginChild("##TimerPane", ImVec2(timer_w, 0), ImGuiChildFlags_Borders);
    render_timer_panel();
    ImGui::EndChild();

    ImGui::SameLine();

    // Right: Tasks
    ImGui::BeginChild("##TaskPane", ImVec2(0, 0), ImGuiChildFlags_Borders);
    render_task_panel();
    ImGui::EndChild();

    ImGui::End();

    // Popups
    if (show_settings_)  render_settings_popup();
    if (show_add_task_)  render_add_task_popup();
    if (show_edit_task_) render_edit_task_popup();
    if (show_stats_)     render_stats_panel();
}

// ── Timer panel ─────────────────────────────────────────────────────────────

void App::render_timer_panel() {
    float w = ImGui::GetContentRegionAvail().x;

    // State badge
    {
        ImVec4 col;
        switch (timer_.state()) {
        case TimerState::Working:    col = {0.20f, 0.60f, 0.95f, 1.0f}; break;
        case TimerState::ShortBreak: col = {0.40f, 0.80f, 0.45f, 1.0f}; break;
        case TimerState::LongBreak:  col = {0.70f, 0.50f, 0.90f, 1.0f}; break;
        default:                     col = {0.55f, 0.55f, 0.60f, 1.0f}; break;
        }
        auto label = timer_.state_label();
        ImGui::PushStyleColor(ImGuiCol_Button, col);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, col);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, col);
        float bw = ImGui::CalcTextSize(label.c_str()).x + 24;
        ImGui::SetCursorPosX((w - bw) * 0.5f);
        ImGui::Button(label.c_str(), ImVec2(bw, 0));
        ImGui::PopStyleColor(3);
    }

    ImGui::Spacing();
    ImGui::Spacing();

    // Large timer display
    {
        auto ts = timer_.time_string();
        if (large_font_) ImGui::PushFont(large_font_);
        ImVec2 tsz = ImGui::CalcTextSize(ts.c_str());
        ImGui::SetCursorPosX((w - tsz.x) * 0.5f);
        // Color based on state
        ImVec4 tcol = {1, 1, 1, 1};
        if (timer_.state() == TimerState::Working)
            tcol = {0.35f, 0.75f, 1.0f, 1.0f};
        else if (timer_.state() == TimerState::ShortBreak || timer_.state() == TimerState::LongBreak)
            tcol = {0.50f, 0.90f, 0.55f, 1.0f};
        ImGui::TextColored(tcol, "%s", ts.c_str());
        if (large_font_) ImGui::PopFont();
    }

    ImGui::Spacing();

    // Progress bar
    {
        ImVec4 pbar_col;
        switch (timer_.state()) {
        case TimerState::Working:    pbar_col = {0.20f, 0.60f, 0.95f, 1.0f}; break;
        case TimerState::ShortBreak: pbar_col = {0.40f, 0.80f, 0.45f, 1.0f}; break;
        case TimerState::LongBreak:  pbar_col = {0.70f, 0.50f, 0.90f, 1.0f}; break;
        default:                     pbar_col = {0.35f, 0.35f, 0.40f, 1.0f}; break;
        }
        ImGui::PushStyleColor(ImGuiCol_PlotHistogram, pbar_col);
        ImGui::ProgressBar(timer_.progress(), ImVec2(-1, 6), "");
        ImGui::PopStyleColor();
    }

    ImGui::Spacing();
    ImGui::Spacing();

    // Control buttons
    {
        float btn_w = (w - 16) / 3.0f;
        if (timer_.is_running()) {
            if (ImGui::Button("Pause", ImVec2(btn_w, 32)))
                timer_.pause();
        } else {
            if (ImGui::Button("Start", ImVec2(btn_w, 32)))
                timer_.start();
        }
        ImGui::SameLine();
        if (ImGui::Button("Reset", ImVec2(btn_w, 32)))
            timer_.reset();
        ImGui::SameLine();
        if (ImGui::Button("Skip", ImVec2(btn_w, 32)))
            timer_.skip();
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Session info
    {
        auto& s = timer_.get_settings();
        ImGui::Text("Session:  %d / %d", timer_.completed_sessions() % s.sessions_before_long_break + (timer_.state() == TimerState::Working ? 1 : 0), s.sessions_before_long_break);
        ImGui::Text("Completed: %d", timer_.completed_sessions());
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Today's summary
    {
        ImGui::TextColored({0.65f, 0.85f, 1.0f, 1.0f}, "Today");
        ImGui::Text("Sessions:  %d", today_sessions_);
        int h = today_minutes_ / 60;
        int m = today_minutes_ % 60;
        if (h > 0)
            ImGui::Text("Focus:     %dh %dm", h, m);
        else
            ImGui::Text("Focus:     %dm", m);
    }
}

// ── Task panel ──────────────────────────────────────────────────────────────

void App::render_task_panel() {
    float w = ImGui::GetContentRegionAvail().x;

    // Header row: Title + Add button
    ImGui::TextColored({0.65f, 0.85f, 1.0f, 1.0f}, "Tasks");
    ImGui::SameLine(w - 80);
    if (ImGui::Button("+ Add", ImVec2(80, 0))) {
        std::memset(task_title_buf_, 0, sizeof(task_title_buf_));
        std::memset(task_desc_buf_, 0, sizeof(task_desc_buf_));
        std::memset(task_category_buf_, 0, sizeof(task_category_buf_));
        std::memset(task_due_buf_, 0, sizeof(task_due_buf_));
        task_priority_ = 1;
        show_add_task_ = true;
    }

    // Search bar
    ImGui::SetNextItemWidth(w - 120);
    ImGui::InputTextWithHint("##search", "Search tasks...", search_buf_, sizeof(search_buf_));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100);
    const char* filter_items[] = {"All", "High", "Medium", "Low"};
    int filter_idx = filter_priority_ + 1; // -1 -> 0 (All)
    if (ImGui::Combo("##filter", &filter_idx, filter_items, 4)) {
        filter_priority_ = filter_idx - 1;
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Task list
    auto& tasks = storage_.tasks();
    std::string search_lower;
    {
        search_lower = search_buf_;
        std::transform(search_lower.begin(), search_lower.end(), search_lower.begin(), ::tolower);
    }

    int delete_idx = -1;
    int active_count = 0;
    int completed_count = 0;

    for (int i = 0; i < static_cast<int>(tasks.size()); i++) {
        auto& task = tasks[i];

        // Count
        if (task.completed) completed_count++;
        else active_count++;

        // Filter by completion
        if (task.completed && !show_completed_) continue;

        // Filter by priority
        if (filter_priority_ >= 0 && task.priority != filter_priority_) continue;

        // Filter by search
        if (!search_lower.empty()) {
            std::string title_lower = task.title;
            std::transform(title_lower.begin(), title_lower.end(), title_lower.begin(), ::tolower);
            std::string cat_lower = task.category;
            std::transform(cat_lower.begin(), cat_lower.end(), cat_lower.begin(), ::tolower);
            if (title_lower.find(search_lower) == std::string::npos &&
                cat_lower.find(search_lower) == std::string::npos)
                continue;
        }

        ImGui::PushID(i);

        // Priority indicator
        ImVec4 pcol = priority_color(task.priority);
        ImGui::PushStyleColor(ImGuiCol_Button, pcol);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, pcol);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, pcol);
        ImGui::Button("##pri", ImVec2(6, 36));
        ImGui::PopStyleColor(3);
        ImGui::SameLine();

        // Checkbox
        bool completed = task.completed;
        if (ImGui::Checkbox("##done", &completed)) {
            toggle_task(i);
        }
        ImGui::SameLine();

        // Task content block
        ImGui::BeginGroup();
        {
            if (task.completed) {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.5f, 0.5f, 0.5f, 1.0f));
                ImGui::Text("%s", task.title.c_str());
                ImGui::PopStyleColor();
            } else {
                ImGui::Text("%s", task.title.c_str());
            }

            // Subtitle line: category + due date + pomodoros
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.55f, 0.55f, 0.60f, 1.0f));
            std::string sub;
            if (!task.category.empty()) sub += "[" + task.category + "]  ";
            sub += priority_label(task.priority);
            if (!task.due_date.empty()) sub += "  Due: " + task.due_date;
            if (task.pomodoros > 0) {
                char pbuf[32];
                std::snprintf(pbuf, sizeof(pbuf), "  %d pom.", task.pomodoros);
                sub += pbuf;
            }
            ImGui::TextWrapped("%s", sub.c_str());
            ImGui::PopStyleColor();
        }
        ImGui::EndGroup();

        // Action buttons (right-aligned)
        ImGui::SameLine(ImGui::GetContentRegionAvail().x - 60);
        if (ImGui::Button("Edit", ImVec2(28, 28))) {
            editing_index_ = i;
            std::strncpy(task_title_buf_, task.title.c_str(), sizeof(task_title_buf_) - 1);
            std::strncpy(task_desc_buf_, task.description.c_str(), sizeof(task_desc_buf_) - 1);
            std::strncpy(task_category_buf_, task.category.c_str(), sizeof(task_category_buf_) - 1);
            std::strncpy(task_due_buf_, task.due_date.c_str(), sizeof(task_due_buf_) - 1);
            task_priority_ = task.priority;
            show_edit_task_ = true;
        }
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.7f, 0.2f, 0.2f, 0.6f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.8f, 0.3f, 0.3f, 0.8f));
        if (ImGui::Button("X", ImVec2(28, 28))) {
            delete_idx = i;
        }
        ImGui::PopStyleColor(2);

        ImGui::PopID();
        ImGui::Spacing();
    }

    // Deferred delete
    if (delete_idx >= 0) {
        delete_task(delete_idx);
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Summary
    ImGui::TextColored({0.55f, 0.55f, 0.60f, 1.0f},
        "%d active, %d completed", active_count, completed_count);
}

// ── Stats panel ─────────────────────────────────────────────────────────────

void App::render_stats_panel() {
    ImGui::SetNextWindowSize(ImVec2(500, 400), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Statistics", &show_stats_)) {
        ImGui::End();
        return;
    }

    auto& history = storage_.history();

    if (history.empty()) {
        ImGui::Text("No sessions recorded yet. Start a Pomodoro to begin tracking!");
        ImGui::End();
        return;
    }

    // Summary stats
    int total_sessions = 0, total_minutes = 0;
    for (auto& r : history) {
        total_sessions += r.sessions;
        total_minutes  += r.work_minutes;
    }

    ImGui::TextColored({0.65f, 0.85f, 1.0f, 1.0f}, "All Time");
    ImGui::Separator();
    ImGui::Text("Total sessions:    %d", total_sessions);
    int h = total_minutes / 60;
    int m = total_minutes % 60;
    ImGui::Text("Total focus time:  %dh %dm", h, m);
    ImGui::Text("Days tracked:      %d", static_cast<int>(history.size()));
    if (!history.empty()) {
        float avg = static_cast<float>(total_minutes) / history.size();
        ImGui::Text("Avg per day:       %.0f min", avg);
    }

    ImGui::Spacing();
    ImGui::Spacing();
    ImGui::TextColored({0.65f, 0.85f, 1.0f, 1.0f}, "Daily History");
    ImGui::Separator();

    // Show last 30 days as a table
    if (ImGui::BeginTable("##hist", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("Date");
        ImGui::TableSetupColumn("Sessions");
        ImGui::TableSetupColumn("Minutes");
        ImGui::TableHeadersRow();

        int start = std::max(0, static_cast<int>(history.size()) - 30);
        for (int i = static_cast<int>(history.size()) - 1; i >= start; i--) {
            auto& r = history[i];
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0); ImGui::Text("%s", r.date.c_str());
            ImGui::TableSetColumnIndex(1); ImGui::Text("%d", r.sessions);
            ImGui::TableSetColumnIndex(2); ImGui::Text("%d", r.work_minutes);
        }
        ImGui::EndTable();
    }

    ImGui::End();
}

// ── Settings popup ──────────────────────────────────────────────────────────

void App::render_settings_popup() {
    ImGui::SetNextWindowSize(ImVec2(400, 320), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Settings", &show_settings_)) {
        ImGui::End();
        return;
    }

    ImGui::TextColored({0.65f, 0.85f, 1.0f, 1.0f}, "Timer Durations");
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::SliderInt("Work (min)",        &work_min_edit_,   1, 90);
    ImGui::SliderInt("Short break (min)", &sbreak_min_edit_, 1, 30);
    ImGui::SliderInt("Long break (min)",  &lbreak_min_edit_, 1, 60);
    ImGui::SliderInt("Sessions before long break", &cycles_edit_, 1, 10);

    ImGui::Spacing();
    ImGui::TextColored({0.65f, 0.85f, 1.0f, 1.0f}, "Notifications");
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::Checkbox("Sound enabled", &sound_edit_);

    ImGui::Spacing();
    ImGui::Spacing();

    if (ImGui::Button("Apply", ImVec2(120, 32))) {
        auto& s = storage_.settings();
        s.work_seconds        = work_min_edit_ * 60;
        s.short_break_seconds = sbreak_min_edit_ * 60;
        s.long_break_seconds  = lbreak_min_edit_ * 60;
        s.sessions_before_long_break = cycles_edit_;
        s.sound_enabled       = sound_edit_;

        TimerSettings ts;
        ts.work_seconds        = s.work_seconds;
        ts.short_break_seconds = s.short_break_seconds;
        ts.long_break_seconds  = s.long_break_seconds;
        ts.sessions_before_long_break = s.sessions_before_long_break;
        timer_.set_settings(ts);

        storage_.save();
        show_settings_ = false;
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(120, 32))) {
        show_settings_ = false;
    }

    ImGui::End();
}

// ── Add task popup ──────────────────────────────────────────────────────────

void App::render_add_task_popup() {
    ImGui::SetNextWindowSize(ImVec2(450, 360), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Add Task", &show_add_task_)) {
        ImGui::End();
        return;
    }

    ImGui::InputText("Title", task_title_buf_, sizeof(task_title_buf_));
    ImGui::InputTextMultiline("Description", task_desc_buf_, sizeof(task_desc_buf_),
                              ImVec2(-1, 80));
    ImGui::InputText("Category", task_category_buf_, sizeof(task_category_buf_));

    const char* priorities[] = {"Low", "Medium", "High"};
    ImGui::Combo("Priority", &task_priority_, priorities, 3);

    ImGui::InputTextWithHint("Due date", "YYYY-MM-DD", task_due_buf_, sizeof(task_due_buf_));

    ImGui::Spacing();
    ImGui::Spacing();

    bool title_empty = std::strlen(task_title_buf_) == 0;
    if (title_empty) {
        ImGui::BeginDisabled();
    }
    if (ImGui::Button("Create", ImVec2(120, 32))) {
        add_task();
        show_add_task_ = false;
    }
    if (title_empty) {
        ImGui::EndDisabled();
    }

    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(120, 32))) {
        show_add_task_ = false;
    }

    ImGui::End();
}

// ── Edit task popup ─────────────────────────────────────────────────────────

void App::render_edit_task_popup() {
    if (editing_index_ < 0 || editing_index_ >= static_cast<int>(storage_.tasks().size())) {
        show_edit_task_ = false;
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(450, 380), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Edit Task", &show_edit_task_)) {
        ImGui::End();
        return;
    }

    ImGui::InputText("Title", task_title_buf_, sizeof(task_title_buf_));
    ImGui::InputTextMultiline("Description", task_desc_buf_, sizeof(task_desc_buf_),
                              ImVec2(-1, 80));
    ImGui::InputText("Category", task_category_buf_, sizeof(task_category_buf_));

    const char* priorities[] = {"Low", "Medium", "High"};
    ImGui::Combo("Priority", &task_priority_, priorities, 3);

    ImGui::InputTextWithHint("Due date", "YYYY-MM-DD", task_due_buf_, sizeof(task_due_buf_));

    auto& task = storage_.tasks()[editing_index_];
    ImGui::Spacing();
    ImGui::Text("Pomodoros completed: %d", task.pomodoros);

    ImGui::Spacing();
    ImGui::Spacing();

    bool title_empty = std::strlen(task_title_buf_) == 0;
    if (title_empty) ImGui::BeginDisabled();
    if (ImGui::Button("Save", ImVec2(120, 32))) {
        task.title       = task_title_buf_;
        task.description = task_desc_buf_;
        task.category    = task_category_buf_;
        task.due_date    = task_due_buf_;
        task.priority    = task_priority_;
        storage_.save();
        show_edit_task_ = false;
    }
    if (title_empty) ImGui::EndDisabled();

    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(120, 32))) {
        show_edit_task_ = false;
    }

    ImGui::End();
}

// ── Task operations ─────────────────────────────────────────────────────────

void App::add_task() {
    Task t;
    t.id          = generate_id();
    t.title       = task_title_buf_;
    t.description = task_desc_buf_;
    t.category    = task_category_buf_;
    t.priority    = task_priority_;
    t.due_date    = task_due_buf_;
    t.created_at  = now_string();

    // Insert sorted by priority (high first)
    auto& tasks = storage_.tasks();
    auto it = std::find_if(tasks.begin(), tasks.end(),
        [&](const Task& other) { return other.priority < t.priority; });
    tasks.insert(it, std::move(t));
    storage_.save();
}

void App::delete_task(int index) {
    auto& tasks = storage_.tasks();
    if (index >= 0 && index < static_cast<int>(tasks.size())) {
        tasks.erase(tasks.begin() + index);
        storage_.save();
    }
}

void App::toggle_task(int index) {
    auto& tasks = storage_.tasks();
    if (index >= 0 && index < static_cast<int>(tasks.size())) {
        tasks[index].completed = !tasks[index].completed;
        storage_.save();
    }
}
