#ifndef ARTICULUS_PROBLEM2_MY_CANVAS_H
#define ARTICULUS_PROBLEM2_MY_CANVAS_H

#include "Canvas.h"
#include "CircleFitter.h"
#include "CoordinateMapper.h"
#include "EllipseFitter.h"
#include "GridModel.h"
#include <string>

namespace articulus {

/**
 * @brief Application 2 canvas: interactive point selection, least-squares best-fit circle,
 *        and optional constrained best-fit ellipse.
 */
class MyCanvas : public Canvas {
public:
    MyCanvas(int width = 800, int height = 800);

protected:
    void onInit() override;
    void onDisplay() override;
    void onReshape(int width, int height) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onKeyboard(unsigned char key, int x, int y) override;

private:
    void runCircleFit();
    void runEllipseFit();
    void clearAll();

    CoordinateMapper mapper_;
    GridModel grid_;
    CircleFitResult fitResult_;
    EllipseFitResult ellipseResult_;
    bool hasError_ = false;
    std::string statusMessage_;
};

}  // namespace articulus

#endif  // ARTICULUS_PROBLEM2_MY_CANVAS_H
