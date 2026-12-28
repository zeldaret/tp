package org.linifadomra.couragereborn

import android.content.ActivityNotFoundException
import android.content.Intent
import android.os.Bundle
import android.widget.RelativeLayout
import org.libsdl.app.SDLActivity
import java.io.File
import java.io.FileOutputStream

class MainActivity : SDLActivity() {

    private var touchOverlayView: TouchOverlayView? = null
    private var gyroListener: GyroSensorListener? = null

    override fun getLibraries(): Array<String> {
        return arrayOf("CourageReborn")
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        syncBundledAssets()
        super.onCreate(savedInstanceState)

        val overlay = TouchOverlayView(this)
        touchOverlayView = overlay
        (getContentView() as? RelativeLayout)?.addView(
            overlay,
            RelativeLayout.LayoutParams(
                RelativeLayout.LayoutParams.MATCH_PARENT,
                RelativeLayout.LayoutParams.MATCH_PARENT
            )
        )

        gyroListener = GyroSensorListener(this, overlay)
    }

    override fun onResume() {
        super.onResume()
        gyroListener?.start()
    }

    override fun onPause() {
        gyroListener?.stop()
        super.onPause()
    }

    fun openIsoPicker() {
        runOnUiThread {
            val intent = Intent(Intent.ACTION_OPEN_DOCUMENT).apply {
                addCategory(Intent.CATEGORY_OPENABLE)
                type = "*/*"
            }
            try {
                startActivityForResult(intent, ISO_PICK_REQUEST)
            } catch (e: ActivityNotFoundException) {
                nativeNotifyIsoPicked(null)
            }
        }
    }

    @Deprecated("Deprecated in Java")
    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        if (requestCode != ISO_PICK_REQUEST) {
            super.onActivityResult(requestCode, resultCode, data)
            return
        }

        val uri = data?.data
        if (resultCode != RESULT_OK || uri == null) {
            nativeNotifyIsoPicked(null)
            return
        }

        val fd = try {
            contentResolver.openFileDescriptor(uri, "r")?.detachFd()
        } catch (e: Exception) {
            null
        }
        nativeNotifyIsoPicked(fd?.let { "fd:$it" })
    }

    private external fun nativeNotifyIsoPicked(path: String?)

    fun uploadReport(url: String, contentType: String, body: ByteArray, progress: Long, status: IntArray): ByteArray {
        return ReportUploader.upload(url, contentType, body, status) { sent, total -> nativeReportSent(progress, sent, total) }
    }

    private external fun nativeReportSent(progress: Long, sent: Long, total: Long): Boolean

    private fun syncBundledAssets() {
        val stamp = File(filesDir, ".assets_stamp")
        val version = try {
            packageManager.getPackageInfo(packageName, 0).lastUpdateTime.toString()
        } catch (e: Exception) {
            "0"
        }

        if (stamp.exists() && stamp.readText() == version) {
            return
        }

        for (dir in ASSET_DIRS) {
            val dest = File(filesDir, dir)
            dest.deleteRecursively()
            copyAssetTree(dir, dest)
        }
        stamp.writeText(version)
    }

    private fun copyAssetTree(assetPath: String, dest: File) {
        val children = try {
            assets.list(assetPath)
        } catch (e: Exception) {
            null
        } ?: return

        if (children.isEmpty()) {
            dest.parentFile?.mkdirs()
            assets.open(assetPath).use { input ->
                FileOutputStream(dest).use { output -> input.copyTo(output) }
            }
            return
        }

        dest.mkdirs()
        for (child in children) {
            copyAssetTree("$assetPath/$child", File(dest, child))
        }
    }

    companion object {
        private val ASSET_DIRS = arrayOf("touch", "ui")
        private const val ISO_PICK_REQUEST = 0x150
    }
}
