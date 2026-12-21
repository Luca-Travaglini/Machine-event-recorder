#ifndef EVENT_LOGGER_H
#define EVENT_LOGGER_H

#include <chrono>
#include <fstream>
#include <mutex>
#include <string>

#include "Types.h"

class EventLogger {
public:
    EventLogger(const std::string& file_path,
                std::chrono::steady_clock::time_point start_time);

    EventLogger(const EventLogger&) = delete;
    EventLogger& operator=(const EventLogger&) = delete;

    bool is_open() const;
    void log(EventType event, int alarm_id, int trigger_index);

private:
    static const char* event_to_string(EventType event);

    std::chrono::steady_clock::time_point start_time_;
    std::ofstream file_;
    mutable std::mutex mutex_;
};

#endif
