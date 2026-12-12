#include "EllipseFitter.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace articulus {

namespace {

constexpr double kDuplicateEps = 1e-6;
constexpr double kCollinearRatioTol = 1e-5;
constexpr double kMaxAxisToSpanRatio = 30.0;

using Mat3 = std::array<std::array<double, 3>, 3>;
using Vec3 = std::array<double, 3>;

bool invert3x3(Mat3 a, Mat3& invOut) {
    Mat3 inv = {{
        {{1.0, 0.0, 0.0}},
        {{0.0, 1.0, 0.0}},
        {{0.0, 0.0, 1.0}}
    }};

    double maxEntry = 0.0;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (!GeometryUtils::isFinite(a[r][c])) {
                return false;
            }
            maxEntry = std::max(maxEntry, std::abs(a[r][c]));
        }
    }
    if (maxEntry <= 1e-12) {
        return false;
    }

    for (int col = 0; col < 3; ++col) {
        int pivotRow = col;
        double best = std::abs(a[col][col]);
        for (int row = col + 1; row < 3; ++row) {
            if (std::abs(a[row][col]) > best) {
                best = std::abs(a[row][col]);
                pivotRow = row;
            }
        }
        if (best <= 1e-10 * maxEntry) {
            return false;
        }
        if (pivotRow != col) {
            std::swap(a[col], a[pivotRow]);
            std::swap(inv[col], inv[pivotRow]);
        }

        const double pivot = a[col][col];
        for (int c = 0; c < 3; ++c) {
            a[col][c] /= pivot;
            inv[col][c] /= pivot;
        }
        for (int row = 0; row < 3; ++row) {
            if (row == col) {
                continue;
            }
            const double factor = a[row][col];
            for (int c = 0; c < 3; ++c) {
                a[row][c] -= factor * a[col][c];
                inv[row][c] -= factor * inv[col][c];
            }
        }
    }

    invOut = inv;
    return true;
}

Mat3 multiply3x3(const Mat3& a, const Mat3& b) {
    Mat3 out = {};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            double s = 0.0;
            for (int k = 0; k < 3; ++k) {
                s += a[i][k] * b[k][j];
            }
            out[i][j] = s;
        }
    }
    return out;
}

Vec3 multiplyMatVec3(const Mat3& m, const Vec3& v) {
    return {{
        m[0][0] * v[0] + m[0][1] * v[1] + m[0][2] * v[2],
        m[1][0] * v[0] + m[1][1] * v[1] + m[1][2] * v[2],
        m[2][0] * v[0] + m[2][1] * v[1] + m[2][2] * v[2]
    }};
}

double dot3(const Vec3& a, const Vec3& b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

Vec3 cross3(const Vec3& a, const Vec3& b) {
    return {{
        a[1] * b[2] - a[2] * b[1],
        a[2] * b[0] - a[0] * b[2],
        a[0] * b[1] - a[1] * b[0]
    }};
}

/**
 * @brief Computes all real eigenvalues of a 3x3 matrix via its cubic characteristic polynomial.
 */
std::vector<double> realEigenvalues3x3(const Mat3& t) {
    const double tr = t[0][0] + t[1][1] + t[2][2];
    const Mat3 t2 = multiply3x3(t, t);
    const double tr2 = t2[0][0] + t2[1][1] + t2[2][2];

    const double det =
        t[0][0] * (t[1][1] * t[2][2] - t[1][2] * t[2][1]) -
        t[0][1] * (t[1][0] * t[2][2] - t[1][2] * t[2][0]) +
        t[0][2] * (t[1][0] * t[2][1] - t[1][1] * t[2][0]);

    // Characteristic polynomial: lambda^3 + a2*lambda^2 + a1*lambda + a0 = 0
    const double a2 = -tr;
    const double a1 = 0.5 * (tr * tr - tr2);
    const double a0 = -det;

    // Depressed cubic: y^3 + p*y + q = 0 where lambda = y - a2/3
    const double p = a1 - (a2 * a2) / 3.0;
    const double q = (2.0 * a2 * a2 * a2) / 27.0 - (a2 * a1) / 3.0 + a0;
    const double disc = (q * q) * 0.25 + (p * p * p) / 27.0;

    std::vector<double> roots;
    const double shift = -a2 / 3.0;

    if (disc <= 1e-12) {
        // Three real roots (trigonometric form)
        const double r = std::sqrt(std::max(0.0, -p / 3.0));
        if (r <= 1e-14) {
            roots.push_back(shift);
        } else {
            double cosArg = -q / (2.0 * r * r * r);
            cosArg = std::max(-1.0, std::min(1.0, cosArg));
            const double phi = std::acos(cosArg);
            roots.push_back(2.0 * r * std::cos(phi / 3.0) + shift);
            roots.push_back(2.0 * r * std::cos((phi + 2.0 * GeometryUtils::kPiD) / 3.0) + shift);
            roots.push_back(2.0 * r * std::cos((phi + 4.0 * GeometryUtils::kPiD) / 3.0) + shift);
        }
    } else {
        // One real root (Cardano)
        const double sqrtDisc = std::sqrt(disc);
        const double u = std::cbrt(-q * 0.5 + sqrtDisc);
        const double v = std::cbrt(-q * 0.5 - sqrtDisc);
        roots.push_back(u + v + shift);
    }
    return roots;
}

/**
 * @brief Finds a unit nullvector of (t - lambda * I) by taking the largest cross-product of rows.
 */
Vec3 eigenvectorForLambda(const Mat3& t, double lambda) {
    Mat3 b = t;
    b[0][0] -= lambda;
    b[1][1] -= lambda;
    b[2][2] -= lambda;

    const Vec3 c01 = cross3(b[0], b[1]);
    const Vec3 c02 = cross3(b[0], b[2]);
    const Vec3 c12 = cross3(b[1], b[2]);

    const double n01 = dot3(c01, c01);
    const double n02 = dot3(c02, c02);
    const double n12 = dot3(c12, c12);

    Vec3 best = c01;
    double bestNormSq = n01;
    if (n02 > bestNormSq) {
        best = c02;
        bestNormSq = n02;
    }
    if (n12 > bestNormSq) {
        best = c12;
        bestNormSq = n12;
    }

    if (bestNormSq > 1e-24) {
        const double invNorm = 1.0 / std::sqrt(bestNormSq);
        return {{best[0] * invNorm, best[1] * invNorm, best[2] * invNorm}};
    }

    // Fallback for repeated eigenvalue (rank-1 B): pick a vector orthogonal to largest row.
    Vec3 row = b[0];
    if (dot3(b[1], b[1]) > dot3(row, row)) {
        row = b[1];
    }
    if (dot3(b[2], b[2]) > dot3(row, row)) {
        row = b[2];
    }
    const Vec3 cand1 = cross3(row, {{1.0, 0.0, 0.0}});
    const Vec3 cand2 = cross3(row, {{0.0, 1.0, 0.0}});
    Vec3 ortho = dot3(cand1, cand1) > dot3(cand2, cand2) ? cand1 : cand2;
    const double norm = std::sqrt(dot3(ortho, ortho));
    if (norm > 1e-12) {
        return {{ortho[0] / norm, ortho[1] / norm, ortho[2] / norm}};
    }
    return {{1.0, 0.0, 1.0}};
}

}  // namespace

EllipseFitResult EllipseFitter::fit(const std::vector<GridPoint>& points) {
    std::vector<GeometryUtils::Point2D> coords;
    coords.reserve(points.size());
    for (const GridPoint& pt : points) {
        coords.push_back({pt.x, pt.y});
    }
    return fitPoints(coords);
}

EllipseFitResult EllipseFitter::fitPoints(const std::vector<GeometryUtils::Point2D>& points) {
    EllipseFitResult result;

    if (points.size() < 5) {
        result.message = "Insufficient points for ellipse fit (" + std::to_string(points.size()) +
                         " selected). Select at least 5 well-distributed points.";
        return result;
    }

    std::vector<std::pair<double, double>> uniquePts;
    uniquePts.reserve(points.size());
    for (const GeometryUtils::Point2D& pt : points) {
        if (!GeometryUtils::isValidPoint(pt.x, pt.y)) {
            result.message = "Invalid input: non-finite coordinates.";
            return result;
        }
        const double px = static_cast<double>(pt.x);
        const double py = static_cast<double>(pt.y);
        bool dup = false;
        for (const auto& ex : uniquePts) {
            if (GeometryUtils::squaredDistance(px, py, ex.first, ex.second) <=
                kDuplicateEps * kDuplicateEps) {
                dup = true;
                break;
            }
        }
        if (!dup) {
            uniquePts.emplace_back(px, py);
        }
    }

    if (uniquePts.size() < 5) {
        result.message = "Degenerate input: fewer than 5 distinct points for ellipse fit.";
        return result;
    }

    // Translate to centroid and normalize by RMS radius for numerical stability.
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
    double minU = 0.0, maxU = 0.0, minV = 0.0, maxV = 0.0;
    for (std::size_t i = 0; i < uniquePts.size(); ++i) {
        const double u = uniquePts[i].first - meanX;
        const double v = uniquePts[i].second - meanY;
        if (i == 0) {
            minU = maxU = u;
            minV = maxV = v;
        } else {
            minU = std::min(minU, u);
            maxU = std::max(maxU, u);
            minV = std::min(minV, v);
            maxV = std::max(maxV, v);
        }
        suu += u * u;
        svv += v * v;
        suv += u * v;
    }

    const double trace = suu + svv;
    if (trace <= GeometryUtils::kEpsilonD) {
        result.message = "Degenerate input: points coincide.";
        return result;
    }
    const double discScatter = std::max(0.0, (suu - svv) * (suu - svv) + 4.0 * suv * suv);
    const double lambda1 = 0.5 * (trace + std::sqrt(discScatter));
    const double lambda2 = 0.5 * (trace - std::sqrt(discScatter));
    if (lambda1 <= GeometryUtils::kEpsilonD || (lambda2 / lambda1) < kCollinearRatioTol) {
        result.message = "Points are collinear or nearly collinear; ellipse fit rejected.";
        return result;
    }

    const double scale = std::sqrt(trace / n);
    const double spanNorm = std::hypot(maxU - minU, maxV - minV) / scale;

    // Build scatter blocks S1 (3x3), S2 (3x3), S3 (3x3) for [u^2, uv, v^2 | u, v, 1]
    Mat3 s1 = {};
    Mat3 s2 = {};
    Mat3 s3 = {};

    for (const auto& p : uniquePts) {
        const double u = (p.first - meanX) / scale;
        const double v = (p.second - meanY) / scale;
        const Vec3 d1 = {{u * u, u * v, v * v}};
        const Vec3 d2 = {{u, v, 1.0}};

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                s1[r][c] += d1[r] * d1[c];
                s2[r][c] += d1[r] * d2[c];
                s3[r][c] += d2[r] * d2[c];
            }
        }
    }

    Mat3 s3Inv = {};
    if (!invert3x3(s3, s3Inv)) {
        result.message = "Poorly distributed points: linear scatter matrix is singular.";
        return result;
    }

    // M = S1 - S2 * S3^{-1} * S2^T
    Mat3 s2T = {};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            s2T[r][c] = s2[c][r];
        }
    }
    const Mat3 s2S3InvS2T = multiply3x3(multiply3x3(s2, s3Inv), s2T);
    Mat3 m = {};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            m[r][c] = s1[r][c] - s2S3InvS2T[r][c];
        }
    }

    // C1^{-1} = [[0, 0, 0.5], [0, -1, 0], [0.5, 0, 0]]
    const Mat3 c1Inv = {{
        {{0.0, 0.0, 0.5}},
        {{0.0, -1.0, 0.0}},
        {{0.5, 0.0, 0.0}}
    }};
    const Mat3 t = multiply3x3(c1Inv, m);

    const std::vector<double> eigVals = realEigenvalues3x3(t);

    bool foundValid = false;
    Vec3 bestX1 = {{0.0, 0.0, 0.0}};
    double bestObjective = std::numeric_limits<double>::max();

    for (double eig : eigVals) {
        const Vec3 cand = eigenvectorForLambda(t, eig);
        const double ellipseDisc = 4.0 * cand[0] * cand[2] - cand[1] * cand[1];
        if (ellipseDisc > 1e-10) {
            const Vec3 mCand = multiplyMatVec3(m, cand);
            const double obj = dot3(cand, mCand) / ellipseDisc;
            if (!foundValid || obj < bestObjective) {
                foundValid = true;
                bestObjective = obj;
                bestX1 = cand;
            }
        }
    }

    if (!foundValid) {
        result.message = "Selected points do not form a valid real ellipse.";
        return result;
    }

    // x2 = -S3^{-1} * S2^T * x1
    const Vec3 s2Tx1 = multiplyMatVec3(s2T, bestX1);
    Vec3 x2 = multiplyMatVec3(s3Inv, s2Tx1);
    x2[0] = -x2[0];
    x2[1] = -x2[1];
    x2[2] = -x2[2];

    double A = bestX1[0];
    double B = bestX1[1];
    double C = bestX1[2];
    double D = x2[0];
    double E = x2[1];
    double F = x2[2];

    // Normalize sign so A > 0 (since 4AC - B^2 > 0 implies A and C have the same sign)
    if (A < 0.0) {
        A = -A;
        B = -B;
        C = -C;
        D = -D;
        E = -E;
        F = -F;
    }

    const double denom = 4.0 * A * C - B * B;
    if (!GeometryUtils::isFinite(denom) || denom <= 1e-10 || A <= 0.0 || C <= 0.0) {
        result.message = "Conic failed ellipse discriminant validation (4AC - B^2 <= 0).";
        return result;
    }

    const double uc = (B * E - 2.0 * C * D) / denom;
    const double vc = (B * D - 2.0 * A * E) / denom;
    const double fCenter = A * uc * uc + B * uc * vc + C * vc * vc + D * uc + E * vc + F;

    if (!GeometryUtils::isFinite(uc) || !GeometryUtils::isFinite(vc) ||
        !GeometryUtils::isFinite(fCenter) || fCenter >= -1e-10) {
        result.message = "Conic represents a degenerate or imaginary ellipse.";
        return result;
    }

    const double rhsVal = -fCenter;
    const double rootDiff = std::sqrt((A - C) * (A - C) + B * B);
    const double mu1 = 0.5 * (A + C + rootDiff);  // larger eigenvalue -> smaller semi-axis
    const double mu2 = 0.5 * (A + C - rootDiff);  // smaller eigenvalue -> larger semi-axis

    if (mu1 <= 1e-12 || mu2 <= 1e-12) {
        result.message = "Degenerate ellipse axes.";
        return result;
    }

    // theta is the direction of eigenvector for mu1 (the minor axis).
    // Rotating by +pi/2 gives the direction of mu2 (the major axis).
    const double minorAxisDir = 0.5 * std::atan2(B, A - C);
    double majorAxisDir = minorAxisDir + 0.5 * GeometryUtils::kPiD;
    // Normalize major axis angle into [0, pi)
    majorAxisDir = std::fmod(majorAxisDir, GeometryUtils::kPiD);
    if (majorAxisDir < 0.0) {
        majorAxisDir += GeometryUtils::kPiD;
    }

    const double semiMajorNorm = std::sqrt(rhsVal / mu2);
    const double semiMinorNorm = std::sqrt(rhsVal / mu1);

    if (!GeometryUtils::isFinite(semiMajorNorm) || !GeometryUtils::isFinite(semiMinorNorm) ||
        semiMajorNorm > kMaxAxisToSpanRatio * spanNorm) {
        result.message = "Poorly distributed points produce an unbounded ellipse; fit rejected.";
        return result;
    }

    // Compute normalized algebraic RMS residual
    double sqAlgErr = 0.0;
    for (const auto& p : uniquePts) {
        const double u = (p.first - meanX) / scale;
        const double v = (p.second - meanY) / scale;
        const double val = A * u * u + B * u * v + C * v * v + D * u + E * v + F;
        sqAlgErr += val * val;
    }

    result.success = true;
    result.centerX = static_cast<float>(meanX + scale * uc);
    result.centerY = static_cast<float>(meanY + scale * vc);
    result.semiMajor = static_cast<float>(scale * semiMajorNorm);
    result.semiMinor = static_cast<float>(scale * semiMinorNorm);
    result.angleRadians = static_cast<float>(majorAxisDir);
    result.rmsAlgebraicResidual = std::sqrt(sqAlgErr / n);
    result.message = "Best-fit ellipse computed successfully.";
    return result;
}

}  // namespace articulus
