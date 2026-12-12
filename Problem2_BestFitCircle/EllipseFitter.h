#ifndef ARTICULUS_PROBLEM2_ELLIPSE_FITTER_H
#define ARTICULUS_PROBLEM2_ELLIPSE_FITTER_H

#include "GeometryUtils.h"
#include "GridModel.h"
#include <string>
#include <vector>

namespace articulus {

/**
 * @brief Result of constrained least-squares ellipse fitting (Ax^2 + Bxy + Cy^2 + Dx + Ey + F = 0).
 */
struct EllipseFitResult {
    bool success = false;
    float centerX = 0.0f;
    float centerY = 0.0f;
    float semiMajor = 0.0f;
    float semiMinor = 0.0f;
    float angleRadians = 0.0f;  // Rotation angle of semi-major axis from +X axis
    double rmsAlgebraicResidual = 0.0;
    std::string message;
};

/**
 * @brief Direct least-squares ellipse fitting using Fitzgibbon-Pilu-Fisher /
 *        Halir-Flusser formulation enforcing 4AC - B^2 > 0.
 */
class EllipseFitter {
public:
    static EllipseFitResult fit(const std::vector<GridPoint>& points);
    static EllipseFitResult fitPoints(const std::vector<GeometryUtils::Point2D>& points);
};

}  // namespace articulus

#endif  // ARTICULUS_PROBLEM2_ELLIPSE_FITTER_H
