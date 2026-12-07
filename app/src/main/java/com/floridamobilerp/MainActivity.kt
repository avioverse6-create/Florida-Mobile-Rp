package com.floridamobilerp

import android.app.Activity
import android.content.Context
import android.content.res.AssetManager
import android.opengl.GLSurfaceView
import android.os.Bundle
import android.view.MotionEvent
import android.view.View
import android.view.WindowManager
import javax.microedition.khronos.egl.EGLConfig
import javax.microedition.khronos.opengles.GL10

class MainActivity : Activity() {
    private lateinit var gameView: GameSurfaceView

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        @Suppress("DEPRECATION")
        window.decorView.systemUiVisibility = (
            View.SYSTEM_UI_FLAG_FULLSCREEN
                or View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                or View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                or View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                or View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                or View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
        )
        gameView = GameSurfaceView(this)
        setContentView(gameView)
    }

    override fun onPause() {
        if (::gameView.isInitialized) gameView.onPause()
        super.onPause()
    }

    override fun onResume() {
        super.onResume()
        if (::gameView.isInitialized) gameView.onResume()
    }

    override fun onDestroy() {
        if (::gameView.isInitialized) gameView.onPause()
        nativeShutdown()
        super.onDestroy()
    }

    override fun dispatchTouchEvent(event: MotionEvent): Boolean {
        if (::gameView.isInitialized && event.pointerCount > 0) {
            val action = event.actionMasked
            when (action) {
                MotionEvent.ACTION_DOWN, MotionEvent.ACTION_POINTER_DOWN,
                MotionEvent.ACTION_UP, MotionEvent.ACTION_POINTER_UP -> {
                    val index = event.actionIndex
                    nativeTouch(event.getX(index), event.getY(index), action,
                        event.getPointerId(index))
                }
                MotionEvent.ACTION_MOVE -> {
                    for (index in 0 until event.pointerCount) {
                        nativeTouch(event.getX(index), event.getY(index),
                            MotionEvent.ACTION_MOVE, event.getPointerId(index))
                    }
                }
                MotionEvent.ACTION_CANCEL -> nativeTouch(0f, 0f, action, -1)
            }
        }
        return super.dispatchTouchEvent(event)
    }

    private external fun nativeTouch(x: Float, y: Float, action: Int, pointerId: Int)
    private external fun nativeShutdown()

    companion object {
        init {
            System.loadLibrary("florida_native")
        }
    }
}

private class GameSurfaceView(context: Context) : GLSurfaceView(context) {
    init {
        setEGLContextClientVersion(3)
        preserveEGLContextOnPause = true
        setRenderer(GameRenderer(context.assets))
        renderMode = RENDERMODE_CONTINUOUSLY
    }
}

private class GameRenderer(private val assets: AssetManager) : GLSurfaceView.Renderer {
    override fun onSurfaceCreated(gl: GL10?, config: EGLConfig?) {
        nativeOnSurfaceCreated(assets)
    }

    override fun onSurfaceChanged(gl: GL10?, width: Int, height: Int) {
        nativeOnSurfaceChanged(width, height)
    }

    override fun onDrawFrame(gl: GL10?) {
        nativeOnDrawFrame()
    }

    private external fun nativeOnSurfaceCreated(assets: AssetManager)
    private external fun nativeOnSurfaceChanged(width: Int, height: Int)
    private external fun nativeOnDrawFrame()
}
