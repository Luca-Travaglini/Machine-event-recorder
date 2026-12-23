#ifndef WRITER_H
#define WRITER_H

#include <string>

#include "CaptureQueue.h"
#include "EventLogger.h"
#include "Types.h"

class Writer {
public:
    Writer(const std::string& output_dir,
           int write_ms,
           CaptureQueue& capture_queue,
           EventLogger& logger);

    void operator()();

private:
    bool write_capture(const Capture& capture) const;
    static const char* sensor_to_string(SensorType sensor);

    std::string output_dir_;
    int write_ms_;
    CaptureQueue& capture_queue_;
    EventLogger& logger_;
};

#endif
