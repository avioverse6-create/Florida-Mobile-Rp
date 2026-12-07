#include <GLES3/gl3.h>
#include <jni.h>
#include <android/log.h>

namespace {
constexpr char kLogTag[] = "FloridaMobileRP";
int g_surfaceWidth = 0;
int g_surfaceHeight = 0;
}

extern "C" JNIEXPORT void JNICALL
Java_com_floridamobilerp_GameRenderer_nativeOnSurfaceCreated(JNIEnv*, jobject) {
    glClearColor(0.035F, 0.055F, 0.075F, 1.0F);
    glDisable(GL_DITHER);
    __android_log_print(ANDROID_LOG_INFO, kLogTag, "OpenGL ES renderer initialized");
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
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

extern "C" JNIEXPORT void JNICALL
Java_com_floridamobilerp_MainActivity_nativeTouch(
    JNIEnv*, jobject, jfloat x, jfloat y, jint action, jint pointerId) {
    // Touch input is forwarded here as the first step toward the on-screen HUD.
    // The HUD controller will map normalized screen coordinates to gameplay actions.
    (void)x;
    (void)y;
    (void)action;
    (void)pointerId;
}
