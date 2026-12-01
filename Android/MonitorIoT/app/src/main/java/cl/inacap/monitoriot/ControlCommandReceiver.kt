package cl.inacap.monitoriot

import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.util.Log
import java.net.HttpURLConnection
import java.net.URL
import java.net.URLEncoder
import java.util.concurrent.Executors

class ControlCommandReceiver : BroadcastReceiver() {
    override fun onReceive(context: Context, intent: Intent) {
        if (intent.action != "cl.inacap.monitoriot.SET_CONTROL") return

        val mode = intent.getStringExtra("mode") ?: "AUTO"
        val fan = intent.getStringExtra("fan")
        val boardUrl = context.getSharedPreferences("monitoriot", Context.MODE_PRIVATE)
            .getString("board_url", "http://192.168.4.11")!!

        val pending = goAsync()
        Executors.newSingleThreadExecutor().execute {
            try {
                val query = buildList {
                    add("mode=${enc(mode)}")
                    if (fan != null) add("fan=${enc(fan)}")
                }.joinToString("&")

                val connection = URL("$boardUrl/control?$query")
                    .openConnection() as HttpURLConnection
                connection.connectTimeout = 3000
                connection.readTimeout = 3000
                connection.requestMethod = "GET"

                val code = connection.responseCode
                val body = (if (code in 200..299) connection.inputStream else connection.errorStream)
                    .bufferedReader().use { it.readText() }

                Log.i("HZB", "timeline command mode=$mode fan=${fan ?: "UNCHANGED"} http=$code")
                Log.i("HZB", "timeline response $body")
                connection.disconnect()
            } catch (e: Exception) {
                Log.e("HZB", "timeline command failed ${e.message}")
            } finally {
                pending.finish()
            }
        }
    }

    private fun enc(value: String) = URLEncoder.encode(value, "UTF-8")
}
