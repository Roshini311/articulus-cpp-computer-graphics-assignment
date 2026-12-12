#ifndef ARTICULUS_COMMON_GRID_MODEL_H
#define ARTICULUS_COMMON_GRID_MODEL_H

#include "CoordinateMapper.h"
#include <vector>

namespace articulus {

/**
 * @brief Represents a single point in the 20 x 20 grid.
 */
struct GridPoint {
    int row = 0;
    int col = 0;
    float x = 0.0f;
    float y = 0.0f;
    bool selected = false;
};

/**
 * @brief Single source of truth for the 20 x 20 (400-point) grid state and spatial queries.
 */
class GridModel {
public:
    static constexpr int kRows = 20;
    static constexpr int kCols = 20;
    static constexpr int kTotalPoints = kRows * kCols;

    GridModel();

    /**
     * @brief Updates all 400 grid point canvas coordinates using the mapper while preserving selections.
     */
    void updateLayout(const CoordinateMapper& mapper);

    void clearSelections();
    bool setSelected(int index, bool selected);
    bool toggleSelected(int index);

    /**
     * @brief Finds the nearest grid point to (canvasX, canvasY) within maxDistance.
     * @return Index in [0, 399], or -1 if no point is within maxDistance.
     */
    int findNearestPointIndex(float canvasX, float canvasY, float maxDistance) const;

    const std::vector<GridPoint>& getPoints() const { return points_; }
    std::vector<GridPoint> getSelectedPoints() const;
    int getSelectedCount() const;
    bool isValidIndex(int index) const;

private:
    std::vector<GridPoint> points_;
};

}  // namespace articulus

#endif  // ARTICULUS_COMMON_GRID_MODEL_H
