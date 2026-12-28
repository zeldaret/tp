package org.linifadomra.couragereborn

import java.io.IOException
import java.net.HttpURLConnection
import java.net.URL

object ReportUploader {

    private const val CONNECT_TIMEOUT_MS = 10_000
    private const val READ_TIMEOUT_MS = 30_000
    private const val CHUNK_BYTES = 64 * 1024

    fun upload(url: String, contentType: String, body: ByteArray, status: IntArray, onSent: (Long, Long) -> Boolean): ByteArray {
        val connection = URL(url).openConnection() as HttpURLConnection
        return try {
            connection.requestMethod = "POST"
            connection.doOutput = true
            connection.connectTimeout = CONNECT_TIMEOUT_MS
            connection.readTimeout = READ_TIMEOUT_MS
            connection.setRequestProperty("Content-Type", contentType)
            connection.setRequestProperty("User-Agent", "CourageReborn")
            connection.setFixedLengthStreamingMode(body.size)
            sendBody(connection, body, onSent)

            val code = connection.responseCode
            val stream = if (code in 200..299) connection.inputStream else connection.errorStream
            val answer = stream?.use { it.readBytes() } ?: ByteArray(0)
            status[0] = code
            answer
        } catch (error: IOException) {
            status[0] = 0
            (error.message ?: "network error").toByteArray()
        } finally {
            connection.disconnect()
        }
    }

    private fun sendBody(connection: HttpURLConnection, body: ByteArray, onSent: (Long, Long) -> Boolean) {
        connection.outputStream.use { output ->
            var sent = 0
            while (sent < body.size) {
                val size = minOf(CHUNK_BYTES, body.size - sent)
                output.write(body, sent, size)
                sent += size
                if (!onSent(sent.toLong(), body.size.toLong())) throw IOException("transfer canceled")
            }
        }
    }
}
