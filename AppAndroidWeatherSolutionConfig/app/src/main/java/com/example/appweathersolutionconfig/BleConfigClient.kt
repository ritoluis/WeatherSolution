package com.example.appweathersolutionconfig

import android.Manifest
import android.annotation.SuppressLint
import android.bluetooth.BluetoothDevice
import android.bluetooth.BluetoothGatt
import android.bluetooth.BluetoothGattCallback
import android.bluetooth.BluetoothGattCharacteristic
import android.bluetooth.BluetoothGattDescriptor
import android.bluetooth.BluetoothManager
import android.bluetooth.BluetoothProfile
import android.bluetooth.BluetoothStatusCodes
import android.content.Context
import android.content.pm.PackageManager
import android.os.Build
import android.util.Log
import androidx.core.content.ContextCompat
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import java.util.UUID

/**
 * Cliente BLE para configuração do ESP32.
 *
 * Liga-se a um dispositivo PROV-Sensor*, descobre o serviço de provisionamento,
 * subscreve a característica de logs (notify) e escreve o JSON na característica
 * de configuração.
 */
class BleConfigClient(private val context: Context) {

    companion object {
        private const val TAG = "BleConfigClient"

        val SERVICE_UUID: UUID = UUID.fromString("0000A001-0000-1000-8000-00805F9B34FB")
        val CHAR_CONFIG_UUID: UUID = UUID.fromString("0000A002-0000-1000-8000-00805F9B34FB")
        val CHAR_LOG_UUID: UUID = UUID.fromString("0000A003-0000-1000-8000-00805F9B34FB")
        val CHAR_CANCEL_UUID: UUID = UUID.fromString("0000A004-0000-1000-8000-00805F9B34FB")

        val CCCD_UUID: UUID = UUID.fromString("00002902-0000-1000-8000-00805F9B34FB")
    }

    /**
     * Estado da ligação, para a UI observar.
     */
    enum class ConnectionState {
        DISCONNECTED,
        CONNECTING,
        CONNECTED,
        DISCOVERING_SERVICES,
        READY,
        ERROR
    }

    private val bluetoothManager: BluetoothManager? =
        context.getSystemService(Context.BLUETOOTH_SERVICE) as? BluetoothManager

    private var bluetoothGatt: BluetoothGatt? = null

    private val _connectionState = MutableStateFlow(ConnectionState.DISCONNECTED)
    val connectionState: StateFlow<ConnectionState> = _connectionState

    private val _logs = MutableStateFlow<List<String>>(emptyList())
    val logs: StateFlow<List<String>> = _logs

    private val _errorMessage = MutableStateFlow<String?>(null)
    val errorMessage: StateFlow<String?> = _errorMessage

    private var charConfig: BluetoothGattCharacteristic? = null
    private var charLog: BluetoothGattCharacteristic? = null
    private var charCancel: BluetoothGattCharacteristic? = null

    /**
     * Liga-se ao dispositivo. O endereço MAC é o que o scan devolveu.
     */
    @SuppressLint("MissingPermission")
    fun connect(address: String) {
        if (!hasPermissions()) {
            _errorMessage.value = "Permissões BLE não concedidas"
            _connectionState.value = ConnectionState.ERROR
            return
        }

        val adapter = bluetoothManager?.adapter
        if (adapter == null || !adapter.isEnabled) {
            _errorMessage.value = "Bluetooth desligado"
            _connectionState.value = ConnectionState.ERROR
            return
        }

        val device: BluetoothDevice = try {
            adapter.getRemoteDevice(address)
        } catch (e: IllegalArgumentException) {
            _errorMessage.value = "Endereço inválido: $address"
            _connectionState.value = ConnectionState.ERROR
            return
        }

        _connectionState.value = ConnectionState.CONNECTING
        _errorMessage.value = null
        adicionarLog("A ligar a $address...")

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.M) {
            bluetoothGatt = device.connectGatt(context, false, gattCallback, BluetoothDevice.TRANSPORT_LE)
        } else {
            bluetoothGatt = device.connectGatt(context, false, gattCallback)
        }
    }

    /**
     * Desliga do dispositivo.
     */
    @SuppressLint("MissingPermission")
    fun disconnect() {
        bluetoothGatt?.let {
            try {
                it.disconnect()
                it.close()
            } catch (_: Exception) {}
        }
        bluetoothGatt = null
        _connectionState.value = ConnectionState.DISCONNECTED
        adicionarLog("Desligado")
    }

    /**
     * Envia o JSON de configuração.
     * Só funciona se o estado for READY.
     */
    @SuppressLint("MissingPermission")
    fun sendConfig(json: String): Boolean {
        val gatt = bluetoothGatt ?: return false
        val characteristic = charConfig ?: return false

        if (_connectionState.value != ConnectionState.READY) {
            _errorMessage.value = "A ligação ainda não está pronta"
            return false
        }

        val bytes = json.toByteArray(Charsets.UTF_8)
        val chunkSize = 18  // era 20 — margem de segurança para o stack Samsung

        return try {
            for (i in bytes.indices step chunkSize) {
                val end = minOf(i + chunkSize, bytes.size)
                val chunk = bytes.copyOfRange(i, end)

                val ok = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
                    gatt.writeCharacteristic(
                        characteristic,
                        chunk,
                        BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT
                    ) == BluetoothStatusCodes.SUCCESS
                } else {
                    @Suppress("DEPRECATION")
                    characteristic.value = chunk
                    @Suppress("DEPRECATION")
                    characteristic.writeType = BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT
                    @Suppress("DEPRECATION")
                    gatt.writeCharacteristic(characteristic)
                }

                if (!ok) {
                    adicionarLog("Falha no bloco ${i / chunkSize + 1}")
                    return false
                }

                // Dar tempo ao rádio entre pacotes (Samsung precisa de mais)
                Thread.sleep(150)  // era 50
            }

            adicionarLog("JSON enviado (${bytes.size} bytes em ${(bytes.size + chunkSize - 1) / chunkSize} pacotes)")
            true
        } catch (e: Exception) {
            _errorMessage.value = "Erro ao enviar: ${e.message}"
            false
        }
    }

    /**
     * Envia o comando de cancelamento.
     */
    @SuppressLint("MissingPermission")
    fun sendCancel(): Boolean {
        val gatt = bluetoothGatt ?: return false
        val characteristic = charCancel ?: return false

        if (_connectionState.value != ConnectionState.READY) return false

        return try {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
                gatt.writeCharacteristic(
                    characteristic,
                    "cancel".toByteArray(Charsets.UTF_8),
                    BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT
                ) == BluetoothGatt.GATT_SUCCESS
            } else {
                @Suppress("DEPRECATION")
                characteristic.value = "cancel".toByteArray(Charsets.UTF_8)
                @Suppress("DEPRECATION")
                gatt.writeCharacteristic(characteristic)
            }
        } catch (_: Exception) {
            false
        }
    }

    // ============================================================
    // GATT CALLBACK
    // ============================================================

    private val gattCallback = object : BluetoothGattCallback() {

        @SuppressLint("MissingPermission")
        override fun onConnectionStateChange(gatt: BluetoothGatt, status: Int, newState: Int) {
            if (status != BluetoothGatt.GATT_SUCCESS) {
                _errorMessage.value = "Erro GATT: status=$status"
                _connectionState.value = ConnectionState.ERROR
                adicionarLog("Erro GATT: status=$status")
                return
            }

            when (newState) {
                BluetoothProfile.STATE_CONNECTED -> {
                    _connectionState.value = ConnectionState.DISCOVERING_SERVICES
                    adicionarLog("Ligado. A descobrir serviços...")
                    gatt.discoverServices()
                }
                BluetoothProfile.STATE_DISCONNECTED -> {
                    _connectionState.value = ConnectionState.DISCONNECTED
                    adicionarLog("Desligado pelo dispositivo")
                }
            }
        }

        @SuppressLint("MissingPermission")
        override fun onServicesDiscovered(gatt: BluetoothGatt, status: Int) {
            if (status != BluetoothGatt.GATT_SUCCESS) {
                _errorMessage.value = "Descoberta de serviços falhou: status=$status"
                _connectionState.value = ConnectionState.ERROR
                return
            }

            val service = gatt.getService(SERVICE_UUID)
            if (service == null) {
                _errorMessage.value = "Serviço de provisionamento não encontrado"
                _connectionState.value = ConnectionState.ERROR
                return
            }

            charConfig = service.getCharacteristic(CHAR_CONFIG_UUID)
            charLog = service.getCharacteristic(CHAR_LOG_UUID)
            charCancel = service.getCharacteristic(CHAR_CANCEL_UUID)

            if (charConfig == null) {
                _errorMessage.value = "Característica de configuração não encontrada"
                _connectionState.value = ConnectionState.ERROR
                return
            }

            // Ativar notificações na característica de logs
            charLog?.let { logChar ->
                gatt.setCharacteristicNotification(logChar, true)
                val descriptor = logChar.getDescriptor(CCCD_UUID)
                if (descriptor != null) {
                    if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
                        gatt.writeDescriptor(
                            descriptor,
                            BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE
                        )
                    } else {
                        @Suppress("DEPRECATION")
                        descriptor.value = BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE
                        @Suppress("DEPRECATION")
                        gatt.writeDescriptor(descriptor)
                    }
                }
            }

            _connectionState.value = ConnectionState.READY
            adicionarLog("Pronto para enviar configuração")
        }

        override fun onCharacteristicWrite(
            gatt: BluetoothGatt,
            characteristic: BluetoothGattCharacteristic,
            status: Int
        ) {
            if (status == BluetoothGatt.GATT_SUCCESS) {
                adicionarLog("Escrita confirmada pelo dispositivo")
            } else {
                _errorMessage.value = "Falha na escrita: status=$status"
            }
        }

        @Deprecated("Deprecated in API 33")
        override fun onCharacteristicChanged(
            gatt: BluetoothGatt,
            characteristic: BluetoothGattCharacteristic
        ) {
            handleNotification(characteristic)
        }

        override fun onCharacteristicChanged(
            gatt: BluetoothGatt,
            characteristic: BluetoothGattCharacteristic,
            value: ByteArray
        ) {
            handleNotification(characteristic, value)
        }
    }

    private fun handleNotification(
        characteristic: BluetoothGattCharacteristic,
        value: ByteArray? = null
    ) {
        if (characteristic.uuid != CHAR_LOG_UUID) return

        val bytes = value ?: @Suppress("DEPRECATION") characteristic.value ?: return
        val mensagem = String(bytes, Charsets.UTF_8)
        adicionarLog(mensagem)
    }

    // ============================================================
    // UTILITÁRIOS
    // ============================================================

    private fun adicionarLog(mensagem: String) {
        Log.d(TAG, mensagem)
        _logs.value = _logs.value + mensagem
    }

    fun clearLogs() {
        _logs.value = emptyList()
    }

    private fun hasPermissions(): Boolean {
        return if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
            ContextCompat.checkSelfPermission(
                context, Manifest.permission.BLUETOOTH_CONNECT
            ) == PackageManager.PERMISSION_GRANTED
        } else {
            ContextCompat.checkSelfPermission(
                context, Manifest.permission.ACCESS_FINE_LOCATION
            ) == PackageManager.PERMISSION_GRANTED
        }
    }
}