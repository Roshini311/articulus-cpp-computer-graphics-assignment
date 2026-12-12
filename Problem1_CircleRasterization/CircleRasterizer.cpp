#include "CircleRasterizer.h"

#include "GeometryUtils.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <unordered_set>

namespace articulus {

namespace {
constexpr float kMinMeaningfulRadius = 1e-3f;
constexpr float kRadialToleranceFactor = 0.55f;
constexpr float kSectorArcWidthFactor = 0.75f;
constexpr int kMinSectors = 24;
constexpr int kMaxSectors = 120;
}  // namespace

RasterizationResult CircleRasterizer::rasterize(const GridModel& grid,
                                                float centerX,
                                                float centerY,
                                                float radius,
                                                float gridSpacing) {
    RasterizationResult result;

    if (!GeometryUtils::isValidPoint(centerX, centerY) ||
        !GeometryUtils::isFinite(radius) ||
        !GeometryUtils::isFinite(gridSpacing) ||
        radius <= kMinMeaningfulRadius ||
        gridSpacing <= 0.0f) {
        return result;
    }

    // Maximum allowed radial error |d - r| is scaled to the grid spacing so
    // rasterized points form a single-cell-wide band around the circumference.
    const float maxRadialError = kRadialToleranceFactor * gridSpacing;
    result.radialTolerance = maxRadialError;

    // Choose sector count proportional to circumference / gridSpacing so arc
    // length per sector stays roughly ~0.75 * gridSpacing.
    const float circumference = GeometryUtils::kTwoPiF * radius;
    const int estimatedSectors = static_cast<int>(
        std::round(circumference / (kSectorArcWidthFactor * gridSpacing)));
    const int sectorCount = std::max(kMinSectors, std::min(kMaxSectors, estimatedSectors));
    result.sectorCount = sectorCount;

    std::vector<int> bestIndexPerSector(static_cast<std::size_t>(sectorCount), -1);
    std::vector<float> bestErrorPerSector(static_cast<std::size_t>(sectorCount),
                                          std::numeric_limits<float>::max());

    const std::vector<GridPoint>& points = grid.getPoints();
    for (std::size_t i = 0; i < points.size(); ++i) {
        const float dx = points[i].x - centerX;
        const float dy = points[i].y - centerY;
        const float distance = std::sqrt(dx * dx + dy * dy);
        const float radialError = std::abs(distance - radius);

        if (radialError > maxRadialError) {
            continue;
        }

        // Skip exact center degenerate angle if distance is virtually zero.
        if (distance <= kMinMeaningfulRadius) {
            continue;
        }

        const float angle = GeometryUtils::normalizeAngleZeroToTwoPi(std::atan2(dy, dx));
        int sector = static_cast<int>((angle / GeometryUtils::kTwoPiF) *
                                      static_cast<float>(sectorCount));
        if (sector >= sectorCount) {
            sector = sectorCount - 1;
        }

        const std::size_t secIdx = static_cast<std::size_t>(sector);
        if (radialError < bestErrorPerSector[secIdx]) {
            bestErrorPerSector[secIdx] = radialError;
            bestIndexPerSector[secIdx] = static_cast<int>(i);
        }
    }

    // Collect unique selected indices and compute inner/outer distances from the original center.
    std::unordered_set<int> seen;
    float minDistance = std::numeric_limits<float>::max();
    float maxDistance = 0.0f;

    for (int idx : bestIndexPerSector) {
        if (idx < 0 || !seen.insert(idx).second) {
            continue;
        }

        result.selectedIndices.push_back(idx);
        const GridPoint& pt = points[static_cast<std::size_t>(idx)];
        const float d = GeometryUtils::euclideanDistance(centerX, centerY, pt.x, pt.y);
        minDistance = std::min(minDistance, d);
        maxDistance = std::max(maxDistance, d);
    }

    if (!result.selectedIndices.empty()) {
        result.hasInnerOuter = true;
        result.innerRadius = minDistance;
        result.outerRadius = maxDistance;
    }

    return result;
}

}  // namespace articulus
