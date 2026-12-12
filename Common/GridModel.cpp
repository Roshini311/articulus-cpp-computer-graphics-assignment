#include "GridModel.h"

#include "GeometryUtils.h"
#include <limits>

namespace articulus {

GridModel::GridModel() {
    points_.reserve(kTotalPoints);
    for (int row = 0; row < kRows; ++row) {
        for (int col = 0; col < kCols; ++col) {
            GridPoint pt;
            pt.row = row;
            pt.col = col;
            pt.x = 0.0f;
            pt.y = 0.0f;
            pt.selected = false;
            points_.push_back(pt);
        }
    }
}

void GridModel::updateLayout(const CoordinateMapper& mapper) {
    for (GridPoint& pt : points_) {
        const GeometryUtils::Point2D pos = mapper.gridToCanvas(pt.row, pt.col);
        pt.x = pos.x;
        pt.y = pos.y;
    }
}

void GridModel::clearSelections() {
    for (GridPoint& pt : points_) {
        pt.selected = false;
    }
}

bool GridModel::setSelected(int index, bool selected) {
    if (!isValidIndex(index)) {
        return false;
    }
    points_[static_cast<std::size_t>(index)].selected = selected;
    return true;
}

bool GridModel::toggleSelected(int index) {
    if (!isValidIndex(index)) {
        return false;
    }
    GridPoint& pt = points_[static_cast<std::size_t>(index)];
    pt.selected = !pt.selected;
    return true;
}

int GridModel::findNearestPointIndex(float canvasX, float canvasY, float maxDistance) const {
    if (!GeometryUtils::isValidPoint(canvasX, canvasY) || maxDistance < 0.0f) {
        return -1;
    }

    const float maxDistSq = maxDistance * maxDistance;
    float bestDistSq = std::numeric_limits<float>::max();
    int bestIndex = -1;

    for (std::size_t i = 0; i < points_.size(); ++i) {
        const float distSq = GeometryUtils::squaredDistance(
            canvasX, canvasY, points_[i].x, points_[i].y);
        if (distSq < bestDistSq) {
            bestDistSq = distSq;
            bestIndex = static_cast<int>(i);
        }
    }

    if (bestIndex >= 0 && bestDistSq <= maxDistSq) {
        return bestIndex;
    }
    return -1;
}

std::vector<GridPoint> GridModel::getSelectedPoints() const {
    std::vector<GridPoint> selected;
    for (const GridPoint& pt : points_) {
        if (pt.selected) {
            selected.push_back(pt);
        }
    }
    return selected;
}

int GridModel::getSelectedCount() const {
    int count = 0;
    for (const GridPoint& pt : points_) {
        if (pt.selected) {
            ++count;
        }
    }
    return count;
}

bool GridModel::isValidIndex(int index) const {
    return index >= 0 && index < static_cast<int>(points_.size());
}

}  // namespace articulus
