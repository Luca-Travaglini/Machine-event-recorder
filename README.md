# Machine Event Recorder

![C++17](https://img.shields.io/badge/C%2B%2B-17-blue?logo=cplusplus)
![CMake](https://img.shields.io/badge/CMake-3.16%2B-064F8C?logo=cmake)
![Platform](https://img.shields.io/badge/Platform-Linux-lightgrey?logo=linux)

A multi-threaded C++17 event recorder that replays machine vibration streams in real time, detects rising-edge alarms, captures pre- and post-trigger sample windows (including overlapping events), and saves per-alarm CSV files asynchronously without stalling detection.

## Architecture

Three worker threads communicate through thread-safe monitors built with `std::mutex` and `std::condition_variable`, while a synchronized logger records every lifecycle event with monotonic timestamps:

```mermaid
flowchart LR
    VIB_CSV["vibrations.csv"] --> S1["Sampler Thread 1 (vibrations)"]
    S1 --> VB["vib_buffer (CircularBuffer)"]
    VB --> D["Detector Thread (rising edge on vibrations; alternating try_pop & merge, temp first)"]

    subgraph OPT["Optional (if temperature.csv exists)"]
        TEMP_CSV["temperature.csv (optional)"] -.-> S2["Sampler Thread 2 (temperature)"]
        S2 -.-> TB["temp_buffer (CircularBuffer)"]
    end
    TB -.-> D

    D --> CQ["CaptureQueue (FIFO)"]
    CQ --> W["Writer Thread (sleeps write_ms & writes CSV outside locks)"]

    D -->|"alarm, ready"| EL["EventLogger (mutex)"]
    W -->|"write_start, saved"| EL

    subgraph OUT["output/"]
        CAP["capture_&lt;id&gt;.csv (3 cols with temp, else 2 cols)"]
        LOG["events.csv"]
    end

    W --> CAP
    EL --> LOG

    style OPT fill:none,stroke-dasharray: 5 5
    style OUT fill:none
```

*Solid arrows show the 3-thread base mode; the dashed branch enables automatically when `temperature.csv` is present (4-thread mode). `Detector` drains both buffers to EOF before calling `set_done()` on `CaptureQueue`.*

- **Sampler:** Replays samples on `std::chrono::steady_clock` at the configured sampling interval and signals end-of-input. When `temperature.csv` is present in `<input_dir>/`, a second `Sampler` thread and `CircularBuffer` are launched automatically (4-thread mode).
- **Detector:** Inspects every sample in order, detects rising edges on vibrations (`< threshold` → `>= threshold`), tracks overlapping capture windows across active sensors, flushes truncated windows at EOF, and closes the capture queue.
- **Writer:** Writes one capture file at a time outside all locks while detection continues concurrently.

## Quick Start

### 1. Build (once)

Requires Linux, CMake 3.16+, and a C++17 compiler (`g++`).

```bash
cmake -S . -B build && cmake --build build
```

### 2. Run Built-In Scenarios (`make`)

```bash
make -C build scenario_a          # Overlapping windows with slow writer
make -C build scenario_b          # Start-of-signal and EOF truncation
make -C build scenario_c          # No alarms (header-only events.csv)
make -C build scenario_temp_full  # Two-sensor mode (full temperature stream, indices 0..10)
make -C build scenario_temp_short # Two-sensor mode (temperature stream ends at index 7)
```

Each `make` target runs one test at a time, automatically clears `./output/` and writes results into `./output/<scenario_name>/`, and does not recompile C++ code unless source files changed.

### 3. Run Custom / External Tests

#### Option A — Inside `tests/` (uses `make`, auto-cleans `./output/`)

1. Create or copy a folder `tests/<test_name>/` containing `config.txt` and `vibrations.csv` (avoid spaces and reserved Make/CMake target names such as `all`, `clean`, `install`, `help`, or `recorder`).
2. Re-configure CMake once to register the new target, then run it with `make`:

```bash
cmake -S . -B build
make -C build <test_name>
```

#### Option B — External Folder Anywhere on Disk (no copying, manual run)

Suppose you have a test folder `~/my_test` (i.e., `/home/<user>/my_test`) anywhere on disk outside the project, containing the two required input files:

```text
~/my_test/
├── config.txt        # threshold, pre_samples, post_samples, sample_ms, write_ms
└── vibrations.csv    # sensor samples
```

From the project root (e.g., `~/project_ESP`), run:

```bash
rm -rf output && ./build/recorder ~/my_test
```

- **Input read from:** `~/my_test/config.txt` and `~/my_test/vibrations.csv`.
- **Output written to:** `./output/my_test/` inside the project root (`output/my_test/events.csv` and any `output/my_test/capture_*.csv`).
- **Why `rm -rf output` is needed:** when run manually (without `make`), `recorder` only creates the target output folder if missing and does not remove leftover files from a previous run.
- **No-argument shortcut:** if `config.txt` and `vibrations.csv` are placed directly in the project root, run `rm -rf output && ./build/recorder` (writes directly to `./output/`).
- **Paths with spaces:** wrap the path in double quotes using `$HOME` (for example, `rm -rf output && ./build/recorder "$HOME/my test"`).

## Input & Output Files

| File | Location | Format & Description |
| :--- | :--- | :--- |
| `config.txt` | `<input_dir>/` | `key=value` lines: `threshold` (`> 0`), `pre_samples` (`>= 0`), `post_samples` (`>= 0`), `sample_ms` (`> 0`), `write_ms` (`>= 0`). |
| `vibrations.csv` | `<input_dir>/` | Header `value`, followed by one finite real number per line (first row is sample `0`). |
| `temperature.csv` *(optional)* | `<input_dir>/` | Same `value` header and format as `vibrations.csv`; when present, enables 4-thread two-sensor mode. |
| `capture_<id>.csv` | `output/<input_name>/` (or `output/`) | Header `sample_index,value` in base mode, or `sample_index,sensor,value` (`temperature` before `vibrations` on equal indices) in two-sensor mode. |
| `events.csv` | `output/<input_name>/` (or `output/`) | Header `event,alarm_id,trigger_index,elapsed_ms`, logging `alarm`, `ready`, `write_start`, and `saved` in causal order. |

## Project Layout

```text
.
├── CMakeLists.txt
├── Machine_Event_Recorder_Design_Document.pdf
├── README.md
├── app/
│   └── main.cpp               # CLI parsing, setup, and thread lifecycle
├── include/                   # Public headers (Types, ConfigLoader, monitors, workers)
├── src/                       # Implementations compiled into recorder_core
├── tests/                     # Read-only Scenario A, B, C, two-sensor, and custom input fixtures
│   ├── scenario_a/
│   ├── scenario_b/
│   ├── scenario_c/
│   ├── scenario_temp_full/
│   └── scenario_temp_short/
└──  output/                    # Generated runtime outputs (git-ignored)
```

See [Machine_Event_Recorder_Travaglini_Luca.pdf](Machine_Event_Recorder_Travaglini_Luca.pdf) for architecture details, synchronization, test results, and AI tools usage.
