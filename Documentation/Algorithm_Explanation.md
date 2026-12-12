# Algorithm Explanation — Articulus C++ Assignment

## 1. Shared Foundation: Grid Generation & Coordinate Mapping

### 1.1 Logical 20 × 20 Grid (`GridModel`)
- `GridModel` generates exactly `20 × 20 = 400` `GridPoint` structs indexed by `(row, col)` where `row` runs bottom-to-top (`0..19`) and `col` runs left-to-right (`0..19`).
- Each `GridPoint` stores `row`, `col`, OpenGL canvas coordinates `(x, y)`, and a boolean `selected` state.
- `GridModel` is the single source of truth for grid positions and selection states; neither `MyCanvas`, `CircleRasterizer`, nor `CircleFitter` duplicates grid storage.

### 1.2 Coordinate Mapping & Resizing (`CoordinateMapper`)
- GLUT reports mouse events `(mouseX, mouseY)` in **top-left** window coordinates, whereas `Canvas::onReshape()` sets `gluOrtho2D(0, width, 0, height)` with origin at the **bottom-left**.
- Conversion:
  $$\text{canvasX} = \text{mouseX}, \qquad \text{canvasY} = \text{windowHeight} - \text{mouseY}$$
- To keep horizontal and vertical intervals identical and centered with clean margins:
  $$s = \min\!\left(\frac{W - 2m}{19},\; \frac{H - 2m}{19}\right)$$
  $$\text{originX} = \frac{W - 19s}{2}, \qquad \text{originY} = \frac{H - 19s}{2}$$
  where $m = \min(80,\; 0.15 \cdot \min(W, H))$.
- Nearest-point picking uses Euclidean distance against threshold `0.40 * s`, ensuring adjacent selection zones never overlap and clicks far outside the grid return `-1`.

---

## 2. Problem 1: Circle Rasterization (`CircleRasterizer`)

### 2.1 Freehand Radius Calculation
- On left mouse-down, `(centerX_, centerY_)` is captured directly in canvas coordinates **without snapping to a grid point**.
- During drag (`glutMotionFunc` → `onMouseMotion`), the radius is updated continuously in floating point:
  $$r = \sqrt{(x_2 - x_1)^2 + (y_2 - y_1)^2}$$

### 2.2 Angular-Sector Rasterization Strategy
A naive radial-error threshold $|d - r| \le \tau$ can select multiple points radially stacked along the same angle (a thick double band). To obtain a uniform, single-point-wide representation around the circumference:

1. **Radial Error & Tolerance:**
   For each grid point $(p_x, p_y)$:
   $$d = \sqrt{(p_x - c_x)^2 + (p_y - c_y)^2}, \qquad e = |d - r|$$
   Only points with $e \le \tau$ are considered, where $\tau = 0.55 \cdot s$ ($s$ = grid spacing). On a square lattice of spacing $s$, half-cell diagonal offset is $\approx 0.707 s$, and $0.55 s$ cleanly captures one layer of grid points along both cardinal and diagonal arcs without selecting interior points.
2. **Adaptive Angular Sectors:**
   The interval $[0, 2\pi)$ is partitioned into $K$ sectors:
   $$K = \text{clamp}\!\left(\operatorname{round}\!\left(\frac{2\pi r}{0.75\,s}\right),\; 24,\; 120\right)$$
   Each candidate point's angle $\theta = \operatorname{atan2}(p_y - c_y, p_x - c_x) \bmod 2\pi$ maps it to a unique sector $k \in [0, K - 1]$.
3. **Minimum Radial Error Selection:**
   Within each sector $k$, only the single grid point with the smallest radial error $e$ is retained. Because every grid point maps to at most one sector, duplicate selections cannot occur (also guarded by a visited set).
4. **Edge Cases:**
   - Zero-radius clicks ($r \le 10^{-3}$) return an empty result safely.
   - Tiny circles falling entirely between grid points with no point within $\tau$ return an empty selection safely without computing min/max radii.

### 2.3 Inner and Outer Circles
Given the set of selected representative grid points $S$ and the original un-snapped center $(c_x, c_y)$:
$$R_{\text{inner}} = \min_{p \in S} \|p - c\|_2, \qquad R_{\text{outer}} = \max_{p \in S} \|p - c\|_2$$
If $S = \emptyset$, inner/outer circles are disabled (`hasInnerOuter = false`). This directly bounds the discrete approximation error band of the rasterized grid points around the original circle.

---

## 3. Problem 2: Best-Fit Circle (`CircleFitter`)

### 3.1 Algebraic Least-Squares Derivation
Starting from the circle equation:
$$(x - a)^2 + (y - b)^2 = r^2$$
Expanding and grouping terms:
$$x^2 + y^2 - 2ax - 2by + (a^2 + b^2 - r^2) = 0$$
Letting $A = -2a$, $B = -2b$, $C = a^2 + b^2 - r^2$:
$$x^2 + y^2 + Ax + By + C = 0 \implies Ax + By + C = -(x^2 + y^2)$$

To improve numerical conditioning on pixel-scale coordinates ($100\text{–}700$), points are first translated to their centroid $(\bar{x}, \bar{y})$:
$$u_i = x_i - \bar{x}, \qquad v_i = y_i - \bar{y}$$
Because translation is exact, minimizing $\sum_i (u_i^2 + v_i^2 + A' u_i + B' v_i + C')^2$ yields the exact same optimal circle shifted by $(\bar{x}, \bar{y})$.

### 3.2 Normal Equations & Gaussian Elimination with Partial Pivoting
Setting the gradient of the sum of squared algebraic residuals to zero produces the 3 × 3 normal-equation system $M^T M \mathbf{p} = M^T \mathbf{d}$:
$$\begin{bmatrix}
\sum u_i^2 & \sum u_i v_i & \sum u_i \\
\sum u_i v_i & \sum v_i^2 & \sum v_i \\
\sum u_i & \sum v_i & N
\end{bmatrix}
\begin{bmatrix} A' \\ B' \\ C' \end{bmatrix}
=
\begin{bmatrix}
-\sum u_i(u_i^2 + v_i^2) \\
-\sum v_i(u_i^2 + v_i^2) \\
-\sum (u_i^2 + v_i^2)
\end{bmatrix}$$

This 3 × 3 system is solved in double precision using **Gaussian elimination with partial pivoting**:
- At each column $k$, the pivot row $p \ge k$ maximizing $|M_{p,k}|$ is swapped into row $k$ to minimize round-off amplification.
- Scale-aware pivot tolerance compares $|M_{k,k}|$ against $10^{-9} \cdot \max_{r,c} |M_{r,c}|$.

Circle parameters are recovered as:
$$a = \bar{x} - \frac{A'}{2}, \qquad b = \bar{y} - \frac{B'}{2}, \qquad r = \sqrt{\frac{A'^2 + B'^2}{4} - C'}$$

### 3.3 Numerical Validation
Before returning success, `CircleFitter` verifies:
1. **Deduplication & Minimum Count:** Duplicate points within $10^{-6}$ are removed; fewer than 3 distinct points are rejected.
2. **Collinearity & Near-Collinearity:** Eigenvalues $\lambda_1 \ge \lambda_2$ of the 2 × 2 centered scatter matrix $\begin{bmatrix} \sum u^2 & \sum uv \\ \sum uv & \sum v^2 \end{bmatrix}$ are evaluated. If $\lambda_2 / \lambda_1 < 10^{-6}$, points lie essentially on a line and the fit is rejected.
3. **Solver & Parameter Validity:** Non-finite entries, near-zero pivots, $r^2 \le 10^{-9}$, or radius explosion ($r > 100 \cdot \text{boundingSpan}$) are rejected cleanly with descriptive error messages.

---

## 4. Optional Extra Credit: Best-Fit Ellipse (`EllipseFitter`)

For general conic $Ax^2 + Bxy + Cy^2 + Dx + Ey + F = 0$, `EllipseFitter` implements the **Halíř–Flusser / Fitzgibbon** direct constrained least-squares formulation:
1. Points are centroid-centered and RMS-normalized ($u_i = (x_i - \bar{x})/s$, $v_i = (y_i - \bar{y})/s$) with collinearity and minimum count ($N \ge 5$ distinct points) checks.
2. The quadratic constraint $4AC - B^2 > 0$ enforces an ellipse (never a hyperbola or parabola).
3. Using the Schur complement $M = S_1 - S_2 S_3^{-1} S_2^T$, the generalized eigenproblem reduces to the 3 × 3 matrix $T = C_1^{-1} M$, whose real eigenvalues are found analytically via the cubic characteristic equation and whose eigenvector satisfying $4AC - B^2 > 0$ yields $(A, B, C)$ and $(D, E, F) = -S_3^{-1} S_2^T (A, B, C)^T$.
4. Center $(u_c, v_c)$, value at center $F_{\text{center}}$, semi-axes $(a, b)$, and major-axis rotation angle $\alpha$ are extracted and validated ($-F_{\text{center}} > 0$, finite axes, bounded axis-to-span ratio).
5. `MyCanvas` samples 160 parametric points on the rotated ellipse and renders it via `drawLineLoop`.
