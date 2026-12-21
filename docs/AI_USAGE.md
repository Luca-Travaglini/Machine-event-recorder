# AI Tools Usage

During this project I used **Gemini (Web)** and **Google Antigravity IDE** as support tools for design discussion, incremental code drafting, and testing. Every architectural decision and constraint was defined by me beforehand, and I reviewed and tested all generated code step by step.

## Planning & Setup
Before writing any code, I used Gemini to compare a few design options for the recorder (such as free functions vs. functor classes for `std::thread`, how to structure the circular buffer, and how to organize the project with CMake). I chose the final architecture myself—keeping the implementation aligned with the C++ concepts covered in class, avoiding lambdas and exceptions, and organizing the work into the three development steps suggested by the assignment.

## Step 1 — Publish and Detect
I asked Antigravity IDE to draft an implementation plan for Step 1 only, based on the design choices I had already set. Before letting it generate code, I reviewed the plan and adjusted a few details (for example, keeping the member declaration order in `CircularBuffer` consistent with our course notes). The tool then helped me write the initial project structure (`CMakeLists.txt`, `ConfigLoader`, `CircularBuffer`, `Sampler`, the initial `Detector`, and unit tests for the buffer). During my review of the generated files, I had `ConfigLoader` simplified because the first version was overly verbose (removing unnecessary parsing helpers and simplifying the `output/` cleanup), and checked that no lambdas or extra constructs were introduced. Finally, I verified that the project compiled cleanly and ran both the unit tests and a few manual inputs to confirm rising-edge detection and clean shutdown.

## Step 2 — Complete and Save
I asked Antigravity IDE to draft an implementation plan for Step 2 only (`CaptureQueue`, `EventLogger`, the full `Detector`, `Writer`, `main.cpp`, and unit tests). After reviewing the plan, I had the tool implement Step 2 while keeping the code concise and free of lambdas or exceptions. During review, I checked the new monitor and worker files (`CaptureQueue`, `EventLogger`, `Writer`, and `Detector`) to make sure I understood key details such as `mutable` mutexes, monotonic timestamp logging with flushing, `write_capture` using a local stream, and the handling of overlapping captures and pre-trigger history. After accepting the edits, I compiled the project and ran the unit tests and smoke checks to verify the full three-thread pipeline and clean shutdown.

## Step 3 — Verification Scenarios (A, B, C)
*(To be filled after Step 3)*