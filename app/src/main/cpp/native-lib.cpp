#include <GLES3/gl3.h>
#include <jni.h>
#include <android/asset_manager_jni.h>
#include <android/log.h>
#include <atomic>
#include <chrono>
#include <exception>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

#include "android_game_data.h"
#include "game_state.h"
#include "gles_model_cache.h"
#include "hud_renderer.h"
#include "model_cache.h"
#include "touch_controller.h"
#include "world_scene_renderer.h"

namespace {
constexpr char kLogTag[] = "FloridaMobileRP";
std::atomic<int> g_surfaceWidth{0};
std::atomic<int> g_surfaceHeight{0};
florida::GameState g_gameState{};
florida::TouchController g_touchController{};
std::mutex g_gameStateMutex;
std::unique_ptr<florida::platform::AndroidGameData> g_gameData;
std::unique_ptr<florida::assets::ModelCache> g_modelCache;
std::unique_ptr<florida::render::GlesModelCache> g_gpuCache;
std::thread g_dataLoadThread;
std::atomic<bool> g_dataLoadFinished{false};
florida::render::WorldSceneRenderer g_sceneRenderer{};
florida::render::HudRenderer g_hudRenderer{};
auto g_previousFrame = std::chrono::steady_clock::now();
}

extern "C" JNIEXPORT void JNICALL
Java_com_floridamobilerp_GameRenderer_nativeOnSurfaceCreated(
    JNIEnv* env,jobject,jobject javaAssetManager) {
    glClearColor(0.035F, 0.055F, 0.075F, 1.0F);
    glDisable(GL_DITHER);
    glEnable(GL_DEPTH_TEST);

    // GLES resources belong to the previous context and must be released
    // while this context is current before the cache is recreated.
    if(g_gpuCache)g_gpuCache->reset();
    else g_gpuCache=std::make_unique<florida::render::GlesModelCache>(192);
    g_hudRenderer.reset();

    if(!g_gameData) {
        g_gameData=std::make_unique<florida::platform::AndroidGameData>();
        auto* manager=AAssetManager_fromJava(env,javaAssetManager);
        auto* data=g_gameData.get();
        g_dataLoadFinished.store(false,std::memory_order_relaxed);
        g_dataLoadThread=std::thread([manager,data] {
            florida::platform::GameDataLoadReport report;
            std::string error;
            try {
                if(data->load(manager,report,&error)) {
                    g_modelCache=std::make_unique<florida::assets::ModelCache>(
                        data->archives(),2,256);
                    __android_log_print(ANDROID_LOG_INFO,kLogTag,
                        "Packaged game data loaded: %zu IMG, %zu IDE, %zu IPL, %zu placements",
                        report.archivesLoaded,report.ideFilesParsed,report.iplFilesParsed,
                        report.placements);
                } else {
                    __android_log_print(ANDROID_LOG_WARN,kLogTag,
                        "World data not ready: %s",error.c_str());
                    for(const auto& warning:report.warnings)
                        __android_log_print(ANDROID_LOG_WARN,kLogTag,"%s",warning.c_str());
                }
            } catch(const std::exception& exception) {
                __android_log_print(ANDROID_LOG_ERROR,kLogTag,
                    "Game data loading exception: %s",exception.what());
            } catch(...) {
                __android_log_print(ANDROID_LOG_ERROR,kLogTag,
                    "Unknown exception during game data loading");
            }
            g_dataLoadFinished.store(true,std::memory_order_release);
        });
    }

    g_previousFrame=std::chrono::steady_clock::now();
    __android_log_print(ANDROID_LOG_INFO,kLogTag,
        "Gameplay state initialized; starting cash: $%d",
        g_gameState.hud().money);
}

extern "C" JNIEXPORT void JNICALL
Java_com_floridamobilerp_GameRenderer_nativeOnSurfaceChanged(
    JNIEnv*, jobject, jint width, jint height) {
    g_surfaceWidth=width;
    g_surfaceHeight=height;
    glViewport(0,0,width,height);
}

extern "C" JNIEXPORT void JNICALL
Java_com_floridamobilerp_GameRenderer_nativeOnDrawFrame(JNIEnv*, jobject) {
    const auto now=std::chrono::steady_clock::now();
    const float dt=std::chrono::duration<float>(now-g_previousFrame).count();
    g_previousFrame=now;

    florida::CameraState camera;
    florida::PlayerState player;
    florida::HudState hud;
    {
        std::lock_guard lock(g_gameStateMutex);
        g_gameState.update(dt);
        camera=g_gameState.camera();
        player=g_gameState.player();
        hud=g_gameState.hud();
    }

    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    if(g_dataLoadFinished.load(std::memory_order_acquire)&&g_dataLoadThread.joinable())
        g_dataLoadThread.join();
    if(g_dataLoadFinished.load(std::memory_order_acquire)&&
       g_gameData&&g_gameData->ready()&&g_modelCache&&g_gpuCache&&
       g_surfaceWidth>0&&g_surfaceHeight>0) {
        g_sceneRenderer.render(g_gameData->database(),g_gameData->streamer(),
            g_gameData->resolver(),*g_modelCache,*g_gpuCache,camera,player,
            g_surfaceWidth,g_surfaceHeight,2,12000);
    }
    if(g_gameData&&g_gameData->ready()&&g_hudRenderer.setRadarAtlas(
        g_gameData->radarAtlasWidth(),g_gameData->radarAtlasHeight(),
        g_gameData->radarAtlasRgba())) { /* uploaded once on GL thread */ }
    g_hudRenderer.draw(hud,player,g_surfaceWidth.load(),g_surfaceHeight.load());
}

extern "C" JNIEXPORT void JNICALL
Java_com_floridamobilerp_MainActivity_nativeTouch(
    JNIEnv*, jobject, jfloat x, jfloat y, jint action, jint pointerId) {
    if(g_surfaceWidth<=0||g_surfaceHeight<=0)return;
    const float nx=x/static_cast<float>(g_surfaceWidth);
    const float ny=y/static_cast<float>(g_surfaceHeight);
    g_touchController.setViewport(g_surfaceWidth.load(),g_surfaceHeight.load());
    std::lock_guard lock(g_gameStateMutex);
    switch(action) {
        case 0: case 5:
            g_touchController.pointerDown(pointerId,nx,ny,g_gameState);break;
        case 1: case 6:
            g_touchController.pointerUp(pointerId,g_gameState);break;
        case 2:
            g_touchController.pointerMove(pointerId,nx,ny,g_gameState);break;
        case 3:
            g_touchController.cancelAll(g_gameState);break;
        default:break;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_com_floridamobilerp_MainActivity_nativeShutdown(JNIEnv*,jobject) {
    if(g_dataLoadThread.joinable())g_dataLoadThread.join();
    g_modelCache.reset();
    g_gameData.reset();
    g_dataLoadFinished.store(false,std::memory_order_release);
}
