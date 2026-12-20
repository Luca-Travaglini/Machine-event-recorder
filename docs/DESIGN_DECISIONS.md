# DESIGN_DECISIONS.md — Machine Event Recorder (ESP 2026–27)

This document records the approved architectural and implementation decisions for the *Machine Event Recorder* project, complementing `PROJECT_CONTEXT.md` and `assignment_ESP_2026.pdf`.

## 1. Scope & Incremental Roadmap
- **Phase A (Base Version — 3 Worker Threads):** Implement and verify the complete 3-thread architecture (`Sampler`, `Detector`, `Writer`) across Scenarios A, B, and C before touching the optional extension.
  - **Step 1 — Publish and detect:** `Types`, `ConfigLoader`, `CircularBuffer`, `Sampler`, initial `Detector` (rising-edge detection + clean end-of-input shutdown), `CMakeLists.txt`, and unit tests for `CircularBuffer`.
  - **Step 2 — Complete and save:** `CaptureQueue`, `EventLogger`, `Writer`, full `Detector` window capture/finalization, and unit tests for `CaptureQueue`.
  - **Step 3 — Verify overlapping windows & Scenarios A, B, C:** End-to-end test fixtures in `tests/scenarios/scenario_{a,b,c}/`, verification against assignment tables, clean `-Wall -Wextra -Wpedantic` Linux C++17 build, and `README.md`.
- **Phase B (Optional Extension — Step 4, ONLY after Phase A is verified):** Extend cleanly to 4 threads with `temperature.csv` (reusing `Sampler` and `CircularBuffer`).

## 2. Approved Library Gaps (from `PROJECT_CONTEXT.md` §4)
1. **Gap 1 (`<fstream>`):** Approved (`std::ifstream`, `std::ofstream`).
2. **Gap 2 (`<chrono>`):** Approved (`std::chrono::steady_clock::now()`, `time_point`, `duration_cast<milliseconds>`, `std::this_thread::sleep_until`).
3. **Gap 3 (`std::getline` + `std::istringstream`):** Approved — minimal parsing (relying on the assignment's valid-format guarantee, checking file open and basic parameter validity via `bool` returns, **zero `try`/`catch` exceptions**).
4. **Gap 4 (`<filesystem>`):** Approved — use `std::filesystem` with `std::error_code` (no exceptions) at startup in `main()` to create `<base_dir>/output/` if missing and remove any existing files inside it before launching threads.

## 3. Core Architecture & Coding Choices
- **STRICTLY NO LAMBDAS:** Never use lambda expressions anywhere (threads, `condition_variable::wait`, STL algorithms, or tests).
- **Worker Thread Style (Functor Classes):** `Sampler`, `Detector`, and `Writer` are separate OOP classes (`include/*.h` + `src/*.cpp`) exposing `void operator()()` and breaking internal logic into small private helper methods.
  - Shared monitors/config are stored as reference members initialized in the constructor.
  - Non-copyable objects (`std::ifstream`, `std::ofstream`) are created as local variables inside `operator()()`, never as functor members.
  - Launch threads with brace initialization (`std::thread t{Sampler{...}};`) to avoid the Most Vexing Parse, and `join()` all workers in `main()`.
- **CLI Base Directory:** Default to current directory (`.`), with an optional base directory passed via `argv[1]` (`int main(int argc, char* argv[])`). Output is always generated inside `<base_dir>/output/`.
- **Types (`include/Types.h`):**
  - Minimal base structs: `Sample { int sample_index; double value; }`, `Capture { int alarm_id; int trigger_index; std::vector<Sample> samples; }`, `Config`, and `enum class EventType { alarm, ready, write_start, saved };`.
  - **Hybrid Integer Policy:** Use `int` for domain values (`sample_index`, `pre_samples`, `post_samples`, `alarm_id`, `sample_ms`, `write_ms`) to avoid unsigned underflow on `k - P`; use `std::size_t` for internal `CircularBuffer` vector indexing (`capacity_`, `head_`, `tail_`, `count_`).
- **`CircularBuffer` (Bounded Monitor):**
  - Classic bounded ring buffer (`std::vector<Sample>`, capacity `P + Q + 1`), using **`head_`** (consumer index) and **`tail_`** (producer index), `count_`, `done_`, `mutex_`, `not_full_`, `not_empty_`.
  - Explicit `while` loops for waits (never `if`, never lambdas); `set_done()` sets `done_ = true` and calls `notify_all()`.
  - `Detector` consumes each sample once in ascending order, keeps a local history of the last `P` samples for pre-trigger, and updates all active open windows in a `std::vector`.
- **`CaptureQueue` (Unbounded FIFO Monitor):**
  - `std::queue<Capture>`, `mutex_`, `not_empty_`, `done_`.
  - `try_pop(Capture& out)` waits with `while (queue_.empty() && !done_)`, then atomically reads `front()` and calls `pop()` inside the same lock before returning `true`; returns `false` only when `queue_.empty() && done_`.
- **`EventLogger` (Synchronized CSV Monitor):**
  - Owns `std::mutex` + `std::lock_guard<std::mutex>`, accepts `EventType`, writes `<base_dir>/output/events.csv` header at startup and rows `event,alarm_id,trigger_index,elapsed_ms` using `steady_clock`.
- **`Writer` Sequence (Order A):**
  - `log(EventType::write_start)` -> *(outside all locks)* `sleep_for(write_ms)` -> *(outside all locks)* write `<base_dir>/output/capture_<id>.csv` -> `log(EventType::saved)`.

## 4. Directory Layout, Build System & Testing
- **Pitchfork Layout (zero `external/` folder):**
  - `app/main.cpp` (entry point only)
  - `include/*.h` (`Types.h`, `ConfigLoader.h`, `CircularBuffer.h`, `CaptureQueue.h`, `EventLogger.h`, `Sampler.h`, `Detector.h`, `Writer.h`)
  - `src/*.cpp` (compiled into a reusable CMake static library `recorder_core`)
  - `tests/unit/` (pure C++ unit tests using `test_support.h` `check(...)` helper, registered with CTest — no Unity/external frameworks)
  - `tests/scenarios/scenario_{a,b,c}/` (`config.txt` + `vibrations.csv`)
  - `docs/` (`DESIGN_DECISIONS.md`, `AI_USAGE.md`, final report)
  - `build/` (out-of-source CMake build directory, excluded from Git)
- **Build System:** `CMakeLists.txt` targeting C++17 (`CMAKE_CXX_STANDARD 17`, `CMAKE_CXX_STANDARD_REQUIRED ON`, `CMAKE_CXX_EXTENSIONS OFF`), `-Wall -Wextra -Wpedantic`, `find_package(Threads REQUIRED)`, `enable_testing()`.