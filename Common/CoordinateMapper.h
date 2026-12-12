#ifndef ARTICULUS_COMMON_COORDINATE_MAPPER_H
#define ARTICULUS_COMMON_COORDINATE_MAPPER_H

#include "GeometryUtils.h"

namespace articulus {

/**
 * @brief Converts between screen/mouse pixel coordinates and OpenGL canvas coordinates,
 *        and computes centered equal-interval grid layout metrics.
 */
class CoordinateMapper {
public:
    CoordinateMapper(int windowWidth = 800, int windowHeight = 800,
                     int gridRows = 20, int gridCols = 20,
                     float minMargin = 80.0f);

    void setWindowSize(int width, int height);

    int getWindowWidth() const { return windowWidth_; }
    int getWindowHeight() const { return windowHeight_; }
    int getGridRows() const { return gridRows_; }
    int getGridCols() const { return gridCols_; }

    /**
     * @brief Converts top-left GLUT mouse coordinates into bottom-left OpenGL canvas coordinates.
     */
    GeometryUtils::Point2D mouseToCanvas(int mouseX, int mouseY) const;

    /**
     * @brief Returns the OpenGL canvas coordinates of logical grid cell (row, col).
     *        Row 0 is at the bottom, row (gridRows - 1) is at the top.
     */
    GeometryUtils::Point2D gridToCanvas(int row, int col) const;

    /**
     * @brief Equal horizontal and vertical spacing (in OpenGL canvas units) between adjacent grid points.
     */
    float getGridSpacing() const { return gridSpacing_; }

    /**
     * @brief Maximum click-to-grid-point distance allowed for nearest-point selection.
     */
    float getSelectionThreshold() const;

    float getGridOriginX() const { return originX_; }
    float getGridOriginY() const { return originY_; }

private:
    void recalculateLayout();

    int windowWidth_;
    int windowHeight_;
    int gridRows_;
    int gridCols_;
    float minMargin_;

    float gridSpacing_;
    float originX_;
    float originY_;
};

}  // namespace articulus

#endif  // ARTICULUS_COMMON_COORDINATE_MAPPER_H
