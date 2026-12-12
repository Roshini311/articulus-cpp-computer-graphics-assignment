#include "CircleFitter.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace articulus {

namespace {

constexpr double kDuplicateEpsilon = 1e-6;
constexpr double kPivotTolerance = 1e-9;
constexpr double kCollinearityRatioTolerance = 1e-6;
constexpr double kMaxRadiusToSpanRatio = 100.0;

/**
 * @brief Solves a 3x3 linear system A * x = b in-place using Gaussian elimination
 *        with partial pivoting.
 */
bool solveLinear3x3(std::array<std::array<double, 3>, 3>& mat,
                    std::array<double, 3>& rhs,
                    std::array<double, 3>& solution) {
    // Scale-aware pivot tolerance based on the largest entry in the matrix.
    double maxEntry = 0.0;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (!GeometryUtils::isFinite(mat[r][c])) {
                return false;
            }
            maxEntry = std::max(maxEntry, std::abs(mat[r][c]));
        }
        if (!GeometryUtils::isFinite(rhs[r])) {
            return false;
        }
    }

    if (maxEntry <= kPivotTolerance) {
        return false;
    }

    for (int col = 0; col < 3; ++col) {
        // Partial pivoting: choose row >= col with largest |mat[row][col]|.
        int pivotRow = col;
        double bestVal = std::abs(mat[col][col]);
        for (int row = col + 1; row < 3; ++row) {
            const double val = std::abs(mat[row][col]);
            if (val > bestVal) {
                bestVal = val;
                pivotRow = row;
            }
        }

        if (bestVal <= kPivotTolerance * maxEntry) {
            return false;
        }

        if (pivotRow != col) {
            std::swap(mat[col], mat[pivotRow]);
            std::swap(rhs[col], rhs[pivotRow]);
        }

        const double pivot = mat[col][col];
        for (int row = col + 1; row < 3; ++row) {
            const double factor = mat[row][col] / pivot;
            mat[row][col] = 0.0;
            for (int c = col + 1; c < 3; ++c) {
                mat[row][c] -= factor * mat[col][c];
            }
            rhs[row] -= factor * rhs[col];
        }
    }

    // Back substitution
    for (int row = 2; row >= 0; --row) {
        double sum = rhs[row];
        for (int c = row + 1; c < 3; ++c) {
            sum -= mat[row][c] * solution[c];
        }
        if (std::abs(mat[row][row]) <= kPivotTolerance * maxEntry) {
            return false;
        }
        solution[row] = sum / mat[row][row];
        if (!GeometryUtils::isFinite(solution[row])) {
            return false;
        }
    }

    return true;
}

}  // namespace

CircleFitResult CircleFitter::fit(const std::vector<GridPoint>& points) {
    std::vector<GeometryUtils::Point2D> coords;
    coords.reserve(points.size());
    for (const GridPoint& pt : points) {
        coords.push_back({pt.x, pt.y});
    }
    return fitPoints(coords);
}

CircleFitResult CircleFitter::fitPoints(const std::vector<GeometryUtils::Point2D>& points) {
    CircleFitResult result;

    if (points.empty()) {
        result.message = "No points selected. Click grid points, then press G.";
        return result;
    }

    // Validate finiteness and filter out duplicate/repeated coordinates.
    std::vector<std::pair<double, double>> uniquePts;
    uniquePts.reserve(points.size());

    for (const GeometryUtils::Point2D& pt : points) {
        if (!GeometryUtils::isValidPoint(pt.x, pt.y)) {
            result.message = "Invalid input: non-finite point coordinates.";
            return result;
        }

        const double px = static_cast<double>(pt.x);
        const double py = static_cast<double>(pt.y);
        bool isDuplicate = false;
        for (const auto& existing : uniquePts) {
            if (GeometryUtils::squaredDistance(px, py, existing.first, existing.second) <=
                kDuplicateEpsilon * kDuplicateEpsilon) {
                isDuplicate = true;
                break;
            }
        }
        if (!isDuplicate) {
            uniquePts.emplace_back(px, py);
        }
    }

    if (uniquePts.size() < 3) {
        if (points.size() < 3) {
            result.message = "Insufficient points (" + std::to_string(points.size()) +
                             " selected). Select at least 3 non-collinear points.";
        } else {
            result.message = "Degenerate input: fewer than 3 distinct points after removing duplicates.";
        }
        return result;
    }

    // Center coordinates around centroid (meanX, meanY) to keep normal equations well-conditioned.
    double meanX = 0.0;
    double meanY = 0.0;
    for (const auto& p : uniquePts) {
        meanX += p.first;
        meanY += p.second;
    }
    const double n = static_cast<double>(uniquePts.size());
    meanX /= n;
    meanY /= n;

    double suu = 0.0;
    double svv = 0.0;
    double suv = 0.0;
    double su = 0.0;
    double sv = 0.0;
    double suuu = 0.0;
    double suvv = 0.0;
    double suuv = 0.0;
    double svvv = 0.0;
    double sR2 = 0.0;

    double minU = 0.0;
    double maxU = 0.0;
    double minV = 0.0;
    double maxV = 0.0;

    for (std::size_t i = 0; i < uniquePts.size(); ++i) {
        const double u = uniquePts[i].first - meanX;
        const double v = uniquePts[i].second - meanY;
        const double u2 = u * u;
        const double v2 = v * v;
        const double r2 = u2 + v2;

        if (i == 0) {
            minU = maxU = u;
            minV = maxV = v;
        } else {
            minU = std::min(minU, u);
            maxU = std::max(maxU, u);
            minV = std::min(minV, v);
            maxV = std::max(maxV, v);
        }

        su += u;
        sv += v;
        suu += u2;
        svv += v2;
        suv += u * v;
        suuu += u2 * u;
        suvv += u * v2;
        suuv += u2 * v;
        svvv += v2 * v;
        sR2 += r2;
    }

    // Collinearity / near-collinearity check via eigenvalues of the 2x2 scatter matrix:
    // det = lambda1 * lambda2, trace = lambda1 + lambda2.
    const double trace = suu + svv;
    if (trace <= GeometryUtils::kEpsilonD) {
        result.message = "Degenerate input: points coincide.";
        return result;
    }

    const double det2 = suu * svv - suv * suv;
    const double disc = std::max(0.0, (suu - svv) * (suu - svv) + 4.0 * suv * suv);
    const double lambda1 = 0.5 * (trace + std::sqrt(disc));
    const double lambda2 = 0.5 * (trace - std::sqrt(disc));

    if (lambda1 <= GeometryUtils::kEpsilonD ||
        det2 <= 0.0 ||
        (lambda2 / lambda1) < kCollinearityRatioTolerance) {
        result.message = "Points are collinear or nearly collinear; circle fit rejected.";
        return result;
    }

    // Construct the 3x3 normal equation matrix M^T M * [A', B', C']^T = M^T d
    // for u^2 + v^2 + A'*u + B'*v + C' = 0.
    std::array<std::array<double, 3>, 3> normalMatrix = {{
        {{suu, suv, su}},
        {{suv, svv, sv}},
        {{su, sv, n}}
    }};
    std::array<double, 3> rhs = {{
        -(suuu + suvv),
        -(suuv + svvv),
        -sR2
    }};
    std::array<double, 3> coeffs = {{0.0, 0.0, 0.0}};

    if (!solveLinear3x3(normalMatrix, rhs, coeffs)) {
        result.message = "Numerical instability: singular linear system (collinear/degenerate points).";
        return result;
    }

    const double A = coeffs[0];
    const double B = coeffs[1];
    const double C = coeffs[2];

    const double radiusSquared = 0.25 * (A * A + B * B) - C;
    if (!GeometryUtils::isFinite(radiusSquared) || radiusSquared <= GeometryUtils::kEpsilonD) {
        result.message = "Invalid fit: non-positive radius squared.";
        return result;
    }

    const double radius = std::sqrt(radiusSquared);
    const double centerX = meanX - 0.5 * A;
    const double centerY = meanY - 0.5 * B;

    if (!GeometryUtils::isFinite(centerX) ||
        !GeometryUtils::isFinite(centerY) ||
        !GeometryUtils::isFinite(radius)) {
        result.message = "Invalid fit: non-finite circle parameters.";
        return result;
    }

    const double span = std::hypot(maxU - minU, maxV - minV);
    if (span <= GeometryUtils::kEpsilonD || radius > kMaxRadiusToSpanRatio * span) {
        result.message = "Points are nearly collinear (unbounded radius); fit rejected.";
        return result;
    }

    // Compute radial RMS error against the fitted circle.
    double sqRadialErrSum = 0.0;
    for (const auto& p : uniquePts) {
        const double d = GeometryUtils::euclideanDistance(p.first, p.second, centerX, centerY);
        const double err = d - radius;
        sqRadialErrSum += err * err;
    }

    result.success = true;
    result.centerX = static_cast<float>(centerX);
    result.centerY = static_cast<float>(centerY);
    result.radius = static_cast<float>(radius);
    result.rmsError = std::sqrt(sqRadialErrSum / n);
    result.message = "Best-fit circle computed successfully.";
    return result;
}

}  // namespace articulus
