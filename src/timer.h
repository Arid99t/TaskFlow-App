#pragma once
#include <functional>
#include <string>

enum class TimerState {
    Idle,
    Working,
    ShortBreak,
    LongBreak
};

struct TimerSettings {
    int work_seconds        = 25 * 60;
    int short_break_seconds =  5 * 60;
    int long_break_seconds  = 15 * 60;
    int sessions_before_long_break = 4;
};

class PomodoroTimer {
public:
    using Callback = std::function<void(TimerState new_state, const std::string& message)>;

    PomodoroTimer();

    void set_settings(const TimerSettings& s);
    const TimerSettings& get_settings() const { return settings_; }

    void start();
    void pause();
    void reset();
    void skip();
    void update(double dt);

    void set_callback(Callback cb) { callback_ = std::move(cb); }

    TimerState state()           const { return state_; }
    bool       is_running()      const { return running_; }
    int        remaining()       const { return static_cast<int>(remaining_); }
    int        total_duration()  const;
    int        completed_sessions() const { return completed_sessions_; }
    float      progress()        const;

    std::string state_label()    const;
    std::string time_string()    const;

private:
    void transition_next();

    TimerSettings settings_;
    TimerState    state_       = TimerState::Idle;
    bool          running_     = false;
    double        remaining_   = 0.0;
    int           completed_sessions_ = 0;
    int           session_in_cycle_   = 0;
    Callback      callback_;
};
