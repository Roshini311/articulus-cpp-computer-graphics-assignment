#ifndef ARTICULUS_PROBLEM1_MY_CANVAS_H
#define ARTICULUS_PROBLEM1_MY_CANVAS_H

#include "Canvas.h"
#include "CircleRasterizer.h"
#include "CoordinateMapper.h"
#include "GridModel.h"
#include <string>

namespace articulus {

/**
 * @brief Application 1 canvas: interactive circle drawing and grid rasterization.
 */
class MyCanvas : public Canvas {
public:
    MyCanvas(int width = 800, int height = 800);

protected:
    void onInit() override;
    void onDisplay() override;
    void onReshape(int width, int height) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMotion(int x, int y) override;
    void onKeyboard(unsigned char key, int x, int y) override;

private:
    void resetCircleState();
    void updateStatusMessage(const std::string& message);

    CoordinateMapper mapper_;
    GridModel grid_;

    bool isDragging_ = false;
    bool hasCircle_ = false;
    float centerX_ = 0.0f;
    float centerY_ = 0.0f;
    float radius_ = 0.0f;

    RasterizationResult rasterResult_;
    std::string statusMessage_;
};

}  // namespace articulus

#endif  // ARTICULUS_PROBLEM1_MY_CANVAS_H
