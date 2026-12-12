# Project Analysis — Articulus C++ OpenGL/GLUT Assignment

## 1. Initial Workspace Inspection

When inspecting the project workspace directory, no starter files (`main.cpp`, `Canvas.h`, `Canvas.cpp`, `MyCanvas.h`, `MyCanvas.cpp`, `glut.h`, `.sln`, or `.vcxproj`) were present. As instructed after confirming the empty directory, the base OpenGL/GLUT `Canvas` framework and both applications are built cleanly from scratch in a modular layout that mirrors the intended starter architecture.

## 2. Environment and Dependency Findings

- **Compiler / Toolchain:** No pre-installed Visual Studio, MSBuild, Windows SDK, or MinGW compiler was found on the machine initially.
  - Visual Studio 2022 Build Tools (`winget`) failed with exit code `1602` because administrator elevation was not granted.
  - **Installed local toolchain:** MSYS2 (`C:\msys64`) with `mingw-w64-ucrt-x86_64-gcc` (`g++ 16.2.0`), `mingw-w64-ucrt-x86_64-freeglut` (`3.8.0`), and `mingw-w64-ucrt-x86_64-make` (`4.4.1`).
- **OpenGL / GLUT Headers & Libraries:**
  - `GL/glut.h`, `GL/freeglut.h`, `GL/gl.h`, `GL/glu.h` in `C:\msys64\ucrt64\include\GL\`.
  - Import/static libraries `libfreeglut.dll.a`, `libfreeglut.a`, plus runtime DLL `libfreeglut.dll`, linked alongside `-lopengl32 -lglu32`.
- **Visual Studio Deliverables:** Visual Studio 2022 (toolset `v143`, Win32) `.sln` and `.vcxproj` project files are also generated for both applications so the solution can be opened and built directly in Visual Studio on a Windows machine with `glut.h` / `glut32.lib` / `glut32.dll` (or FreeGLUT).

## 3. Base Framework Architecture (`Common/Canvas.h`, `Common/Canvas.cpp`)

To mirror the standard starter design without code duplication across Problem 1 and Problem 2:

1. **GLUT & Window Management (`Canvas`)**
   - Encapsulates `glutInit`, `glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA)`, `glutInitWindowSize`, and `glutCreateWindow`.
   - Uses a static `activeInstance_` pointer so C-style GLUT callbacks forward cleanly into virtual C++ member functions (`onDisplay`, `onReshape`, `onMouseButton`, `onMouseMotion`, `onKeyboard`).
2. **Coordinate System**
   - `onReshape(width, height)` updates `glViewport(0, 0, width, height)` and configures a 2D orthographic projection via `gluOrtho2D(0.0, width, 0.0, height)`.
   - OpenGL origin `(0, 0)` is at the **bottom-left**, while GLUT mouse coordinates report `(x, y)` from the **top-left**. `CoordinateMapper` converts between screen pixels and OpenGL canvas coordinates (`canvasY = windowHeight - mouseY`).
3. **Drawing Helpers**
   - `clearCanvas(r, g, b)` clears the color buffer.
   - `swapBuffers()` swaps front/back buffers via `glutSwapBuffers()`.
   - `drawPoint(x, y, size, r, g, b)` renders a smooth/crisp point using `glPointSize` and `GL_POINTS`, then restores default point size.
   - `drawCircle(cx, cy, radius, r, g, b, lineWidth, segments)` renders a circle using `GL_LINE_LOOP`, restoring `glLineWidth(1.0f)` afterward.
   - `drawText(...)` renders concise status/error prompts on the canvas using GLUT bitmap fonts (`GLUT_BITMAP_HELVETICA_12` / `GLUT_BITMAP_HELVETICA_18`) for interactive user feedback.
4. **Input Callbacks**
   - Registers `glutDisplayFunc`, `glutReshapeFunc`, `glutMouseFunc`, `glutMotionFunc` (essential for Problem 1 mouse-drag radius updates), and `glutKeyboardFunc`.

## 4. Planned Module Breakdown

- `Common/`: `Canvas`, `GridModel` (20x20 = 400 points), `CoordinateMapper` (mouse-to-OpenGL mapping and centered grid layout), `GeometryUtils` (Euclidean distance, tolerances, numeric checks).
- `Problem1_CircleRasterization/`: `MyCanvas`, `CircleRasterizer` (angular-sector radial error rasterizer + inner/outer radius computation), `main.cpp`.
- `Problem2_BestFitCircle/`: `MyCanvas`, `CircleFitter` (algebraic least-squares normal equations + Gaussian elimination with partial pivoting + numerical stability validation), `main.cpp`.
