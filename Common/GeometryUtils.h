#ifndef ARTICULUS_COMMON_GEOMETRY_UTILS_H
#define ARTICULUS_COMMON_GEOMETRY_UTILS_H

#include <cmath>

namespace articulus {

/**
 * @brief Shared mathematical constants and geometric utility helpers.
 */
namespace GeometryUtils {

constexpr float kPiF = 3.14159265358979323846f;
constexpr float kTwoPiF = 6.28318530717958647692f;
constexpr double kPiD = 3.14159265358979323846;
constexpr double kEpsilonD = 1e-9;

struct Point2D {
    float x;
    float y;
};

inline float squaredDistance(float x1, float y1, float x2, float y2) {
    const float dx = x2 - x1;
    const float dy = y2 - y1;
    return dx * dx + dy * dy;
}

inline float euclideanDistance(float x1, float y1, float x2, float y2) {
    return std::sqrt(squaredDistance(x1, y1, x2, y2));
}

inline double squaredDistance(double x1, double y1, double x2, double y2) {
    const double dx = x2 - x1;
    const double dy = y2 - y1;
    return dx * dx + dy * dy;
}

inline double euclideanDistance(double x1, double y1, double x2, double y2) {
    return std::sqrt(squaredDistance(x1, y1, x2, y2));
}

inline bool isFinite(float value) {
    return std::isfinite(value) != 0;
}

inline bool isFinite(double value) {
    return std::isfinite(value) != 0;
}

inline bool isValidPoint(float x, float y) {
    return isFinite(x) && isFinite(y);
}

inline float normalizeAngleZeroToTwoPi(float angleRadians) {
    float result = std::fmod(angleRadians, kTwoPiF);
    if (result < 0.0f) {
        result += kTwoPiF;
    }
    return result;
}

}  // namespace GeometryUtils

}  // namespace articulus

#endif  // ARTICULUS_COMMON_GEOMETRY_UTILS_H
