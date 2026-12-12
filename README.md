# Articulus Software Engineer (C++) Assignment

- **Candidate:** Roshini P.
- **Role:** Software Engineer (C++) — Articulus
- **Language & API:** C++17, OpenGL, GLUT / FreeGLUT

## Overview

This submission implements two independent interactive OpenGL/GLUT applications sharing a common grid, coordinate mapping, and geometry foundation:

1. **Problem 1 — Circle Rasterization (`Problem1_CircleRasterization`)**
   - Displays a centered 20 × 20 grid of 400 gray points.
   - Allows freehand circle drawing from an exact (un-snapped) mouse-down center with live drag preview.
   - Highlights representative grid points around the circumference in blue using angular-sector minimum-radial-error selection.
   - Renders the original circle (thick blue) along with inner and outer bounding circles (thin red).

2. **Problem 2 — Best-Fit Circle (`Problem2_BestFitCircle`) + Optional Best-Fit Ellipse**
   - Displays the same 20 × 20 grid of 400 gray points.
   - Supports clicking to toggle individual grid points between gray and blue within a strict selection threshold.
   - Press `G` to compute and display the algebraic least-squares best-fit circle (solved via normal equations and Gaussian elimination with partial pivoting) with numerical degeneracy validation.
   - Press `E` *(optional extra credit)* to compute and render a constrained least-squares best-fit ellipse.
   - Press `C` to reset the grid and clear fitted geometry.

---

## Project Structure

```text
Articulus_Cpp_Assignment/
├── Articulus_Cpp_Assignment.sln
├── Makefile
├── README.md
├── Common/
│   ├── Canvas.h / Canvas.cpp
│   ├── CoordinateMapper.h / CoordinateMapper.cpp
│   ├── GeometryUtils.h / GeometryUtils.cpp
│   └── GridModel.h / GridModel.cpp
├── Problem1_CircleRasterization/
│   ├── Problem1_CircleRasterization.vcxproj (.filters)
│   ├── CircleRasterizer.h / CircleRasterizer.cpp
│   ├── MyCanvas.h / MyCanvas.cpp
│   └── main.cpp
├── Problem2_BestFitCircle/
│   ├── Problem2_BestFitCircle.vcxproj (.filters)
│   ├── CircleFitter.h / CircleFitter.cpp
│   ├── EllipseFitter.h / EllipseFitter.cpp
│   ├── MyCanvas.h / MyCanvas.cpp
│   └── main.cpp
├── Tests/
│   └── UnitTests.cpp
├── Documentation/
│   ├── PROJECT_ANALYSIS.md
│   ├── Algorithm_Explanation.md
│   └── Testing_Report.md
└── Screenshots/
```

---

## Development Environment & Dependencies

- **Operating System:** Windows 11 / Windows 10
- **Verified Build Toolchain:** MSYS2 UCRT64 (`g++` 16.2.0, `mingw32-make` 4.4.1) with `mingw-w64-ucrt-x86_64-freeglut` 3.8.0 (`GL/glut.h`, `libfreeglut`, `opengl32`, `glu32`).
- **Visual Studio Solution:** Visual Studio 2022 (`v143` toolset, C++17) solution and `.vcxproj` files are included for `Win32` (`glut32.lib`) and `x64` (`freeglut.lib`). Place GLUT headers/libraries in `External/glut/include/GL/glut.h` and `External/glut/lib/Win32/glut32.lib` (or `x64/freeglut.lib`), and copy `glut32.dll` / `freeglut.dll` beside the built executable if required.

---

## Build Instructions

### Option A: MSYS2 UCRT64 (`g++` + FreeGLUT) — Verified Locally

From `Articulus_Cpp_Assignment/` in PowerShell (with `C:\msys64\ucrt64\bin` on `PATH`):

```powershell
$env:PATH = "C:\msys64\ucrt64\bin;" + $env:PATH
mingw32-make clean
mingw32-make all
mingw32-make test
```

### Option B: Visual Studio 2022

1. Place `GL/glut.h` under `External/glut/include/GL/` and `glut32.lib` under `External/glut/lib/Win32/` (or `freeglut.lib` under `External/glut/lib/x64/`).
2. Open `Articulus_Cpp_Assignment.sln` in Visual Studio 2022.
3. Select `Release | Win32` (or `Debug | Win32`).
4. Build `Problem1_CircleRasterization` and `Problem2_BestFitCircle` independently.
5. Ensure `glut32.dll` (or `freeglut.dll`) is in `PATH` or next to the output `.exe`.

---

## Run Instructions & Controls

### Problem 1: Circle Rasterization

Run `build\Problem1_CircleRasterization.exe`:

| Input | Action |
|---|---|
| **Left Mouse Press & Drag** | Sets exact un-snapped circle center at mouse-down, clears any previous result, and previews radius continuously in thick blue. |
| **Left Mouse Release** | Finalizes radius, highlights rasterized grid points in blue, and draws inner/outer circles in thin red. |
| **`C` / `c`** | Clears the grid and circles back to initial gray state. |
| **`F12`** | Saves an OpenGL framebuffer screenshot (`screenshot.bmp` or `ARTICULUS_SCREENSHOT_PATH`). |
| **`Esc`** | Exits the application. |

### Problem 2: Best-Fit Circle (and Optional Ellipse)

Run `build\Problem2_BestFitCircle.exe`:

| Input | Action |
|---|---|
| **Left Mouse Click** | Toggles the nearest grid point (within selection threshold) between gray and blue. |
| **`G` / `g`** | Computes and renders the least-squares best-fit circle (red) while keeping selected blue points visible. Displays error messages for invalid/degenerate input. |
| **`E` / `e`** | *(Optional extra credit)* Computes and renders the constrained least-squares best-fit ellipse (green). |
| **`C` / `c`** | Resets all 400 grid points to gray and removes any fitted curve. |
| **`F12`** | Saves an OpenGL framebuffer screenshot. |
| **`Esc`** | Exits the application. |

---

## Algorithms Used

- **Problem 1:** Angular-sector minimum-radial-error selection (`CircleRasterizer`) with adaptive sector count proportional to circumference-to-grid-spacing ratio, radial tolerance `0.55 * gridSpacing`, and exact min/max distance computation for inner and outer circles.
- **Problem 2 (Circle):** Centroid-shifted algebraic least-squares circle fitting (`CircleFitter`) constructing 3 × 3 normal equations solved via Gaussian elimination with scale-aware partial pivoting, paired with covariance-eigenvalue collinearity detection and post-solve radius/stability validation.
- **Problem 2 (Extra Credit Ellipse):** Halir–Flusser / Fitzgibbon constrained direct least-squares conic fitting (`EllipseFitter`) enforcing $4AC - B^2 > 0$, extracting center, major/minor semi-axes, and rotation angle.

---

## Known Limitations

- **Visual Studio IDE Build Not Executed Locally:** Visual Studio 2022 Build Tools installation failed locally with exit code `1602` (requires administrator elevation), so `.sln`/`.vcxproj` files were authored cleanly without machine-specific paths and the codebase was compiled, unit-tested, and visually verified via MSYS2 `g++` 16.2.0 + FreeGLUT 3.8.0.
- **Algebraic vs. Geometric Least Squares:** `CircleFitter` uses algebraic least squares ($x^2 + y^2 + Ax + By + C = 0$), which matches the assignment specification directly; for partial noisy arcs, algebraic fit differs slightly from iterative geometric (orthogonal distance) fitting.
