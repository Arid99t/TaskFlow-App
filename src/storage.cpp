#include "storage.h"

#include <ctime>
#include <fstream>
#include <filesystem>
#include <random>
#include <sstream>

#ifdef _WIN32
#include <shlobj.h>
#include <windows.h>
#endif

namespace fs = std::filesystem;

// ── JSON serialization ─────────────────────────────────────────────────────

void to_json(nlohmann::json& j, const Task& t) {
    j = nlohmann::json{
        {"id",          t.id},
        {"title",       t.title},
        {"description", t.description},
        {"category",    t.category},
        {"priority",    t.priority},
        {"completed",   t.completed},
        {"due_date",    t.due_date},
        {"created_at",  t.created_at},
        {"pomodoros",   t.pomodoros}
    };
}

void from_json(const nlohmann::json& j, Task& t) {
    j.at("id").get_to(t.id);
    j.at("title").get_to(t.title);
    if (j.contains("description")) j.at("description").get_to(t.description);
    if (j.contains("category"))    j.at("category").get_to(t.category);
    if (j.contains("priority"))    j.at("priority").get_to(t.priority);
    if (j.contains("completed"))   j.at("completed").get_to(t.completed);
    if (j.contains("due_date"))    j.at("due_date").get_to(t.due_date);
    if (j.contains("created_at"))  j.at("created_at").get_to(t.created_at);
    if (j.contains("pomodoros"))   j.at("pomodoros").get_to(t.pomodoros);
}

void to_json(nlohmann::json& j, const SessionRecord& r) {
    j = nlohmann::json{
        {"date",         r.date},
        {"work_minutes", r.work_minutes},
        {"sessions",     r.sessions}
    };
}

void from_json(const nlohmann::json& j, SessionRecord& r) {
    j.at("date").get_to(r.date);
    if (j.contains("work_minutes")) j.at("work_minutes").get_to(r.work_minutes);
    if (j.contains("sessions"))     j.at("sessions").get_to(r.sessions);
}

void to_json(nlohmann::json& j, const AppSettings& s) {
    j = nlohmann::json{
        {"work_seconds",               s.work_seconds},
        {"short_break_seconds",        s.short_break_seconds},
        {"long_break_seconds",         s.long_break_seconds},
        {"sessions_before_long_break", s.sessions_before_long_break},
        {"sound_enabled",              s.sound_enabled}
    };
}

void from_json(const nlohmann::json& j, AppSettings& s) {
    if (j.contains("work_seconds"))               j.at("work_seconds").get_to(s.work_seconds);
    if (j.contains("short_break_seconds"))        j.at("short_break_seconds").get_to(s.short_break_seconds);
    if (j.contains("long_break_seconds"))         j.at("long_break_seconds").get_to(s.long_break_seconds);
    if (j.contains("sessions_before_long_break")) j.at("sessions_before_long_break").get_to(s.sessions_before_long_break);
    if (j.contains("sound_enabled"))              j.at("sound_enabled").get_to(s.sound_enabled);
}

// ── Helpers ─────────────────────────────────────────────────────────────────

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

// ── Storage implementation ──────────────────────────────────────────────────

Storage::Storage() = default;

std::string Storage::data_dir() const {
#ifdef _WIN32
    char path[MAX_PATH];
    if (SUCCEEDED(SHGetFolderPathA(nullptr, CSIDL_APPDATA, nullptr, 0, path))) {
        return std::string(path) + "\\TaskFlow";
    }
    return ".";
#elif __APPLE__
    const char* home = std::getenv("HOME");
    if (home) return std::string(home) + "/Library/Application Support/TaskFlow";
    return ".";
#else
    const char* home = std::getenv("HOME");
    if (home) return std::string(home) + "/.config/taskflow";
    return ".";
#endif
}

std::string Storage::data_path() const {
    return data_dir() + "/data.json";
}

bool Storage::load() {
    std::string path = data_path();
    if (!fs::exists(path)) return true; // first run, nothing to load

    std::ifstream file(path);
    if (!file.is_open()) return false;

    try {
        nlohmann::json j;
        file >> j;

        if (j.contains("tasks"))    j.at("tasks").get_to(tasks_);
        if (j.contains("history"))  j.at("history").get_to(history_);
        if (j.contains("settings")) j.at("settings").get_to(settings_);
    } catch (...) {
        return false;
    }
    return true;
}

bool Storage::save() const {
    std::string dir = data_dir();
    fs::create_directories(dir);

    nlohmann::json j;
    j["tasks"]    = tasks_;
    j["history"]  = history_;
    j["settings"] = settings_;

    std::ofstream file(data_path());
    if (!file.is_open()) return false;
    file << j.dump(2);
    return file.good();
}

void Storage::record_session(int work_minutes) {
    std::string today = today_string();
    for (auto& rec : history_) {
        if (rec.date == today) {
            rec.work_minutes += work_minutes;
            rec.sessions++;
            return;
        }
    }
    history_.push_back({today, work_minutes, 1});
}
