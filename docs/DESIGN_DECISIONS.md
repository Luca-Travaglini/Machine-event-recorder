# Design Decisions — Machine Event Recorder

This document summarizes the key architectural, concurrency, and tooling decisions made for the **Machine Event Recorder** (ESP 2026–27).

## 1. Development Roadmap

The project is structured in two phases so the core 3-thread architecture is fully verified before adding any optional extensions:

| Phase / Step | Scope |
| :--- | :--- |
| **Phase A — Step 1** | Pitchfork layout, CMake setup, `Types`, `ConfigLoader`, bounded `CircularBuffer`, `Sampler`, and initial rising-edge `Detector`. |
| **Phase A — Step 2** | `CaptureQueue`, `EventLogger`, full overlapping-window `Detector`, `Writer`, and 3-thread `app/main.cpp`. |
| **Phase A — Step 3** | Separated `<input_dir> [output_dir]` CLI, read-only Scenario A/B/C fixtures, CMake/Make scenario targets (`output/scenario_{a,b,c}`), and documentation. |
| **Phase B — Step 4** | *(Optional, after Phase A)* Four-thread extension adding `temperature.csv` by reusing `Sampler` and `CircularBuffer`. |

## 2. Language Baseline & Approved Standard Library Additions

Code strictly targets portable Linux **C++17** (`-Wall -Wextra -Wpedantic`, zero warnings) and stays aligned with the course baseline. Only minimal standard-library facilities required by the specification were added:

| Addition | Purpose |
| :--- | :--- |
| `<fstream>` (`std::ifstream`, `std::ofstream`) | Incremental CSV reading and capture/event file writing. |
| `<chrono>` (`steady_clock`, `duration_cast`, `sleep_until`) | Drift-free periodic sample replay and monotonic millisecond event timestamps. |
| `std::getline` + `std::istringstream` | Clean line-based `config.txt` and CSV parsing without throwing exceptions. |
| `<filesystem>` with `std::error_code` | Non-throwing creation and cleanup of `<output_dir>` before launching threads. |
| `<deque>` (`std::deque<Sample>`) | Constant-time `push_back`/`pop_front` rolling pre-trigger history inside `Detector`. |

## 3. Coding Style & Concurrency Constraints

| Decision | Rationale |
| :--- | :--- |
| **Zero C++ lambdas** | Enforces course coding style everywhere (`app/`, `include/`, `src/`). Threads use functor classes and condition variables use explicit `while` loops. |
| **Zero exceptions (`try`/`catch`/`throw`)** | Keeps error handling simple and uniform via `bool` return values, `std::error_code`, and `std::cerr` diagnostics. |
| **Functor worker classes (`Sampler`, `Detector`, `Writer`)** | Encapsulates thread state and helper methods cleanly in OOP classes exposing `void operator()()`. Launched with brace initialization (`std::thread t{Worker{...}};`) to prevent the Most Vexing Parse. |
| **Local file streams inside worker methods** | Keeps worker functors copyable for `std::thread` construction (non-copyable `std::ifstream`/`std::ofstream` objects are never stored as functor members). |
| **Hybrid integer policy** | Uses `int` for domain quantities (`sample_index`, `pre_samples`, `post_samples`, `alarm_id`, `sample_ms`, `write_ms`) to avoid unsigned underflow on `k - P`, and `std::size_t` for internal buffer/container indexing. |
| **Monitor lifetime & clean joins** | `EventLogger`, `CircularBuffer`, and `CaptureQueue` are constructed in `main()` before spawning threads, and all three threads are joined before `main()` exits (no `detach()`). |

## 4. Synchronization & Data-Flow Design

| Component | Decision | Rationale |
| :--- | :--- | :--- |
| **`CircularBuffer`** | Fixed-size `std::vector<Sample>` of capacity `P + Q + 1`, with `capacity_` declared before `buffer_`, `head_` (consumer), `tail_` (producer), `count_`, `done_`, `mutex_`, `not_full_`, and `not_empty_`. | Matches course member-ordering convention (zero `-Wreorder` warnings), prevents premature overwrites via blocking `while` waits, and drains cleanly when `set_done()` calls `notify_all()`. |
| **`Detector`** | Consumes each sample once, maintains a rolling `std::deque<Sample>` of size `P` and a `std::vector` of simultaneous `OpenCapture` windows, and logs `ready` **before** `capture_queue_.push(...)`. | Supports arbitrary overlapping alarms, immediate completion when `Q == 0`, EOF truncation flush, and guarantees `ready` always precedes `write_start` in `events.csv`. |
| **`CaptureQueue`** | Unbounded FIFO monitor wrapping `std::queue<Capture>`, `done_`, `mutex_`, and `not_empty_` (non-copyable). | Accepts completed captures immediately even when writing is slow; `try_pop` atomically copies `front()` and pops under one lock, exiting only when both empty and closed. |
| **`EventLogger`** | Non-copyable monitor owning `std::ofstream`, `start_time_`, and `std::mutex`; writes header at startup and computes `steady_clock::now()` inside the lock. | Guarantees thread-safe CSV rows, monotonic non-decreasing timestamps, and a valid header-only `events.csv` on no-alarm runs. |
| **`Writer` (Order A)** | `log(write_start)` → *(unlocked)* `sleep_for(write_ms)` → *(unlocked)* write `capture_<id>.csv` → `log(saved)`. | Keeps all slow I/O and simulated disk latency strictly outside mutexes so sampling and detection proceed concurrently. |

## 5. CLI, Directory Layout & Verification Workflow

| Decision | Rationale |
| :--- | :--- |
| **Pitchfork layout without `external/`** | Clean separation between entry point (`app/`), public APIs (`include/`), core static library (`src/` → `recorder_core`), and scenario fixtures (`tests/scenarios/`), with zero third-party dependencies. |
| **CLI `[input_dir [output_dir]]`** | Preserves the zero-argument default (`.` → `./output/`) and single-argument `<input_dir>` → `<input_dir>/output/`, while allowing an explicit `<output_dir>` so input fixtures remain read-only. |
| **CMake/Make scenario targets** | `make -C build scenario_a/b/c` and `make -C build scenarios` execute the compiled `recorder` against read-only fixtures in `tests/scenarios/` and write reproducible results to `output/scenario_{a,b,c}/` (git-ignored). |
