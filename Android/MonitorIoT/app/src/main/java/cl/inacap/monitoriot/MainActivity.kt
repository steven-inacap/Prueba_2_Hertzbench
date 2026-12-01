package cl.inacap.monitoriot

import android.Manifest
import android.app.Activity
import android.content.Intent
import android.content.pm.PackageManager
import android.os.Build
import android.os.Bundle
import android.util.Log
import android.view.Gravity
import android.widget.Button
import android.widget.LinearLayout
import android.widget.TextView
import java.net.HttpURLConnection
import java.net.URL
import java.net.URLEncoder
import java.util.concurrent.Executors

class MainActivity : Activity() {
    private val executor = Executors.newSingleThreadExecutor()
    private lateinit var statusText: TextView
    private var boardUrl = "http://192.168.4.11"

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        boardUrl = intent.getStringExtra("board_url")
            ?: getSharedPreferences("monitoriot", MODE_PRIVATE)
                .getString("board_url", "http://192.168.4.11")!!

        getSharedPreferences("monitoriot", MODE_PRIVATE)
            .edit().putString("board_url", boardUrl).apply()

        buildUi()
        requestLocalNetworkPermissionIfNeeded()
    }

    private fun buildUi() {
        val layout = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER_HORIZONTAL
            setPadding(28, 28, 28, 28)
        }

        val title = TextView(this).apply {
            text = "MonitorIoT — Control del ventilador"
            textSize = 22f
        }

        statusText = TextView(this).apply {
            text = "Conectando con $boardUrl"
            textSize = 16f
            setPadding(0, 24, 0, 24)
        }

        fun addButton(label: String, mode: String, fan: String? = null) {
            layout.addView(Button(this).apply {
                text = label
                setOnClickListener { sendControl(mode, fan, null) }
            })
        }

        layout.addView(title)
        layout.addView(statusText)
        addButton("Ventilador ON (manual)", "MANUAL", "ON")
        addButton("Ventilador OFF (manual)", "MANUAL", "OFF")
        addButton("Modo automático", "AUTO")
        layout.addView(Button(this).apply {
            text = "Actualizar estado"
            setOnClickListener { refreshStatus() }
        })

        setContentView(layout)
    }

    private fun requestLocalNetworkPermissionIfNeeded() {
        // Android 17 / API 37 requires ACCESS_LOCAL_NETWORK at runtime.
        if (Build.VERSION.SDK_INT >= 37 &&
            checkSelfPermission("android.permission.ACCESS_LOCAL_NETWORK") !=
            PackageManager.PERMISSION_GRANTED
        ) {
            requestPermissions(
                arrayOf("android.permission.ACCESS_LOCAL_NETWORK"),
                3701
            )
        } else {
            refreshStatus()
        }
    }

    override fun onRequestPermissionsResult(
        requestCode: Int,
        permissions: Array<out String>,
        grantResults: IntArray
    ) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults)
        if (requestCode == 3701 &&
            grantResults.isNotEmpty() &&
            grantResults[0] == PackageManager.PERMISSION_GRANTED
        ) {
            refreshStatus()
        } else if (requestCode == 3701) {
            statusText.text = "Permiso de red local denegado"
            Log.e("HZB", "local network permission denied")
        }
    }

    private fun refreshStatus() {
        executor.execute {
            try {
                val response = request("$boardUrl/status")
                Log.i("HZB", "status ok 200 $response")
                runOnUiThread { statusText.text = response }
            } catch (e: Exception) {
                Log.e("HZB", "status error ${e.message}")
                runOnUiThread { statusText.text = "Sin conexión: ${e.message}" }
            }
        }
    }

    private fun sendControl(mode: String, fan: String?, threshold: String?) {
        executor.execute {
            try {
                val query = buildList {
                    add("mode=${enc(mode)}")
                    if (fan != null) add("fan=${enc(fan)}")
                    if (threshold != null) add("threshold=${enc(threshold)}")
                }.joinToString("&")

                val response = request("$boardUrl/control?$query")
                Log.i("HZB", "command sent mode=$mode fan=${fan ?: "UNCHANGED"}")
                Log.i("HZB", "status ok 200 $response")
                runOnUiThread { statusText.text = response }
            } catch (e: Exception) {
                Log.e("HZB", "command error ${e.message}")
                runOnUiThread { statusText.text = "Error de comando: ${e.message}" }
            }
        }
    }

    private fun request(address: String): String {
        val connection = (URL(address).openConnection() as HttpURLConnection).apply {
            requestMethod = "GET"
            connectTimeout = 3000
            readTimeout = 3000
        }
        return try {
            val code = connection.responseCode
            val body = (if (code in 200..299) connection.inputStream else connection.errorStream)
                .bufferedReader().use { it.readText() }
            if (code !in 200..299) error("HTTP $code: $body")
            body
        } finally {
            connection.disconnect()
        }
    }

    private fun enc(value: String) = URLEncoder.encode(value, "UTF-8")

    override fun onNewIntent(intent: Intent) {
        super.onNewIntent(intent)
        intent.getStringExtra("board_url")?.let { boardUrl = it }
        refreshStatus()
    }

    override fun onDestroy() {
        executor.shutdownNow()
        super.onDestroy()
    }
}
