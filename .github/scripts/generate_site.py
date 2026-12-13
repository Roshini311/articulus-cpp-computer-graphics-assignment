import html
import os
import shutil


def main():
    repo_root = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
    out_dir = os.path.join(repo_root, "_site")
    if os.path.exists(out_dir):
        shutil.rmtree(out_dir)
    os.makedirs(out_dir, exist_ok=True)

    shots_src = os.path.join(repo_root, "Screenshots")
    shots_dst = os.path.join(out_dir, "Screenshots")
    shutil.copytree(shots_src, shots_dst)

    docs_src = os.path.join(repo_root, "Documentation")
    docs_dst = os.path.join(out_dir, "Documentation")
    shutil.copytree(docs_src, docs_dst)

    repo_url = "https://github.com/Roshini311/articulus-cpp-computer-graphics-assignment"
    release_url = f"{repo_url}/releases/latest"

    gallery = [
        ("01_initial_grid.png", "Initial 20 x 20 Grid (400 Gray Points)"),
        ("02_problem1_dragging.png", "Problem 1: Live Drag Radius Preview (Thick Blue)"),
        ("03_problem1_rasterized.png", "Problem 1: Rasterized Grid Points & Inner/Outer Circles"),
        ("04_problem2_selected_points.png", "Problem 2: Interactive Point Selection (Blue)"),
        ("05_problem2_best_fit_circle.png", "Problem 2: Least-Squares Best-Fit Circle (G)"),
        ("07_problem2_best_fit_ellipse.png", "Extra Credit: Constrained Best-Fit Ellipse (E)"),
        ("06b_problem2_insufficient_error.png", "Problem 2: Degenerate / Insufficient Input Validation"),
        ("06_problem2_cleared_grid.png", "Problem 2: Cleared Grid (C)"),
    ]

    cards_html = []
    for filename, caption in gallery:
        cards_html.append(
            f"""
            <figure class="shot-card">
              <img src="Screenshots/{html.escape(filename)}" alt="{html.escape(caption)}" loading="lazy" />
              <figcaption>{html.escape(caption)}</figcaption>
            </figure>
            """
        )

    page = f"""<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="utf-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1" />
  <title>Articulus C++ Computer Graphics Assignment — Roshini P.</title>
  <style>
    :root {{
      --bg: #f6f8fb;
      --card: #ffffff;
      --text: #182230;
      --muted: #526075;
      --accent: #1a66e6;
      --border: #dfe6f0;
    }}
    * {{ box-sizing: border-box; }}
    body {{
      margin: 0;
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
      background: var(--bg);
      color: var(--text);
      line-height: 1.6;
    }}
    header {{
      background: linear-gradient(135deg, #102a56, #1a66e6);
      color: #fff;
      padding: 48px 24px;
      text-align: center;
    }}
    header h1 {{ margin: 0 0 8px; font-size: 2rem; }}
    header p {{ margin: 0 auto 24px; max-width: 720px; opacity: 0.92; }}
    .actions {{ display: flex; gap: 12px; justify-content: center; flex-wrap: wrap; }}
    .btn {{
      display: inline-block;
      padding: 10px 20px;
      border-radius: 8px;
      text-decoration: none;
      font-weight: 600;
      font-size: 0.95rem;
    }}
    .btn-primary {{ background: #fff; color: #102a56; }}
    .btn-secondary {{ background: rgba(255,255,255,0.16); color: #fff; border: 1px solid rgba(255,255,255,0.4); }}
    main {{ max-width: 1120px; margin: 32px auto; padding: 0 20px 48px; }}
    .grid-2 {{
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(300px, 1fr));
      gap: 20px;
      margin-bottom: 32px;
    }}
    .panel {{
      background: var(--card);
      border: 1px solid var(--border);
      border-radius: 12px;
      padding: 20px 24px;
    }}
    .panel h2 {{ margin-top: 0; font-size: 1.25rem; color: #102a56; }}
    .gallery {{
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(260px, 1fr));
      gap: 18px;
    }}
    .shot-card {{
      margin: 0;
      background: var(--card);
      border: 1px solid var(--border);
      border-radius: 10px;
      overflow: hidden;
    }}
    .shot-card img {{ width: 100%; display: block; border-bottom: 1px solid var(--border); }}
    .shot-card figcaption {{ padding: 10px 12px; font-size: 0.88rem; color: var(--muted); font-weight: 500; }}
    .doc-links {{ display: flex; gap: 12px; flex-wrap: wrap; margin-top: 12px; }}
    .doc-links a {{
      color: var(--accent);
      text-decoration: none;
      font-weight: 600;
      padding: 6px 12px;
      background: #eef4ff;
      border-radius: 6px;
    }}
    code {{ background: #eef2f7; padding: 2px 6px; border-radius: 4px; font-size: 0.9em; }}
  </style>
</head>
<body>
  <header>
    <h1>Articulus C++ OpenGL / GLUT Assignment</h1>
    <p>Candidate: <strong>Roshini P.</strong> &middot; Native C++17 &amp; OpenGL/GLUT applications for Circle Rasterization, Least-Squares Best-Fit Circle, and Constrained Best-Fit Ellipse.</p>
    <div class="actions">
      <a class="btn btn-primary" href="{release_url}">Download Windows Executables (.zip)</a>
      <a class="btn btn-secondary" href="{repo_url}">View Source on GitHub</a>
    </div>
  </header>
  <main>
    <div class="grid-2">
      <section class="panel">
        <h2>Problem 1: Circle Rasterization</h2>
        <ul>
          <li>Centered 20 &times; 20 grid (400 gray points) with resize support.</li>
          <li>Exact un-snapped mouse-down center and live drag radius preview.</li>
          <li>Adaptive angular-sector minimum-radial-error grid rasterization.</li>
          <li>Thick blue original circle, highlighted blue points, and thin red inner/outer bounding circles.</li>
        </ul>
      </section>
      <section class="panel">
        <h2>Problem 2: Best-Fit Circle &amp; Ellipse</h2>
        <ul>
          <li>Click points within strict threshold to toggle gray &harr; blue.</li>
          <li>Press <code>G</code> for algebraic least-squares best-fit circle (Gaussian elimination with partial pivoting).</li>
          <li>Press <code>E</code> (extra credit) for constrained least-squares best-fit ellipse (<code>4AC - B&sup2; &gt; 0</code>).</li>
          <li>Robust collinearity, duplicate, and degenerate-input rejection.</li>
        </ul>
      </section>
    </div>

    <section class="panel" style="margin-bottom: 32px;">
      <h2>Documentation &amp; Reports</h2>
      <p>Compiled and unit-tested automatically on Windows via GitHub Actions (<code>g++ -std=c++17 -Wall -Wextra -Werror</code> + FreeGLUT).</p>
      <div class="doc-links">
        <a href="{repo_url}/blob/main/README.md">README.md</a>
        <a href="{repo_url}/blob/main/Documentation/PROJECT_ANALYSIS.md">Project Analysis</a>
        <a href="{repo_url}/blob/main/Documentation/Algorithm_Explanation.md">Algorithm Explanation</a>
        <a href="{repo_url}/blob/main/Documentation/Testing_Report.md">Testing Report</a>
      </div>
    </section>

    <h2 style="color: #102a56;">OpenGL Application Screenshots</h2>
    <div class="gallery">
      {''.join(cards_html)}
    </div>
  </main>
</body>
</html>
"""

    with open(os.path.join(out_dir, "index.html"), "w", encoding="utf-8") as f:
        f.write(page)
    print(f"Generated static site at {out_dir}")


if __name__ == "__main__":
    main()
