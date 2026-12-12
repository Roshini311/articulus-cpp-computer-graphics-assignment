#include "MyCanvas.h"

#include "GeometryUtils.h"
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <sstream>
#include <vector>

namespace articulus {

MyCanvas::MyCanvas(int width, int height)
    : Canvas(width, height, "Problem 2 - Best-Fit Circle (Articulus)"),
      mapper_(width, height, GridModel::kRows, GridModel::kCols, 80.0f) {
    grid_.updateLayout(mapper_);
    statusMessage_ = "Click grid points to select/deselect. Press G to fit circle, C to clear.";
}

void MyCanvas::onInit() {
    Canvas::onInit();
    mapper_.setWindowSize(getWidth(), getHeight());
    grid_.updateLayout(mapper_);
}

void MyCanvas::onDisplay() {
    clearCanvas(0.97f, 0.97f, 0.98f);

    const std::vector<GridPoint>& points = grid_.getPoints();

    // 1. Draw all unselected gray grid points
    for (const GridPoint& pt : points) {
        if (!pt.selected) {
            drawPoint(pt.x, pt.y, 5.0f, 0.55f, 0.55f, 0.58f);
        }
    }

    // 2. Draw all selected blue grid points so they always remain clearly visible
    for (const GridPoint& pt : points) {
        if (pt.selected) {
            drawPoint(pt.x, pt.y, 9.0f, 0.10f, 0.40f, 0.90f);
        }
    }

    // 3. Draw fitted circle (red) or fitted ellipse (green) if computed
    if (fitResult_.success) {
        drawCircle(fitResult_.centerX, fitResult_.centerY, fitResult_.radius,
                   0.85f, 0.15f, 0.15f, 2.5f, 160);
        drawPoint(fitResult_.centerX, fitResult_.centerY, 6.0f, 0.85f, 0.15f, 0.15f);
    }

    if (ellipseResult_.success) {
        constexpr int kSegments = 160;
        std::vector<float> xs(kSegments);
        std::vector<float> ys(kSegments);
        const float cosA = std::cos(ellipseResult_.angleRadians);
        const float sinA = std::sin(ellipseResult_.angleRadians);

        for (int i = 0; i < kSegments; ++i) {
            const float t = GeometryUtils::kTwoPiF * static_cast<float>(i) /
                            static_cast<float>(kSegments);
            const float xLocal = ellipseResult_.semiMajor * std::cos(t);
            const float yLocal = ellipseResult_.semiMinor * std::sin(t);
            xs[static_cast<std::size_t>(i)] =
                ellipseResult_.centerX + xLocal * cosA - yLocal * sinA;
            ys[static_cast<std::size_t>(i)] =
                ellipseResult_.centerY + xLocal * sinA + yLocal * cosA;
        }

        drawLineLoop(xs.data(), ys.data(), kSegments, 0.10f, 0.60f, 0.25f, 2.5f);
        drawPoint(ellipseResult_.centerX, ellipseResult_.centerY, 6.0f, 0.10f, 0.60f, 0.25f);
    }

    // 4. Draw concise HUD header and status/error message
    drawText(20.0f, static_cast<float>(getHeight()) - 28.0f,
             "Problem 2: Best-Fit Circle | LMB: Toggle | G: Fit Circle | E: Fit Ellipse | C: Clear | Esc: Exit",
             0.12f, 0.12f, 0.15f, GLUT_BITMAP_HELVETICA_12);

    if (hasError_) {
        drawText(20.0f, 22.0f, statusMessage_, 0.80f, 0.10f, 0.10f, GLUT_BITMAP_HELVETICA_12);
    } else {
        drawText(20.0f, 22.0f, statusMessage_, 0.15f, 0.25f, 0.45f, GLUT_BITMAP_HELVETICA_12);
    }

    swapBuffers();
}

void MyCanvas::onReshape(int width, int height) {
    Canvas::onReshape(width, height);
    mapper_.setWindowSize(width, height);
    grid_.updateLayout(mapper_);

    // Keep fitted curve synchronized with the resized grid coordinates if one was already displayed.
    if (fitResult_.success) {
        runCircleFit();
    } else if (ellipseResult_.success) {
        runEllipseFit();
    }
    requestRedisplay();
}

void MyCanvas::onMouseButton(int button, int state, int x, int y) {
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) {
        return;
    }

    const GeometryUtils::Point2D canvasPos = mapper_.mouseToCanvas(x, y);
    const int idx = grid_.findNearestPointIndex(
        canvasPos.x, canvasPos.y, mapper_.getSelectionThreshold());

    if (idx < 0) {
        hasError_ = false;
        statusMessage_ = "Click closer to a grid point to select/deselect (" +
                         std::to_string(grid_.getSelectedCount()) + " selected).";
        requestRedisplay();
        return;
    }

    grid_.toggleSelected(idx);
    // Clear stale fit whenever the point set changes so the display stays consistent.
    fitResult_ = CircleFitResult{};
    ellipseResult_ = EllipseFitResult{};
    hasError_ = false;

    statusMessage_ = "Selected points: " + std::to_string(grid_.getSelectedCount()) +
                     ". Press G for best-fit circle, E for ellipse, C to clear.";
    requestRedisplay();
}

void MyCanvas::onKeyboard(unsigned char key, int /*x*/, int /*y*/) {
    if (key == 'g' || key == 'G') {
        runCircleFit();
        requestRedisplay();
    } else if (key == 'e' || key == 'E') {
        runEllipseFit();
        requestRedisplay();
    } else if (key == 'c' || key == 'C') {
        clearAll();
        requestRedisplay();
    } else if (key == 27) {  // Escape key
        std::exit(0);
    }
}

void MyCanvas::runCircleFit() {
    ellipseResult_ = EllipseFitResult{};
    const std::vector<GridPoint> selected = grid_.getSelectedPoints();
    fitResult_ = CircleFitter::fit(selected);

    if (fitResult_.success) {
        hasError_ = false;
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2)
            << "Best-Fit Circle: Center=(" << fitResult_.centerX << ", " << fitResult_.centerY
            << ") R=" << fitResult_.radius
            << " | RMS=" << fitResult_.rmsError
            << " | Points=" << selected.size();
        statusMessage_ = oss.str();
    } else {
        hasError_ = true;
        statusMessage_ = fitResult_.message;
    }
}

void MyCanvas::runEllipseFit() {
    fitResult_ = CircleFitResult{};
    const std::vector<GridPoint> selected = grid_.getSelectedPoints();
    ellipseResult_ = EllipseFitter::fit(selected);

    if (ellipseResult_.success) {
        hasError_ = false;
        const float angleDeg = ellipseResult_.angleRadians * (180.0f / GeometryUtils::kPiF);
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2)
            << "Best-Fit Ellipse: Center=(" << ellipseResult_.centerX << ", "
            << ellipseResult_.centerY << ") a=" << ellipseResult_.semiMajor
            << " b=" << ellipseResult_.semiMinor << " angle=" << angleDeg << " deg";
        statusMessage_ = oss.str();
    } else {
        hasError_ = true;
        statusMessage_ = ellipseResult_.message;
    }
}

void MyCanvas::clearAll() {
    grid_.clearSelections();
    fitResult_ = CircleFitResult{};
    ellipseResult_ = EllipseFitResult{};
    hasError_ = false;
    statusMessage_ = "Cleared. Click grid points to select/deselect, then press G or E to fit.";
}

}  // namespace articulus
