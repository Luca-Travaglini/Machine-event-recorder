# AI Tools Usage Log — Machine Event Recorder (ESP 2026–27)

Running log of AI assistance used during design, implementation, and verification, to be summarized in the final report (Assignment §5.1).

## Tools Used
- **Gemini (Web):** Architectural brainstorming, design trade-off analysis, project layout, and planning review.
- **Google Antigravity IDE (Gemini 4 Neon / Carbon):** Workspace analysis of C++ lecture materials (`PROJECT_CONTEXT.md`), step-by-step planning (`/plan`), and incremental C++17 implementation under strict constraints.

## Phase 0 — Context Extraction & Architecture Planning
- **What AI was used for:**
  - Extracting a verified baseline of C++ constructs taught in the course (`PROJECT_CONTEXT.md`) to keep the codebase aligned with course style and avoid forbidden constructs (e.g., C++ lambdas).
  - Evaluating design alternatives (free functions vs. functor classes for `std::thread`, bounded ring buffer with `head_`/`tail_` + `done_` vs. retention cursors, `int` vs. `std::size_t` for window indices, Pitchfork layout with CMake, automated `output/` cleanup via `<filesystem>` + `std::error_code`).
- **How I reviewed and adapted it:**
  - Reviewed and approved each design choice individually (recorded in `docs/DESIGN_DECISIONS.md`), chose functor classes with `head_`/`tail_` naming and Order A for `Writer`, rejected external C test frameworks (Unity) in favor of pure C++ unit tests with CMake/CTest, and enforced the zero-lambda rule.

## Step 1 — Publish and Detect
- **Parts assisted:** *(fill after Step 1)*
- **Verification & adaptations:** *(how you reviewed the code, what you modified, and CTest/manual test results)*

## Step 2 — Complete and Save
- **Parts assisted:** *(fill after Step 2)*
- **Verification & adaptations:** *(fill after Step 2)*

## Step 3 — Verification Scenarios (A, B, C)
- **Parts assisted:** *(fill after Step 3)*
- **Verification & adaptations:** *(fill after Step 3)*

## Step 4 — Optional Extension (Two Sensors)
- **Parts assisted:** *(fill if implemented)*
- **Verification & adaptations:** *(fill if implemented)*