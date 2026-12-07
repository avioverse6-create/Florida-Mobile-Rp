#include <GLES3/gl3.h>
#include <jni.h>
#include <android/log.h>

#include <chrono>

#include "game_state.h"
#include "touch_controller.h"

namespace {
constexpr char kLogTag[] = "FloridaMobileRP";
int g_surfaceWidth = 0;
int g_surfaceHeight = 0;
florida::GameState g_gameState{};
florida::TouchController g_touchController{};
auto g_previousFrame = std::chrono::steady_clock::now();
}

extern "C" JNIEXPORT void JNICALL
Java_com_floridamobilerp_GameRenderer_nativeOnSurfaceCreated(JNIEnv*, jobject) {
    glClearColor(0.035F, 0.055F, 0.075F, 1.0F);
    glDisable(GL_DITHER);
    glEnable(GL_DEPTH_TEST);
    g_previousFrame = std::chrono::steady_clock::now();
    __android_log_print(ANDROID_LOG_INFO, kLogTag,
                        "Native gameplay state initialized; starting cash: $%d",
                        g_gameState.hud().money);
}

extern "C" JNIEXPORT void JNICALL
Java_com_floridamobilerp_GameRenderer_nativeOnSurfaceChanged(
    JNIEnv*, jobject, jint width, jint height) {
    g_surfaceWidth = width;
    g_surfaceHeight = height;
    glViewport(0, 0, width, height);
}

extern "C" JNIEXPORT void JNICALL
Java_com_floridamobilerp_GameRenderer_nativeOnDrawFrame(JNIEnv*, jobject) {
    const auto now = std::chrono::steady_clock::now();
    const float deltaSeconds = std::chrono::duration<float>(now - g_previousFrame).count();
    g_previousFrame = now;
    g_gameState.update(deltaSeconds);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

extern "C" JNIEXPORT void JNICALL
Java_com_floridamobilerp_MainActivity_nativeTouch(
    JNIEnv*, jobject, jfloat x, jfloat y, jint action, jint pointerId) {
    if (g_surfaceWidth <= 0 || g_surfaceHeight <= 0) return;
    const float nx = x / static_cast<float>(g_surfaceWidth);
    const float ny = y / static_cast<float>(g_surfaceHeight);

    // Android MotionEvent: DOWN=0, UP=1, MOVE=2, CANCEL=3,
    // POINTER_DOWN=5, POINTER_UP=6.
    switch (action) {
        case 0:
        case 5:
            g_touchController.pointerDown(pointerId, nx, ny, g_gameState);
            break;
        case 1:
        case 6:
            g_touchController.pointerUp(pointerId, g_gameState);
            break;
        case 2:
            g_touchController.pointerMove(pointerId, nx, ny, g_gameState);
            break;
        case 3:
            g_touchController.cancelAll(g_gameState);
            break;
        default:
            break;
    }
}
