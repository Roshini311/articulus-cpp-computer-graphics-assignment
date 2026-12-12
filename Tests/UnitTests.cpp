#include "CircleFitter.h"
#include "CircleRasterizer.h"
#include "CoordinateMapper.h"
#include "EllipseFitter.h"
#include "GeometryUtils.h"
#include "GridModel.h"

#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <unordered_set>

using namespace articulus;

namespace {

void testGridAndMapper() {
    CoordinateMapper mapper(800, 800, 20, 20, 80.0f);
    GridModel grid;
    grid.updateLayout(mapper);

    const auto& pts = grid.getPoints();
    assert(pts.size() == 400);

    const float spacing = mapper.getGridSpacing();
    assert(std::abs((pts[1].x - pts[0].x) - spacing) < 1e-4f);
    assert(std::abs((pts[20].y - pts[0].y) - spacing) < 1e-4f);
    assert(std::abs(pts.front().x - (800.0f - pts.back().x)) < 1e-4f);
    assert(std::abs(pts.front().y - (800.0f - pts.back().y)) < 1e-4f);

    const auto topClick = mapper.mouseToCanvas(150, 0);
    assert(std::abs(topClick.x - 150.0f) < 1e-4f);
    assert(std::abs(topClick.y - 800.0f) < 1e-4f);

    const float threshold = mapper.getSelectionThreshold();
    const int hit = grid.findNearestPointIndex(pts[45].x + 2.0f, pts[45].y - 2.0f, threshold);
    assert(hit == 45);
    assert(grid.toggleSelected(hit));
    assert(grid.getSelectedCount() == 1);

    assert(grid.findNearestPointIndex(5.0f, 5.0f, threshold) == -1);

    mapper.setWindowSize(1000, 600);
    grid.updateLayout(mapper);
    assert(grid.getSelectedCount() == 1);
    assert(pts[45].selected);
}

void testProblem1Rasterizer() {
    CoordinateMapper mapper(800, 800, 20, 20, 80.0f);
    GridModel grid;
    grid.updateLayout(mapper);
    const float spacing = mapper.getGridSpacing();

    // Zero-radius
    auto zeroRes = CircleRasterizer::rasterize(grid, 400.0f, 400.0f, 0.0f, spacing);
    assert(zeroRes.selectedIndices.empty());
    assert(!zeroRes.hasInnerOuter);

    // Empty selection (tiny radius in the center of a grid cell)
    const auto& pts = grid.getPoints();
    const float midX = 0.5f * (pts[0].x + pts[1].x);
    const float midY = 0.5f * (pts[0].y + pts[20].y);
    auto emptyRes = CircleRasterizer::rasterize(grid, midX, midY, 2.0f, spacing);
    assert(emptyRes.selectedIndices.empty());
    assert(!emptyRes.hasInnerOuter);

    // Small circle
    auto smallRes = CircleRasterizer::rasterize(grid, 405.0f, 395.0f, 1.5f * spacing, spacing);
    assert(!smallRes.selectedIndices.empty());
    assert(smallRes.hasInnerOuter);
    assert(smallRes.innerRadius <= smallRes.outerRadius);

    // Large circle (no duplicates, ring-only selection)
    auto largeRes = CircleRasterizer::rasterize(grid, 400.0f, 400.0f, 7.0f * spacing, spacing);
    assert(largeRes.selectedIndices.size() >= 24);
    assert(largeRes.selectedIndices.size() < 120);
    std::unordered_set<int> uniq(largeRes.selectedIndices.begin(), largeRes.selectedIndices.end());
    assert(uniq.size() == largeRes.selectedIndices.size());

    // Boundary circle
    auto boundRes = CircleRasterizer::rasterize(grid, 720.0f, 720.0f, 4.0f * spacing, spacing);
    assert(!boundRes.selectedIndices.empty());
    assert(boundRes.hasInnerOuter);
}

void testProblem2CircleFitter() {
    assert(!CircleFitter::fitPoints({}).success);
    assert(!CircleFitter::fitPoints({{100.0f, 100.0f}}).success);
    assert(!CircleFitter::fitPoints({{100.0f, 100.0f}, {200.0f, 200.0f}}).success);
    assert(!CircleFitter::fitPoints({{100.0f, 200.0f}, {200.0f, 200.0f}, {300.0f, 200.0f}}).success);
    assert(!CircleFitter::fitPoints({{200.0f, 100.0f}, {200.0f, 250.0f}, {200.0f, 400.0f}}).success);
    assert(!CircleFitter::fitPoints({{100.0f, 100.0f}, {200.0f, 200.0f}, {350.0f, 350.0f}}).success);
    assert(!CircleFitter::fitPoints({{100.0f, 100.0f}, {100.0f, 100.0f}, {100.0f, 100.0f}}).success);
    assert(!CircleFitter::fitPoints({{100.0f, 200.0f}, {300.0f, 200.0f}, {500.0f, 200.01f}}).success);

    const float qnan = std::numeric_limits<float>::quiet_NaN();
    assert(!CircleFitter::fitPoints({{100.0f, 100.0f}, {200.0f, qnan}, {300.0f, 200.0f}}).success);

    CoordinateMapper mapper(800, 800, 20, 20, 80.0f);
    GridModel grid;
    grid.updateLayout(mapper);
    const auto& pts = grid.getPoints();

    const int offsets[][2] = {
        {5, 0}, {-5, 0}, {0, 5}, {0, -5},
        {3, 4}, {3, -4}, {-3, 4}, {-3, -4}
    };
    std::vector<GridPoint> circlePts;
    for (const auto& off : offsets) {
        circlePts.push_back(pts[static_cast<std::size_t>((10 + off[0]) * GridModel::kCols + (10 + off[1]))]);
    }

    auto exactRes = CircleFitter::fit(circlePts);
    assert(exactRes.success);
    const GridPoint& centerPt = pts[static_cast<std::size_t>(10 * GridModel::kCols + 10)];
    assert(std::abs(exactRes.centerX - centerPt.x) < 1e-2f);
    assert(std::abs(exactRes.centerY - centerPt.y) < 1e-2f);
    assert(std::abs(exactRes.radius - 5.0f * mapper.getGridSpacing()) < 1e-2f);
    assert(exactRes.rmsError < 1e-3);
}

std::vector<GeometryUtils::Point2D> sampleEllipse(float cx, float cy, float a, float b, float angleDeg, int count) {
    std::vector<GeometryUtils::Point2D> pts;
    const float rad = angleDeg * (GeometryUtils::kPiF / 180.0f);
    const float ca = std::cos(rad);
    const float sa = std::sin(rad);
    for (int i = 0; i < count; ++i) {
        const float t = GeometryUtils::kTwoPiF * static_cast<float>(i) / static_cast<float>(count);
        const float xl = a * std::cos(t);
        const float yl = b * std::sin(t);
        pts.push_back({cx + xl * ca - yl * sa, cy + xl * sa + yl * ca});
    }
    return pts;
}

void testProblem2EllipseFitter() {
    // 1. Horizontal ellipse
    {
        auto res = EllipseFitter::fitPoints(sampleEllipse(400.0f, 400.0f, 180.0f, 90.0f, 0.0f, 12));
        assert(res.success);
        assert(std::abs(res.centerX - 400.0f) < 1e-2f);
        assert(std::abs(res.centerY - 400.0f) < 1e-2f);
        assert(std::abs(res.semiMajor - 180.0f) < 1e-2f);
        assert(std::abs(res.semiMinor - 90.0f) < 1e-2f);
        assert(res.angleRadians < 1e-2f || std::abs(res.angleRadians - GeometryUtils::kPiF) < 1e-2f);
    }

    // 2. Vertical ellipse (90 deg)
    {
        auto res = EllipseFitter::fitPoints(sampleEllipse(350.0f, 420.0f, 160.0f, 70.0f, 90.0f, 12));
        assert(res.success);
        assert(std::abs(res.centerX - 350.0f) < 1e-2f);
        assert(std::abs(res.centerY - 420.0f) < 1e-2f);
        assert(std::abs(res.semiMajor - 160.0f) < 1e-2f);
        assert(std::abs(res.semiMinor - 70.0f) < 1e-2f);
        assert(std::abs(res.angleRadians - (GeometryUtils::kPiF * 0.5f)) < 1e-2f);
    }

    // 3. Rotated ellipse (35 deg)
    {
        auto res = EllipseFitter::fitPoints(sampleEllipse(410.0f, 390.0f, 200.0f, 100.0f, 35.0f, 14));
        assert(res.success);
        assert(std::abs(res.centerX - 410.0f) < 1e-2f);
        assert(std::abs(res.centerY - 390.0f) < 1e-2f);
        assert(std::abs(res.semiMajor - 200.0f) < 1e-2f);
        assert(std::abs(res.semiMinor - 100.0f) < 1e-2f);
        const float expectedRad = 35.0f * (GeometryUtils::kPiF / 180.0f);
        assert(std::abs(res.angleRadians - expectedRad) < 1e-2f);
    }

    // 4. Nearly circular ellipse
    {
        auto res = EllipseFitter::fitPoints(sampleEllipse(400.0f, 400.0f, 150.0f, 145.0f, 20.0f, 16));
        assert(res.success);
        assert(std::abs(res.semiMajor - 150.0f) < 1e-1f);
        assert(std::abs(res.semiMinor - 145.0f) < 1e-1f);
    }

    // 5. Poorly distributed / insufficient / collinear points
    {
        assert(!EllipseFitter::fitPoints({{100.0f, 100.0f}, {200.0f, 200.0f}, {300.0f, 150.0f}, {400.0f, 300.0f}}).success);
        assert(!EllipseFitter::fitPoints({{100.0f, 200.0f}, {200.0f, 200.0f}, {300.0f, 200.0f}, {400.0f, 200.0f}, {500.0f, 200.0f}}).success);
    }
}

}  // namespace

int main() {
    testGridAndMapper();
    testProblem1Rasterizer();
    testProblem2CircleFitter();
    testProblem2EllipseFitter();
    std::cout << "All Articulus C++ unit tests passed.\n";
    return 0;
}
