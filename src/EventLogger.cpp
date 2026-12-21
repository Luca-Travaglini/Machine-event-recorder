#include "EventLogger.h"

#include <iostream>

EventLogger::EventLogger(const std::string& file_path,
                         std::chrono::steady_clock::time_point start_time)
    : start_time_{start_time},
      file_{file_path} {
    if (!file_.is_open()) {
        std::cerr << "Error: unable to open event log '" << file_path << "'.\n";
        return;
    }
    file_ << "event,alarm_id,trigger_index,elapsed_ms\n";
    file_.flush();
}

bool EventLogger::is_open() const {
    std::lock_guard<std::mutex> lock{mutex_};
    return file_.is_open();
}

void EventLogger::log(EventType event, int alarm_id, int trigger_index) {
    std::lock_guard<std::mutex> lock{mutex_};
    if (!file_.is_open()) {
        return;
    }

    const auto now = std::chrono::steady_clock::now();
    const auto elapsed_ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(now - start_time_).count();

    file_ << event_to_string(event) << ',' << alarm_id << ','
          << trigger_index << ',' << elapsed_ms << '\n';
    file_.flush();
}

const char* EventLogger::event_to_string(EventType event) {
    switch (event) {
        case EventType::alarm:
            return "alarm";
        case EventType::ready:
            return "ready";
        case EventType::write_start:
            return "write_start";
        case EventType::saved:
            return "saved";
    }
    return "unknown";
}
