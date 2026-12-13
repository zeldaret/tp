package org.linifadomra.couragereborn

import android.content.Context
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.RectF
import android.os.Build
import android.view.Choreographer
import android.view.MotionEvent
import android.view.View
import android.view.WindowInsets
import kotlin.math.abs
import kotlin.math.sqrt

class TouchOverlayView(context: Context) : View(context) {

    private val paint = Paint(Paint.ANTI_ALIAS_FLAG)
    private val glyphPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.WHITE
        textAlign = Paint.Align.CENTER
        isFakeBoldText = true
    }
    private val chipPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.argb(153, 38, 38, 38)
    }
    private val thumbPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.argb(217, 255, 255, 255)
    }

    private val rectBuf = FloatArray(4)
    private val controlIdBuf = IntArray(1)
    private val bitmaps = HashMap<Int, Bitmap?>()

    private val alphaById = HashMap<Int, Float>()
    private val stickByTouch = HashMap<Int, Int>()
    private val pressedByTouch = HashMap<Int, Int>()
    private val thumbPos = HashMap<Int, FloatArray>()

    private var dpadHidden = true
    private var dpadToggle: RectF? = null
    private var toggleBtn: RectF? = null
    private var state = 3
    private var lastTouchMs = System.nanoTime() / 1_000_000L
    private var overlayAlpha = 1.0f
    private var wasEmpty = true

    private val frameCallback = object : Choreographer.FrameCallback {
        override fun doFrame(frameTimeNanos: Long) {
            if (isAttachedToWindow) {
                step()
                Choreographer.getInstance().postFrameCallback(this)
            }
        }
    }

    init {
        setWillNotDraw(false)
        isFocusable = false
    }

    override fun onAttachedToWindow() {
        super.onAttachedToWindow()
        Choreographer.getInstance().postFrameCallback(frameCallback)
    }

    override fun onDetachedFromWindow() {
        Choreographer.getInstance().removeFrameCallback(frameCallback)
        super.onDetachedFromWindow()
    }

    override fun onSizeChanged(w: Int, h: Int, oldw: Int, oldh: Int) {
        super.onSizeChanged(w, h, oldw, oldh)
        pushScreenSize()
    }

    override fun onApplyWindowInsets(insets: WindowInsets): WindowInsets {
        pushScreenSize(insets)
        return super.onApplyWindowInsets(insets)
    }

    private fun pushScreenSize(insets: WindowInsets? = rootWindowInsets) {
        var l = 0f
        var t = 0f
        var r = 0f
        var b = 0f
        if (insets != null && Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            val cut = insets.getInsets(WindowInsets.Type.displayCutout())
            l = cut.left.toFloat()
            t = cut.top.toFloat()
            r = cut.right.toFloat()
            b = cut.bottom.toFloat()
        }
        val margin = 16f * resources.displayMetrics.density
        nativeSetScreenSize(
            width.toFloat(), height.toFloat(),
            l + margin, t + margin, r + margin, b + margin
        )
        dpadToggle = null
    }

    private fun assetNameFor(controlId: Int): String? = when (controlId) {
        CTRL_LSTICK, CTRL_CSTICK -> "analog_stick_bg_1.png"
        CTRL_A -> "gamecube_button_color_a.png"
        CTRL_B -> "gamecube_button_color_b.png"
        CTRL_X -> "gamecube_button_x.png"
        CTRL_Y -> "gamecube_button_y.png"
        CTRL_Z -> "gamecube_button_z.png"
        CTRL_START -> "gamecube_button_start.png"
        CTRL_LTRIG -> "gamecube_trigger_l.png"
        CTRL_RTRIG -> "gamecube_trigger_r.png"
        else -> null
    }

    private fun glyphFor(controlId: Int): String? = when (controlId) {
        CTRL_BACK -> "☰"
        CTRL_DPAD_UP -> "↑"
        CTRL_DPAD_DOWN -> "↓"
        CTRL_DPAD_LEFT -> "←"
        CTRL_DPAD_RIGHT -> "→"
        else -> null
    }

    private fun baseAlphaFor(controlId: Int): Float = when (controlId) {
        CTRL_LTRIG, CTRL_RTRIG -> 0.55f
        CTRL_LSTICK, CTRL_CSTICK -> 0.7f
        else -> 0.85f
    }

    private fun isDpad(controlId: Int): Boolean =
        controlId == CTRL_DPAD_UP || controlId == CTRL_DPAD_DOWN ||
        controlId == CTRL_DPAD_LEFT || controlId == CTRL_DPAD_RIGHT

    private fun bitmapFor(controlId: Int): Bitmap? = bitmaps.getOrPut(controlId) {
        val name = assetNameFor(controlId) ?: return@getOrPut null
        try {
            context.assets.open("touch/$name").use { BitmapFactory.decodeStream(it) }
        } catch (e: Exception) {
            null
        }
    }

    private fun step() {
        state = nativeGetState()
        val visible = nativeIsVisible()
        if (!visible) {
            if (overlayAlpha != 0f) {
                overlayAlpha = 0f
                invalidate()
            }
            return
        }

        val count = nativeGetControlCount()
        var lstickActive = false
        var cstickActive = false
        for (cid in stickByTouch.values) {
            if (cid == CTRL_LSTICK) lstickActive = true
            if (cid == CTRL_CSTICK) cstickActive = true
        }

        for (i in 0 until count) {
            nativeGetControlRect(i, rectBuf, controlIdBuf)
            val cid = controlIdBuf[0]
            var target = baseAlphaFor(cid)
            if (state == 1) target = 0f
            else {
                if (cid == CTRL_LSTICK && !lstickActive) target = 0f
                if (cid == CTRL_CSTICK && !cstickActive) target = 0f
                if (isDpad(cid) && dpadHidden) target = 0f
            }
            if (pressedByTouch.containsValue(cid)) target *= 0.45f
            val cur = alphaById[cid] ?: 0f
            alphaById[cid] = cur + (target - cur) * 0.25f
        }

        val empty = stickByTouch.isEmpty() && pressedByTouch.isEmpty()
        if (empty && !wasEmpty) nativeResetState()
        wasEmpty = empty

        val idleMs = (System.nanoTime() / 1_000_000L) - lastTouchMs
        val targetOverlay = if (idleMs > IDLE_FADE_AFTER_MS && empty) IDLE_ALPHA else 1.0f
        overlayAlpha =
            if (abs(overlayAlpha - targetOverlay) > 0.005f)
                overlayAlpha + (targetOverlay - overlayAlpha) * 0.15f
            else targetOverlay

        invalidate()
    }

    override fun onDraw(canvas: Canvas) {
        super.onDraw(canvas)
        if (!nativeIsVisible() || overlayAlpha <= 0.01f) return

        val count = nativeGetControlCount()
        var dpadCenterX = 0f
        var haveDpad = false

        for (i in 0 until count) {
            nativeGetControlRect(i, rectBuf, controlIdBuf)
            val cid = controlIdBuf[0]
            val a = (alphaById[cid] ?: 0f) * overlayAlpha
            if (cid == CTRL_DPAD_DOWN) {
                dpadCenterX = rectBuf[0] + rectBuf[2] * 0.5f
                haveDpad = true
            }
            if (a <= 0.01f) continue

            val dst = RectF(rectBuf[0], rectBuf[1], rectBuf[0] + rectBuf[2], rectBuf[1] + rectBuf[3])
            val bmp = bitmapFor(cid)
            if (bmp != null) {
                paint.alpha = (a * 255f).toInt().coerceIn(0, 255)
                canvas.drawBitmap(bmp, null, dst, paint)
            } else {
                val glyph = glyphFor(cid) ?: continue
                chipPaint.alpha = (a * 153f).toInt().coerceIn(0, 255)
                canvas.drawRoundRect(dst, 12f, 12f, chipPaint)
                glyphPaint.alpha = (a * 255f).toInt().coerceIn(0, 255)
                glyphPaint.textSize = dst.height() * 0.6f
                canvas.drawText(
                    glyph, dst.centerX(),
                    dst.centerY() - (glyphPaint.descent() + glyphPaint.ascent()) * 0.5f,
                    glyphPaint
                )
            }

            if (cid == CTRL_LSTICK || cid == CTRL_CSTICK) {
                val pos = thumbPos[cid] ?: continue
                thumbPaint.alpha = (a * 217f).toInt().coerceIn(0, 255)
                canvas.drawCircle(pos[0], pos[1], rectBuf[2] * 0.225f, thumbPaint)
            }
        }

        if (haveDpad && state != 1) {
            var chip = dpadToggle
            if (chip == null) {
                val w = 56f * resources.displayMetrics.density * 0.6f
                val h = 28f * resources.displayMetrics.density * 0.6f
                val y = paddingTop + 8f
                chip = RectF(dpadCenterX - w / 2f, y, dpadCenterX + w / 2f, y + h)
                dpadToggle = chip
            }
            chipPaint.alpha = (overlayAlpha * 153f).toInt().coerceIn(0, 255)
            canvas.drawRoundRect(chip, 8f, 8f, chipPaint)
            glyphPaint.alpha = (overlayAlpha * 255f).toInt().coerceIn(0, 255)
            glyphPaint.textSize = chip.height() * 0.55f
            canvas.drawText(
                "D-PAD", chip.centerX(),
                chip.centerY() - (glyphPaint.descent() + glyphPaint.ascent()) * 0.5f,
                glyphPaint
            )
        }

        if (state == 1 || state == 2) {
            val btn = toggleButtonRect()
            toggleBtn = btn
            val a = overlayAlpha
            chipPaint.alpha = (a * 204f).toInt().coerceIn(0, 255)
            canvas.drawCircle(btn.centerX(), btn.centerY(), btn.width() * 0.5f, chipPaint)
            glyphPaint.alpha = (a * 255f).toInt().coerceIn(0, 255)
            glyphPaint.textSize = btn.height() * 0.55f
            canvas.drawText(
                if (state == 1) "+" else "-",
                btn.centerX(),
                btn.centerY() - (glyphPaint.descent() + glyphPaint.ascent()) * 0.5f,
                glyphPaint
            )
        } else {
            toggleBtn = null
        }
    }

    private fun toggleButtonRect(): RectF {
        val density = resources.displayMetrics.density
        val size = 44f * density
        val margin = 12f * density
        return RectF(width - size - margin, margin, width - margin, size + margin)
    }

    private fun hitControlFor(x: Float, y: Float, menuOpen: Boolean): Int {
        val count = nativeGetControlCount()
        for (i in 0 until count) {
            nativeGetControlRect(i, rectBuf, controlIdBuf)
            val cid = controlIdBuf[0]
            if (cid == CTRL_LSTICK || cid == CTRL_CSTICK) continue
            if (isDpad(cid) && dpadHidden) continue
            if (x >= rectBuf[0] && x <= rectBuf[0] + rectBuf[2] &&
                y >= rectBuf[1] && y <= rectBuf[1] + rectBuf[3]) return cid
        }
        if (menuOpen) return NO_CONTROL
        return if (x < width * 0.5f) CTRL_LSTICK else CTRL_CSTICK
    }

    private fun clampThumb(cid: Int, x: Float, y: Float) {
        val count = nativeGetControlCount()
        for (i in 0 until count) {
            nativeGetControlRect(i, rectBuf, controlIdBuf)
            if (controlIdBuf[0] != cid) continue
            val radius = rectBuf[2] * 0.5f
            val cx = rectBuf[0] + radius
            val cy = rectBuf[1] + radius
            var dx = x - cx
            var dy = y - cy
            val len = sqrt(dx * dx + dy * dy)
            if (len > radius && len > 0f) {
                dx = dx / len * radius
                dy = dy / len * radius
            }
            thumbPos[cid] = floatArrayOf(cx + dx, cy + dy)
            return
        }
    }

    override fun onTouchEvent(event: MotionEvent): Boolean {
        if (!nativeIsVisible()) return false
        if (state == 0) return false
        val menuOpen = nativeIsMenuOpen()
        lastTouchMs = System.nanoTime() / 1_000_000L

        val actionIndex = event.actionIndex
        val touchId = event.getPointerId(actionIndex)
        val x = event.getX(actionIndex)
        val y = event.getY(actionIndex)

        when (event.actionMasked) {
            MotionEvent.ACTION_DOWN, MotionEvent.ACTION_POINTER_DOWN -> {
                val chip = dpadToggle
                if (chip != null && state != 1 && chip.contains(x, y)) {
                    dpadHidden = !dpadHidden
                    return true
                }
                val btn = toggleBtn
                if (btn != null && btn.contains(x, y)) {
                    nativeToggleUserForced()
                    return true
                }
                if (state == 1) return !menuOpen
                val hit = hitControlFor(x, y, menuOpen)
                if (hit == NO_CONTROL) return false
                nativeTouchDown(touchId, x, y)
                if (hit == CTRL_LSTICK || hit == CTRL_CSTICK) {
                    if (!stickByTouch.containsValue(hit)) {
                        stickByTouch[touchId] = hit
                        clampThumb(hit, x, y)
                    }
                } else {
                    pressedByTouch[touchId] = hit
                }
            }
            MotionEvent.ACTION_MOVE -> {
                for (i in 0 until event.pointerCount) {
                    val id = event.getPointerId(i)
                    val px = event.getX(i)
                    val py = event.getY(i)
                    nativeTouchMove(id, px, py)
                    stickByTouch[id]?.let { clampThumb(it, px, py) }
                }
            }
            MotionEvent.ACTION_UP, MotionEvent.ACTION_POINTER_UP,
            MotionEvent.ACTION_CANCEL -> {
                nativeTouchUp(touchId)
                stickByTouch.remove(touchId)?.let { thumbPos.remove(it) }
                pressedByTouch.remove(touchId)
            }
        }
        return true
    }

    fun feedGyro(rx: Float, ry: Float, dt: Float) {
        nativeFeedGyro(rx, ry, dt)
    }

    private external fun nativeSetScreenSize(
        w: Float, h: Float, safeL: Float, safeT: Float, safeR: Float, safeB: Float
    )
    private external fun nativeTouchDown(touchId: Int, x: Float, y: Float)
    private external fun nativeTouchMove(touchId: Int, x: Float, y: Float)
    private external fun nativeTouchUp(touchId: Int)
    private external fun nativeResetState()
    private external fun nativeFeedGyro(rx: Float, ry: Float, dt: Float)
    private external fun nativeGetControlCount(): Int
    private external fun nativeGetControlRect(idx: Int, outRect: FloatArray, outControlId: IntArray)
    private external fun nativeIsVisible(): Boolean
    private external fun nativeGetState(): Int
    private external fun nativeIsMenuOpen(): Boolean
    private external fun nativeToggleUserForced()

    companion object {
        private const val NO_CONTROL = -1
        private const val CTRL_LSTICK = 0
        private const val CTRL_CSTICK = 1
        private const val CTRL_A = 2
        private const val CTRL_B = 3
        private const val CTRL_X = 4
        private const val CTRL_Y = 5
        private const val CTRL_Z = 6
        private const val CTRL_START = 7
        private const val CTRL_BACK = 8
        private const val CTRL_LTRIG = 9
        private const val CTRL_RTRIG = 10
        private const val CTRL_DPAD_UP = 11
        private const val CTRL_DPAD_DOWN = 12
        private const val CTRL_DPAD_LEFT = 13
        private const val CTRL_DPAD_RIGHT = 14

        private const val IDLE_FADE_AFTER_MS = 2000L
        private const val IDLE_ALPHA = 0.3f
    }
}
