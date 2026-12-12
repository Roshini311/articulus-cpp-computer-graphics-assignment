#include "CoordinateMapper.h"

#include <algorithm>

namespace articulus {

CoordinateMapper::CoordinateMapper(int windowWidth, int windowHeight,
                                   int gridRows, int gridCols,
                                   float minMargin)
    : windowWidth_(windowWidth > 1 ? windowWidth : 1),
      windowHeight_(windowHeight > 1 ? windowHeight : 1),
      gridRows_(gridRows > 1 ? gridRows : 2),
      gridCols_(gridCols > 1 ? gridCols : 2),
      minMargin_(minMargin > 10.0f ? minMargin : 10.0f),
      gridSpacing_(1.0f),
      originX_(0.0f),
      originY_(0.0f) {
    recalculateLayout();
}

void CoordinateMapper::setWindowSize(int width, int height) {
    windowWidth_ = width > 1 ? width : 1;
    windowHeight_ = height > 1 ? height : 1;
    recalculateLayout();
}

GeometryUtils::Point2D CoordinateMapper::mouseToCanvas(int mouseX, int mouseY) const {
    // Windows/GLUT mouse origin is top-left; OpenGL ortho origin is bottom-left.
    const float canvasX = static_cast<float>(mouseX);
    const float canvasY = static_cast<float>(windowHeight_ - mouseY);
    return {canvasX, canvasY};
}

GeometryUtils::Point2D CoordinateMapper::gridToCanvas(int row, int col) const {
    const float x = originX_ + static_cast<float>(col) * gridSpacing_;
    const float y = originY_ + static_cast<float>(row) * gridSpacing_;
    return {x, y};
}

float CoordinateMapper::getSelectionThreshold() const {
    // 40% of grid spacing prevents ambiguous overlap between neighboring grid points.
    return gridSpacing_ * 0.40f;
}

void CoordinateMapper::recalculateLayout() {
    const float w = static_cast<float>(windowWidth_);
    const float h = static_cast<float>(windowHeight_);

    // Scale down margin gracefully if the window is resized very small.
    const float effectiveMargin = std::min(minMargin_, std::min(w, h) * 0.15f);
    const float availableW = std::max(20.0f, w - 2.0f * effectiveMargin);
    const float availableH = std::max(20.0f, h - 2.0f * effectiveMargin);

    const float spacingX = availableW / static_cast<float>(gridCols_ - 1);
    const float spacingY = availableH / static_cast<float>(gridRows_ - 1);

    // Use a single equal spacing so the grid stays square and intervals match horizontally & vertically.
    gridSpacing_ = std::min(spacingX, spacingY);

    const float totalGridWidth = gridSpacing_ * static_cast<float>(gridCols_ - 1);
    const float totalGridHeight = gridSpacing_ * static_cast<float>(gridRows_ - 1);

    originX_ = (w - totalGridWidth) * 0.5f;
    originY_ = (h - totalGridHeight) * 0.5f;
}

}  // namespace articulus
