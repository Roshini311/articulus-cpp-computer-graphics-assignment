#include "MyCanvas.h"

#include "GeometryUtils.h"
#include <cstdlib>
#include <iomanip>
#include <sstream>

namespace articulus {

MyCanvas::MyCanvas(int width, int height)
    : Canvas(width, height, "Problem 1 - Circle Rasterization (Articulus)"),
      mapper_(width, height, GridModel::kRows, GridModel::kCols, 80.0f) {
    grid_.updateLayout(mapper_);
    statusMessage_ = "Click and drag with Left Mouse Button to draw a circle (C to clear).";
}

void MyCanvas::onInit() {
    Canvas::onInit();
    mapper_.setWindowSize(getWidth(), getHeight());
    grid_.updateLayout(mapper_);
}

void MyCanvas::onDisplay() {
    clearCanvas(0.97f, 0.97f, 0.98f);

    // 1. Draw all grid points (gray for unselected, highlighted blue for selected)
    const std::vector<GridPoint>& points = grid_.getPoints();
    for (const GridPoint& pt : points) {
        if (pt.selected) {
            drawPoint(pt.x, pt.y, 9.0f, 0.10f, 0.40f, 0.90f);
        } else {
            drawPoint(pt.x, pt.y, 5.0f, 0.55f, 0.55f, 0.58f);
        }
    }

    // 2. Draw inner and outer circles (thin red) after rasterization finishes
    if (!isDragging_ && rasterResult_.hasInnerOuter) {
        drawCircle(centerX_, centerY_, rasterResult_.innerRadius,
                   0.85f, 0.15f, 0.15f, 1.0f, 128);
        drawCircle(centerX_, centerY_, rasterResult_.outerRadius,
                   0.85f, 0.15f, 0.15f, 1.0f, 128);
    }

    // 3. Draw the original user-drawn circle (thick blue) and exact center marker
    if (hasCircle_ && radius_ > 0.0f) {
        drawCircle(centerX_, centerY_, radius_, 0.10f, 0.40f, 0.90f, 3.0f, 128);
        drawPoint(centerX_, centerY_, 6.0f, 0.10f, 0.40f, 0.90f);
    }

    // 4. Draw concise HUD header and status bar outside the grid margin
    drawText(20.0f, static_cast<float>(getHeight()) - 28.0f,
             "Problem 1: Circle Rasterization | Drag LMB: Draw Circle | C: Clear | Esc: Exit",
             0.12f, 0.12f, 0.15f, GLUT_BITMAP_HELVETICA_12);
    drawText(20.0f, 22.0f, statusMessage_, 0.15f, 0.25f, 0.45f, GLUT_BITMAP_HELVETICA_12);

    swapBuffers();
}

void MyCanvas::onReshape(int width, int height) {
    Canvas::onReshape(width, height);
    mapper_.setWindowSize(width, height);
    grid_.updateLayout(mapper_);

    // Recompute rasterization against updated grid coordinates if a finalized circle exists.
    if (!isDragging_ && hasCircle_ && radius_ > 0.0f) {
        grid_.clearSelections();
        rasterResult_ = CircleRasterizer::rasterize(
            grid_, centerX_, centerY_, radius_, mapper_.getGridSpacing());
        for (int idx : rasterResult_.selectedIndices) {
            grid_.setSelected(idx, true);
        }
    }
    requestRedisplay();
}

void MyCanvas::onMouseButton(int button, int state, int x, int y) {
    if (button != GLUT_LEFT_BUTTON) {
        return;
    }

    const GeometryUtils::Point2D canvasPos = mapper_.mouseToCanvas(x, y);

    if (state == GLUT_DOWN) {
        // Start a brand-new circle: clear all previous state and use exact un-snapped center.
        resetCircleState();
        centerX_ = canvasPos.x;
        centerY_ = canvasPos.y;
        radius_ = 0.0f;
        isDragging_ = true;
        hasCircle_ = true;

        std::ostringstream oss;
        oss << std::fixed << std::setprecision(1)
            << "Dragging from center (" << centerX_ << ", " << centerY_ << "), radius = 0.0";
        updateStatusMessage(oss.str());
        requestRedisplay();
    } else if (state == GLUT_UP && isDragging_) {
        isDragging_ = false;
        radius_ = GeometryUtils::euclideanDistance(centerX_, centerY_, canvasPos.x, canvasPos.y);

        if (radius_ <= 1e-3f) {
            hasCircle_ = false;
            radius_ = 0.0f;
            rasterResult_ = RasterizationResult{};
            updateStatusMessage("Zero-radius circle ignored. Drag to draw a circle.");
            requestRedisplay();
            return;
        }

        rasterResult_ = CircleRasterizer::rasterize(
            grid_, centerX_, centerY_, radius_, mapper_.getGridSpacing());

        for (int idx : rasterResult_.selectedIndices) {
            grid_.setSelected(idx, true);
        }

        std::ostringstream oss;
        oss << std::fixed << std::setprecision(1)
            << "Center=(" << centerX_ << ", " << centerY_ << ") R=" << radius_
            << " | Selected=" << rasterResult_.selectedIndices.size();
        if (rasterResult_.hasInnerOuter) {
            oss << " | InnerR=" << rasterResult_.innerRadius
                << " OuterR=" << rasterResult_.outerRadius;
        } else {
            oss << " | No grid points within radial tolerance";
        }
        updateStatusMessage(oss.str());
        requestRedisplay();
    }
}

void MyCanvas::onMouseMotion(int x, int y) {
    if (!isDragging_) {
        return;
    }

    const GeometryUtils::Point2D canvasPos = mapper_.mouseToCanvas(x, y);
    radius_ = GeometryUtils::euclideanDistance(centerX_, centerY_, canvasPos.x, canvasPos.y);

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1)
        << "Preview: Center=(" << centerX_ << ", " << centerY_ << ") Radius=" << radius_;
    updateStatusMessage(oss.str());
    requestRedisplay();
}

void MyCanvas::onKeyboard(unsigned char key, int /*x*/, int /*y*/) {
    if (key == 'c' || key == 'C') {
        resetCircleState();
        updateStatusMessage("Cleared. Click and drag with Left Mouse Button to draw a circle.");
        requestRedisplay();
    } else if (key == 27) {  // Escape key
        std::exit(0);
    }
}

void MyCanvas::resetCircleState() {
    isDragging_ = false;
    hasCircle_ = false;
    centerX_ = 0.0f;
    centerY_ = 0.0f;
    radius_ = 0.0f;
    rasterResult_ = RasterizationResult{};
    grid_.clearSelections();
}

void MyCanvas::updateStatusMessage(const std::string& message) {
    statusMessage_ = message;
}

}  // namespace articulus
