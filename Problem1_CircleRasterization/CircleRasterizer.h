#ifndef ARTICULUS_PROBLEM1_CIRCLE_RASTERIZER_H
#define ARTICULUS_PROBLEM1_CIRCLE_RASTERIZER_H

#include "GridModel.h"
#include <vector>

namespace articulus {

/**
 * @brief Output of circle rasterization on the 20 x 20 grid.
 */
struct RasterizationResult {
    std::vector<int> selectedIndices;
    bool hasInnerOuter = false;
    float innerRadius = 0.0f;
    float outerRadius = 0.0f;
    float radialTolerance = 0.0f;
    int sectorCount = 0;
};

/**
 * @brief Approximates a continuous circle on a discrete 2D point grid using
 *        angular-sector minimum-radial-error selection.
 */
class CircleRasterizer {
public:
    /**
     * @brief Selects grid points representing the circle (centerX, centerY, radius)
     *        and computes inner/outer bounding radii from the selected points.
     */
    static RasterizationResult rasterize(const GridModel& grid,
                                         float centerX,
                                         float centerY,
                                         float radius,
                                         float gridSpacing);
};

}  // namespace articulus

#endif  // ARTICULUS_PROBLEM1_CIRCLE_RASTERIZER_H
