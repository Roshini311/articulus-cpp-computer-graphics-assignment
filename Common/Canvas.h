#ifndef ARTICULUS_COMMON_CANVAS_H
#define ARTICULUS_COMMON_CANVAS_H

#include <GL/glut.h>
#include <string>

namespace articulus {

/**
 * @brief Base OpenGL/GLUT window and rendering framework.
 *
 * Encapsulates GLUT initialization, 2D orthographic projection, primitive
 * drawing helpers, and static-to-virtual callback forwarding for subclasses
 * such as MyCanvas.
 */
class Canvas {
public:
    Canvas(int width, int height, const char* title);
    virtual ~Canvas();

    // Non-copyable because GLUT binds a single active Canvas instance.
    Canvas(const Canvas&) = delete;
    Canvas& operator=(const Canvas&) = delete;

    /**
     * @brief Initializes GLUT, creates the window, registers callbacks, and enters the main loop.
     */
    void run(int argc, char** argv);

    int getWidth() const { return width_; }
    int getHeight() const { return height_; }

protected:
    // Lifecycle & rendering helpers available to subclasses
    void clearCanvas(float r = 0.97f, float g = 0.97f, float b = 0.98f) const;
    void swapBuffers() const;
    void requestRedisplay() const;

    void drawPoint(float x, float y, float size, float r, float g, float b) const;
    void drawCircle(float cx, float cy, float radius,
                    float r, float g, float b,
                    float lineWidth = 1.0f, int segments = 128) const;
    void drawLineLoop(const float* xs, const float* ys, int count,
                      float r, float g, float b, float lineWidth = 1.0f) const;
    void drawText(float x, float y, const std::string& text,
                  float r = 0.15f, float g = 0.15f, float b = 0.15f,
                  void* font = GLUT_BITMAP_HELVETICA_12) const;

    /**
     * @brief Captures the current OpenGL backbuffer into a 24-bit BMP image.
     */
    bool saveScreenshotBMP(const std::string& filePath) const;

    // Virtual event hooks overridden by application-specific MyCanvas classes
    virtual void onInit();
    virtual void onDisplay() = 0;
    virtual void onReshape(int width, int height);
    virtual void onMouseButton(int button, int state, int x, int y);
    virtual void onMouseMotion(int x, int y);
    virtual void onKeyboard(unsigned char key, int x, int y);

private:
    static void displayCallback();
    static void reshapeCallback(int width, int height);
    static void mouseCallback(int button, int state, int x, int y);
    static void motionCallback(int x, int y);
    static void keyboardCallback(unsigned char key, int x, int y);
    static void specialCallback(int key, int x, int y);

    static Canvas* activeInstance_;

    int width_;
    int height_;
    std::string title_;
    mutable bool pendingScreenshot_ = false;
    mutable std::string pendingScreenshotPath_;
};

}  // namespace articulus

#endif  // ARTICULUS_COMMON_CANVAS_H
