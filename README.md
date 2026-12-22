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

### 1. Build (once)

Requires Linux, CMake 3.16+, and a C++17 compiler (`g++`).

```bash
cmake -S . -B build && cmake --build build
```

### 2. Run Built-In Scenarios (`make`)

```bash
make -C build scenario_a   # Overlapping windows with slow writer
make -C build scenario_b   # Start-of-signal and EOF truncation
make -C build scenario_c   # No alarms (header-only events.csv)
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
| `capture_<id>.csv` | `output/<input_name>/` (or `output/`) | Header `sample_index,value`, one file per alarm (`id` starting at `1`) in ascending index order. |
| `events.csv` | `output/<input_name>/` (or `output/`) | Header `event,alarm_id,trigger_index,elapsed_ms`, logging `alarm`, `ready`, `write_start`, and `saved` in causal order. |

## Project Layout

```text
.
├── CMakeLists.txt
├── README.md
├── app/
│   └── main.cpp               # CLI parsing, setup, and thread lifecycle
├── include/                   # Public headers (Types, ConfigLoader, monitors, workers)
├── src/                       # Implementations compiled into recorder_core
├── tests/                     # Read-only Scenario A, B, C and custom input fixtures
│   ├── scenario_a/
│   ├── scenario_b/
│   └── scenario_c/
├── output/                    # Generated runtime outputs (git-ignored)
└── docs/                      # Architecture decisions and AI usage log
```

See [docs/DESIGN_DECISIONS.md](docs/DESIGN_DECISIONS.md) for concurrency invariants and design trade-offs.
