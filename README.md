# Machine Event Recorder

![C++17](https://img.shields.io/badge/C%2B%2B-17-blue?logo=cplusplus)
![CMake](https://img.shields.io/badge/CMake-3.16%2B-064F8C?logo=cmake)
![Platform](https://img.shields.io/badge/Platform-Linux-lightgrey?logo=linux)

A multi-threaded C++17 event recorder that replays machine vibration streams in real time, detects rising-edge alarms, captures pre- and post-trigger sample windows (including overlapping events), and saves per-alarm CSV files asynchronously without stalling detection.

## Architecture

Three worker threads communicate through thread-safe monitors built with `std::mutex` and `std::condition_variable`, while a synchronized logger records every lifecycle event with monotonic timestamps:

```mermaid
flowchart LR
    CSV["vibrations.csv"] --> S["Sampler Thread"]
    S --> CB["CircularBuffer (Bounded)"]
    CB --> D["Detector Thread"]
    D --> CQ["CaptureQueue (FIFO)"]
    CQ --> W["Writer Thread"]
    W --> OUT["capture_id.csv"]
    D --> EL["EventLogger"]
    W --> EL
    EL --> LOG["events.csv"]
```

- **Sampler:** Replays samples on `std::chrono::steady_clock` at the configured sampling interval and signals end-of-input.
- **Detector:** Inspects every sample in order, detects rising edges (`< threshold` → `>= threshold`), tracks overlapping capture windows, flushes truncated windows at EOF, and closes the capture queue.
- **Writer:** Writes one capture file at a time outside all locks while detection continues concurrently.

## Quick Start

### 1. Build

Requires Linux, CMake 3.16+, and a C++17 compiler (`g++`).

```bash
cmake -S . -B build
cmake --build build
```

### 2. Run

```bash
# Default: reads ./config.txt and ./vibrations.csv, writes to ./output/
./build/recorder

# Custom input directory: reads <input_dir>/config.txt and <input_dir>/vibrations.csv, writes to ./output/
./build/recorder <input_dir>
```

Start each manual run with an empty `output/` directory.

### 3. Run Verification Scenarios

Each scenario target cleans `output/` automatically and runs `recorder` on its fixture:

```bash
make -C build scenario_a   # Overlapping windows with slow writer
make -C build scenario_b   # Start-of-signal and EOF truncation
make -C build scenario_c   # No alarms (header-only events.csv)
```

Adding a new subdirectory under `tests/scenarios/` and re-running `cmake -S . -B build` registers its `make` target automatically.

## Input & Output Files

| File | Location | Format & Description |
| :--- | :--- | :--- |
| `config.txt` | `<input_dir>/` | `key=value` lines: `threshold` (`> 0`), `pre_samples` (`>= 0`), `post_samples` (`>= 0`), `sample_ms` (`> 0`), `write_ms` (`>= 0`). |
| `vibrations.csv` | `<input_dir>/` | Header `value`, followed by one finite real number per line (first row is sample `0`). |
| `capture_<id>.csv` | `output/` | Header `sample_index,value`, one file per alarm (`id` starting at `1`) in ascending index order. |
| `events.csv` | `output/` | Header `event,alarm_id,trigger_index,elapsed_ms`, logging `alarm`, `ready`, `write_start`, and `saved` in causal order. |

## Project Layout

```text
.
├── CMakeLists.txt
├── README.md
├── app/
│   └── main.cpp               # CLI parsing, setup, and thread lifecycle
├── include/                   # Public headers (Types, ConfigLoader, monitors, workers)
├── src/                       # Implementations compiled into recorder_core
├── tests/
│   └── scenarios/             # Read-only Scenario A, B, and C input fixtures
├── output/                    # Generated runtime outputs (git-ignored)
└── docs/                      # Architecture decisions and AI usage log
```

See [docs/DESIGN_DECISIONS.md](docs/DESIGN_DECISIONS.md) for concurrency invariants and design trade-offs.
