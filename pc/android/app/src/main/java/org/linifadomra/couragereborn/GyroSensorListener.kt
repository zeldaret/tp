package org.linifadomra.couragereborn

import android.content.Context
import android.hardware.Sensor
import android.hardware.SensorEvent
import android.hardware.SensorEventListener
import android.hardware.SensorManager

class GyroSensorListener(context: Context, private val overlay: TouchOverlayView) : SensorEventListener {

    private val sensorManager = context.getSystemService(Context.SENSOR_SERVICE) as SensorManager
    private val gyroSensor = sensorManager.getDefaultSensor(Sensor.TYPE_GYROSCOPE)
    private var lastTimestampNs = 0L

    fun start() {
        gyroSensor?.let {
            sensorManager.registerListener(this, it, SensorManager.SENSOR_DELAY_GAME)
        }
    }

    fun stop() {
        sensorManager.unregisterListener(this)
        lastTimestampNs = 0L
    }

    override fun onSensorChanged(event: SensorEvent) {
        if (event.sensor.type != Sensor.TYPE_GYROSCOPE) return

        val dt = if (lastTimestampNs != 0L) {
            (event.timestamp - lastTimestampNs) / 1_000_000_000f
        } else {
            0f
        }
        lastTimestampNs = event.timestamp

        if (dt > 0f) {
            overlay.feedGyro(event.values[0], event.values[1], dt)
        }
    }

    override fun onAccuracyChanged(sensor: Sensor, accuracy: Int) {}
}
