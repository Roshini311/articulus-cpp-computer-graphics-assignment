#ifndef ARTICULUS_PROBLEM2_CIRCLE_FITTER_H
#define ARTICULUS_PROBLEM2_CIRCLE_FITTER_H

#include "GeometryUtils.h"
#include "GridModel.h"
#include <string>
#include <vector>

namespace articulus {

/**
 * @brief Result of least-squares circle fitting.
 */
struct CircleFitResult {
    bool success = false;
    float centerX = 0.0f;
    float centerY = 0.0f;
    float radius = 0.0f;
    double rmsError = 0.0;
    std::string message;
};

/**
 * @brief Computes the algebraic least-squares best-fit circle using
 *        normal equations and Gaussian elimination with partial pivoting.
 */
class CircleFitter {
public:
    /**
     * @brief Fits a circle to selected GridPoints.
     */
    static CircleFitResult fit(const std::vector<GridPoint>& points);

    /**
     * @brief Fits a circle to raw 2D coordinates (used by both the app and unit tests).
     */
    static CircleFitResult fitPoints(const std::vector<GeometryUtils::Point2D>& points);
};

}  // namespace articulus

#endif  // ARTICULUS_PROBLEM2_CIRCLE_FITTER_H
