package com.example.appweathersolutionconfig

import android.Manifest
import android.annotation.SuppressLint
import android.bluetooth.BluetoothAdapter
import android.bluetooth.BluetoothManager
import android.bluetooth.le.BluetoothLeScanner
import android.bluetooth.le.ScanCallback
import android.bluetooth.le.ScanResult
import android.bluetooth.le.ScanSettings
import android.content.Context
import android.content.pm.PackageManager
import android.os.Build
import android.os.Handler
import android.os.Looper
import androidx.core.content.ContextCompat
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow

/**
 * Resultado de um dispositivo encontrado no scan.
 */
data class BleDevice(
    val name: String,
    val address: String
)

/**
 * Scanner de dispositivos BLE.
 * Filtra apenas dispositivos cujo nome começa por "PROV-Sensor".
 */
class BleScanner(private val context: Context) {

    private val bluetoothManager: BluetoothManager? =
        context.getSystemService(Context.BLUETOOTH_SERVICE) as? BluetoothManager

    private val bluetoothAdapter: BluetoothAdapter? = bluetoothManager?.adapter
    private var scanner: BluetoothLeScanner? = null

    private val _devices = MutableStateFlow<List<BleDevice>>(emptyList())
    val devices: StateFlow<List<BleDevice>> = _devices

    private val _isScanning = MutableStateFlow(false)
    val isScanning: StateFlow<Boolean> = _isScanning

    private val handler = Handler(Looper.getMainLooper())
    private var stopScanRunnable: Runnable? = null

    /**
     * Verifica se as permissões de BLE estão concedidas.
     */
    fun hasPermissions(): Boolean {
        return if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
            ContextCompat.checkSelfPermission(
                context, Manifest.permission.BLUETOOTH_SCAN
            ) == PackageManager.PERMISSION_GRANTED &&
                    ContextCompat.checkSelfPermission(
                        context, Manifest.permission.BLUETOOTH_CONNECT
                    ) == PackageManager.PERMISSION_GRANTED
        } else {
            ContextCompat.checkSelfPermission(
                context, Manifest.permission.ACCESS_FINE_LOCATION
            ) == PackageManager.PERMISSION_GRANTED
        }
    }

    /**
     * Permissões que têm de ser pedidas ao utilizador.
     */
    fun requiredPermissions(): Array<String> {
        return if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
            arrayOf(
                Manifest.permission.BLUETOOTH_SCAN,
                Manifest.permission.BLUETOOTH_CONNECT
            )
        } else {
            arrayOf(Manifest.permission.ACCESS_FINE_LOCATION)
        }
    }

    /**
     * Verifica se o Bluetooth está ligado.
     */
    fun isBluetoothEnabled(): Boolean = bluetoothAdapter?.isEnabled == true

    /**
     * Inicia o scan por 15 segundos.
     */
    @SuppressLint("MissingPermission")
    fun startScan() {
        if (!hasPermissions()) return
        if (bluetoothAdapter == null || !bluetoothAdapter.isEnabled) return

        scanner = bluetoothAdapter.bluetoothLeScanner ?: return

        _devices.value = emptyList()
        _isScanning.value = true

        val settings = ScanSettings.Builder()
            .setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY)
            .build()

        scanner?.startScan(null, settings, scanCallback)

        // Parar automaticamente após 15 segundos
        stopScanRunnable = Runnable { stopScan() }
        handler.postDelayed(stopScanRunnable!!, 15000)
    }

    /**
     * Para o scan.
     */
    @SuppressLint("MissingPermission")
    fun stopScan() {
        stopScanRunnable?.let { handler.removeCallbacks(it) }
        stopScanRunnable = null

        try {
            scanner?.stopScan(scanCallback)
        } catch (_: Exception) {
            // Ignorar se o scanner já estiver parado
        }

        _isScanning.value = false
    }

    private val scanCallback = object : ScanCallback() {
        @SuppressLint("MissingPermission")
        override fun onScanResult(callbackType: Int, result: ScanResult?) {
            val device = result?.device ?: return
            val name = device.name ?: result.scanRecord?.deviceName ?: return

            // Filtra apenas dispositivos PROV-Sensor*
            if (!name.startsWith("PROV-Sensor")) return

            val address = device.address ?: return
            val novo = BleDevice(name = name, address = address)

            val atual = _devices.value
            if (atual.none { it.address == address }) {
                _devices.value = atual + novo
            }
        }

        override fun onScanFailed(errorCode: Int) {
            _isScanning.value = false
        }
    }
}