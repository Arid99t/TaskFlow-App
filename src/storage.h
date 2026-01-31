#pragma once
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

struct Task {
    std::string id;
    std::string title;
    std::string description;
    std::string category;
    int         priority  = 1;   // 0 = Low, 1 = Medium, 2 = High
    bool        completed = false;
    std::string due_date;        // YYYY-MM-DD or empty
    std::string created_at;
    int         pomodoros  = 0;
};

struct SessionRecord {
    std::string date;            // YYYY-MM-DD
    int         work_minutes = 0;
    int         sessions     = 0;
};

struct AppSettings {
    int  work_seconds        = 25 * 60;
    int  short_break_seconds =  5 * 60;
    int  long_break_seconds  = 15 * 60;
    int  sessions_before_long_break = 4;
    bool sound_enabled       = true;
};

void to_json(nlohmann::json& j, const Task& t);
void from_json(const nlohmann::json& j, Task& t);
void to_json(nlohmann::json& j, const SessionRecord& r);
void from_json(const nlohmann::json& j, SessionRecord& r);
void to_json(nlohmann::json& j, const AppSettings& s);
void from_json(const nlohmann::json& j, AppSettings& s);

class Storage {
public:
    Storage();

    bool load();
    bool save() const;

    std::vector<Task>&          tasks()    { return tasks_; }
    std::vector<SessionRecord>& history()  { return history_; }
    AppSettings&                settings() { return settings_; }

    const std::vector<Task>&          tasks()    const { return tasks_; }
    const std::vector<SessionRecord>& history()  const { return history_; }
    const AppSettings&                settings() const { return settings_; }

    void record_session(int work_minutes);

private:
    std::string data_path() const;
    std::string data_dir()  const;

    std::vector<Task>          tasks_;
    std::vector<SessionRecord> history_;
    AppSettings                settings_;
};
