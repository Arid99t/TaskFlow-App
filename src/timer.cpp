#include "timer.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

PomodoroTimer::PomodoroTimer() {
    remaining_ = settings_.work_seconds;
}

void PomodoroTimer::set_settings(const TimerSettings& s) {
    settings_ = s;
    if (state_ == TimerState::Idle) {
        remaining_ = settings_.work_seconds;
    }
}

void PomodoroTimer::start() {
    if (state_ == TimerState::Idle) {
        state_     = TimerState::Working;
        remaining_ = settings_.work_seconds;
    }
    running_ = true;
}

void PomodoroTimer::pause() {
    running_ = false;
}

void PomodoroTimer::reset() {
    running_   = false;
    state_     = TimerState::Idle;
    remaining_ = settings_.work_seconds;
    completed_sessions_ = 0;
    session_in_cycle_   = 0;
}

void PomodoroTimer::skip() {
    running_ = false;
    transition_next();
}

void PomodoroTimer::update(double dt) {
    if (!running_) return;

    remaining_ -= dt;
    if (remaining_ <= 0.0) {
        remaining_ = 0.0;
        running_   = false;
        transition_next();
    }
}

void PomodoroTimer::transition_next() {
    TimerState next;
    std::string message;

    switch (state_) {
    case TimerState::Idle:
        next      = TimerState::Working;
        remaining_ = settings_.work_seconds;
        message   = "Focus time! Let's get to work.";
        break;

    case TimerState::Working:
        completed_sessions_++;
        session_in_cycle_++;
        if (session_in_cycle_ >= settings_.sessions_before_long_break) {
            next             = TimerState::LongBreak;
            remaining_       = settings_.long_break_seconds;
            session_in_cycle_ = 0;
            message          = "Great work! Take a long break.";
        } else {
            next       = TimerState::ShortBreak;
            remaining_ = settings_.short_break_seconds;
            message    = "Nice! Take a short break.";
        }
        break;

    case TimerState::ShortBreak:
    case TimerState::LongBreak:
        next       = TimerState::Working;
        remaining_ = settings_.work_seconds;
        message    = "Break's over. Back to work!";
        break;
    }

    state_ = next;
    if (callback_) callback_(next, message);
}

int PomodoroTimer::total_duration() const {
    switch (state_) {
    case TimerState::Idle:       return settings_.work_seconds;
    case TimerState::Working:    return settings_.work_seconds;
    case TimerState::ShortBreak: return settings_.short_break_seconds;
    case TimerState::LongBreak:  return settings_.long_break_seconds;
    }
    return settings_.work_seconds;
}

float PomodoroTimer::progress() const {
    int total = total_duration();
    if (total <= 0) return 0.0f;
    return 1.0f - static_cast<float>(remaining_ / total);
}

std::string PomodoroTimer::state_label() const {
    switch (state_) {
    case TimerState::Idle:       return "Ready";
    case TimerState::Working:    return "Focus";
    case TimerState::ShortBreak: return "Short Break";
    case TimerState::LongBreak:  return "Long Break";
    }
    return "Ready";
}

std::string PomodoroTimer::time_string() const {
    int secs = std::max(0, static_cast<int>(std::ceil(remaining_)));
    int m = secs / 60;
    int s = secs % 60;
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02d:%02d", m, s);
    return buf;
}
