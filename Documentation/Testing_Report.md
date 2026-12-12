# Testing Report — Articulus C++ Assignment

- **Candidate:** Roshini P.
- **Test Environment:** Windows 11, MSYS2 UCRT64 `g++ 16.2.0`, FreeGLUT `3.8.0`, OpenGL
- **Automated Unit Suite:** `build\UnitTests.exe` (`Tests/UnitTests.cpp`)
- **Automated GUI & Framebuffer Verification:** `Problem1_CircleRasterization.exe` & `Problem2_BestFitCircle.exe` driven with Win32 mouse/keyboard messages and verified via `glReadPixels` screenshots in `Screenshots/`.

---

## 1. Shared Grid & Coordinate Foundation Tests

| Test Case | Expected Result | Actual Result | Status |
|---|---|---|---|
| Initial 400-point grid (`20 × 20`) | Exactly 400 points generated in 20 rows × 20 cols | `pts.size() == 400`, equal horizontal/vertical spacing `33.6842` at 800×800 | **Pass** |
| Centered layout with margins | Symmetric margins around the grid | `pts.front().x == 800 - pts.back().x`, `pts.front().y == 800 - pts.back().y` | **Pass** |
| Inverted Y-axis mouse mapping | Top-left `(150, 0)` maps to OpenGL `(150, 800)` | Verified `(150.0, 800.0)` within `1e-4` | **Pass** |
| Window resize recalculation | Recomputes equal spacing (`23.1579` at 1000×600) while preserving selections | Spacing updated cleanly, selected index `45` remained selected | **Pass** |
| Selection threshold guard | Far clicks & midpoints between grid cells return `-1` | Far click `(5, 5)` and midpoint returned `-1`; near click returned exact index `45` | **Pass** |

---

## 2. Problem 1: Circle Rasterization Tests

| Test Case | Expected Result | Actual Result | Status |
|---|---|---|---|
| Initial 400-point gray grid | 400 gray points displayed cleanly | Verified in `Screenshots/01_initial_grid.png` | **Pass** |
| Mouse-down center accuracy | Uses exact un-snapped mouse-down coordinate as center | Center `(405.0, 405.0)` preserved without snapping in `02_problem1_dragging.png` | **Pass** |
| Mouse-drag preview | Radius updates continuously in thick blue during drag | Thick blue preview circle (`Radius=190.0`) rendered in `02_problem1_dragging.png` | **Pass** |
| Mouse-release rasterization | Highlights representative blue points & draws thin red inner/outer circles | 36 blue points selected, `InnerR=171.6`, `OuterR=207.3` in `03_problem1_rasterized.png` | **Pass** |
| Small circle (`r = 1.5 * spacing`) | Selects non-empty valid ring without duplicates; `innerRadius <= outerRadius` | Verified in `UnitTests.cpp` | **Pass** |
| Large circle (`r = 7.0 * spacing`) | Ring-only selection (`>= 24` and `< 120` points), zero duplicates | Verified in `UnitTests.cpp` | **Pass** |
| Circle near canvas boundaries | Safely rasterizes visible arc inside grid without out-of-bounds access | Verified `(720, 720, 4*spacing)` in `UnitTests.cpp` | **Pass** |
| Inner & outer circles | Computed from min/max selected point distances to original center | `innerRadius <= outerRadius` verified for all non-empty selections | **Pass** |
| Second-circle & `C` reset | Clears previous selected points, circles, and state back to gray | Verified in GUI (`03b_problem1_cleared.png`) | **Pass** |
| Zero-radius circle | Returns empty selection and disables inner/outer circles safely | Verified `selectedIndices.empty()` & `!hasInnerOuter` in `UnitTests.cpp` | **Pass** |
| Empty selection | Small circle centered inside grid cell with no points within tolerance returns safely | Verified `selectedIndices.empty()` & `!hasInnerOuter` in `UnitTests.cpp` | **Pass** |

---

## 3. Problem 2: Best-Fit Circle Tests

| Test Case | Expected Result | Actual Result | Status |
|---|---|---|---|
| Initial 400-point gray grid | 400 gray points displayed cleanly | Verified in GUI | **Pass** |
| Point selection & deselection | Clicking toggles point gray <-> blue; selected points remain visible | Verified 10 points toggled in `04_problem2_selected_points.png` | **Pass** |
| Click outside grid threshold | Does not select random point when clicking far from grid | `findNearestPointIndex(5, 5, threshold) == -1` verified in `UnitTests.cpp` | **Pass** |
| `G` keyboard command | Fits circle to selected points and keeps selected blue points visible | Red fitted circle (`Center=(416.84, 416.84) R=168.42 RMS=0.00`) in `05_problem2_best_fit_circle.png` | **Pass** |
| `C` keyboard command | Resets all points to gray and removes fitted circle | Verified in `06_problem2_cleared_grid.png` | **Pass** |
| No selected points (`0`) | Returns failure with descriptive message | Verified in `UnitTests.cpp` | **Pass** |
| One selected point (`1`) | Reports insufficient points and keeps point visible | Verified in `UnitTests.cpp` and `06b_problem2_insufficient_error.png` | **Pass** |
| Two selected points (`2`) | Reports insufficient points | Verified in `UnitTests.cpp` | **Pass** |
| Collinear points (H, V, Diag) | Rejects fit cleanly | Verified horizontal, vertical, and diagonal collinear sets rejected in `UnitTests.cpp` | **Pass** |
| Repeated / duplicate points | Deduplicates and rejects degenerate `< 3` unique points | Verified `{(100,100)x3}` and `{(100,100),(200,200)x2}` rejected in `UnitTests.cpp` | **Pass** |
| Nearly collinear points | Detects numerical instability and rejects fit | Verified `{(100,200),(300,200),(500,200.01)}` rejected in `UnitTests.cpp` | **Pass** |
| Non-finite input (`NaN`) | Rejects invalid coordinates safely | Verified in `UnitTests.cpp` | **Pass** |
| Valid circular point sets | Accurately recovers exact center/radius (`RMS < 1e-3`) and noisy least-squares circle | Verified exact Pythagorean grid circle & noisy circle in `UnitTests.cpp` | **Pass** |
| Repeated fitting after editing | Changing selection clears stale fit and pressing `G` computes updated circle | Verified across sequential `G` / click / `C` cycles in GUI test | **Pass** |

---

## 4. Optional Extra Credit: Best-Fit Ellipse Tests

| Test Case | Expected Result | Actual Result | Status |
|---|---|---|---|
| Horizontal ellipse (`0 deg`) | Accurate center, `a=180`, `b=90`, angle `~0 deg` | Verified in `UnitTests.cpp` (`err < 1e-2`) | **Pass** |
| Vertical ellipse (`90 deg`) | Accurate center, `a=160`, `b=70`, angle `~90 deg` | Verified in `UnitTests.cpp` (`err < 1e-2`) | **Pass** |
| Rotated ellipse (`35 deg`) | Accurate center, `a=200`, `b=100`, angle `~35 deg` | Verified in `UnitTests.cpp` (`err < 1e-2`) | **Pass** |
| Nearly circular ellipse (`a=150, b=145`) | Stable recovery without hyperbolic collapse | Verified in `UnitTests.cpp` (`err < 1e-1`) | **Pass** |
| Poorly distributed / `< 5` / collinear | Safely rejects invalid input | Verified in `UnitTests.cpp` | **Pass** |
| Interactive GUI ellipse fit (`E` key) | Renders green rotated ellipse loop through 11 selected grid points | Verified in `07_problem2_best_fit_ellipse.png` (`a=179.55 b=92.90`) | **Pass** |

---

## 5. Build Environment Note

Visual Studio 2022 `.sln` and `.vcxproj` files were authored with relative paths (`v143` toolset, C++17, Win32 & x64), but MSBuild/Visual Studio compilation could not be executed on this machine because Visual Studio Build Tools installation failed with exit code `1602` (elevation unavailable). All C++ compilation (`-Wall -Wextra -Werror`), unit testing, and OpenGL GUI verification were executed with MSYS2 UCRT64 `g++ 16.2.0` + FreeGLUT `3.8.0`.
