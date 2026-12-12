#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif

#include "Canvas.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <vector>

namespace articulus {

namespace {
constexpr float kTwoPi = 6.28318530717958647692f;
}  // namespace

Canvas* Canvas::activeInstance_ = nullptr;

Canvas::Canvas(int width, int height, const char* title)
    : width_(width > 0 ? width : 800),
      height_(height > 0 ? height : 800),
      title_(title != nullptr ? title : "Articulus Canvas") {}

Canvas::~Canvas() {
    if (activeInstance_ == this) {
        activeInstance_ = nullptr;
    }
}

void Canvas::run(int argc, char** argv) {
    activeInstance_ = this;

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowSize(width_, height_);
    glutInitWindowPosition(120, 80);
    glutCreateWindow(title_.c_str());

    onInit();

    glutDisplayFunc(&Canvas::displayCallback);
    glutReshapeFunc(&Canvas::reshapeCallback);
    glutMouseFunc(&Canvas::mouseCallback);
    glutMotionFunc(&Canvas::motionCallback);
    glutKeyboardFunc(&Canvas::keyboardCallback);
    glutSpecialFunc(&Canvas::specialCallback);

    glutMainLoop();
}

void Canvas::clearCanvas(float r, float g, float b) const {
    glClearColor(r, g, b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
}

void Canvas::swapBuffers() const {
    if (pendingScreenshot_) {
        pendingScreenshot_ = false;
        saveScreenshotBMP(pendingScreenshotPath_);
    }
    glutSwapBuffers();
}

void Canvas::requestRedisplay() const {
    glutPostRedisplay();
}

void Canvas::drawPoint(float x, float y, float size, float r, float g, float b) const {
    glColor3f(r, g, b);
    glPointSize(size);
    glBegin(GL_POINTS);
    glVertex2f(x, y);
    glEnd();
    glPointSize(1.0f);
}

void Canvas::drawCircle(float cx, float cy, float radius,
                        float r, float g, float b,
                        float lineWidth, int segments) const {
    if (radius <= 0.0f || segments < 12) {
        return;
    }

    glColor3f(r, g, b);
    glLineWidth(lineWidth);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < segments; ++i) {
        const float angle = kTwoPi * static_cast<float>(i) / static_cast<float>(segments);
        const float x = cx + radius * std::cos(angle);
        const float y = cy + radius * std::sin(angle);
        glVertex2f(x, y);
    }
    glEnd();
    glLineWidth(1.0f);
}

void Canvas::drawLineLoop(const float* xs, const float* ys, int count,
                          float r, float g, float b, float lineWidth) const {
    if (xs == nullptr || ys == nullptr || count < 3) {
        return;
    }

    glColor3f(r, g, b);
    glLineWidth(lineWidth);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < count; ++i) {
        glVertex2f(xs[i], ys[i]);
    }
    glEnd();
    glLineWidth(1.0f);
}

void Canvas::drawText(float x, float y, const std::string& text,
                      float r, float g, float b, void* font) const {
    glColor3f(r, g, b);
    glRasterPos2f(x, y);
    for (char ch : text) {
        glutBitmapCharacter(font, static_cast<unsigned char>(ch));
    }
}

bool Canvas::saveScreenshotBMP(const std::string& filePath) const {
    if (width_ <= 0 || height_ <= 0) {
        return false;
    }

    const int srcStride = width_ * 3;
    const int bmpRowStride = (srcStride + 3) & ~3;
    std::vector<std::uint8_t> rgbPixels(static_cast<std::size_t>(srcStride) * height_, 0);
    std::vector<std::uint8_t> bmpPixels(static_cast<std::size_t>(bmpRowStride) * height_, 0);

    glFinish();
    glReadBuffer(GL_BACK);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width_, height_, GL_RGB, GL_UNSIGNED_BYTE, rgbPixels.data());

    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            const std::size_t srcIdx = static_cast<std::size_t>(y * width_ + x) * 3u;
            const std::size_t dstIdx = static_cast<std::size_t>(y) * bmpRowStride + static_cast<std::size_t>(x) * 3u;
            bmpPixels[dstIdx + 0] = rgbPixels[srcIdx + 2];
            bmpPixels[dstIdx + 1] = rgbPixels[srcIdx + 1];
            bmpPixels[dstIdx + 2] = rgbPixels[srcIdx + 0];
        }
    }

    std::ofstream out(filePath, std::ios::binary);
    if (!out) {
        return false;
    }

    const std::uint32_t pixelDataSize = static_cast<std::uint32_t>(bmpPixels.size());
    const std::uint32_t fileSize = 54u + pixelDataSize;

    std::uint8_t header[54] = {};
    header[0] = 'B';
    header[1] = 'M';
    header[2] = static_cast<std::uint8_t>(fileSize & 0xFFu);
    header[3] = static_cast<std::uint8_t>((fileSize >> 8) & 0xFFu);
    header[4] = static_cast<std::uint8_t>((fileSize >> 16) & 0xFFu);
    header[5] = static_cast<std::uint8_t>((fileSize >> 24) & 0xFFu);
    header[10] = 54;
    header[14] = 40;
    header[18] = static_cast<std::uint8_t>(width_ & 0xFF);
    header[19] = static_cast<std::uint8_t>((width_ >> 8) & 0xFF);
    header[20] = static_cast<std::uint8_t>((width_ >> 16) & 0xFF);
    header[21] = static_cast<std::uint8_t>((width_ >> 24) & 0xFF);
    header[22] = static_cast<std::uint8_t>(height_ & 0xFF);
    header[23] = static_cast<std::uint8_t>((height_ >> 8) & 0xFF);
    header[24] = static_cast<std::uint8_t>((height_ >> 16) & 0xFF);
    header[25] = static_cast<std::uint8_t>((height_ >> 24) & 0xFF);
    header[26] = 1;
    header[28] = 24;

    out.write(reinterpret_cast<const char*>(header), 54);
    out.write(reinterpret_cast<const char*>(bmpPixels.data()),
              static_cast<std::streamsize>(bmpPixels.size()));
    return out.good();
}

void Canvas::onInit() {
    glEnable(GL_POINT_SMOOTH);
    glEnable(GL_LINE_SMOOTH);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glHint(GL_POINT_SMOOTH_HINT, GL_NICEST);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, static_cast<GLdouble>(width_), 0.0, static_cast<GLdouble>(height_));
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void Canvas::onReshape(int width, int height) {
    width_ = width > 1 ? width : 1;
    height_ = height > 1 ? height : 1;

    glViewport(0, 0, width_, height_);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, static_cast<GLdouble>(width_), 0.0, static_cast<GLdouble>(height_));
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void Canvas::onMouseButton(int /*button*/, int /*state*/, int /*x*/, int /*y*/) {}

void Canvas::onMouseMotion(int /*x*/, int /*y*/) {}

void Canvas::onKeyboard(unsigned char /*key*/, int /*x*/, int /*y*/) {}

void Canvas::displayCallback() {
    if (activeInstance_ != nullptr) {
        activeInstance_->onDisplay();
    }
}

void Canvas::reshapeCallback(int width, int height) {
    if (activeInstance_ != nullptr) {
        activeInstance_->onReshape(width, height);
    }
}

void Canvas::mouseCallback(int button, int state, int x, int y) {
    if (activeInstance_ != nullptr) {
        activeInstance_->onMouseButton(button, state, x, y);
    }
}

void Canvas::motionCallback(int x, int y) {
    if (activeInstance_ != nullptr) {
        activeInstance_->onMouseMotion(x, y);
    }
}

void Canvas::keyboardCallback(unsigned char key, int x, int y) {
    if (activeInstance_ != nullptr) {
        activeInstance_->onKeyboard(key, x, y);
    }
}

void Canvas::specialCallback(int key, int /*x*/, int /*y*/) {
    if (activeInstance_ != nullptr && key == GLUT_KEY_F12) {
        const char* envPath = std::getenv("ARTICULUS_SCREENSHOT_PATH");
        activeInstance_->pendingScreenshotPath_ =
            (envPath != nullptr && envPath[0] != '\0') ? envPath : "screenshot.bmp";
        activeInstance_->pendingScreenshot_ = true;
        activeInstance_->requestRedisplay();
    }
}

}  // namespace articulus
