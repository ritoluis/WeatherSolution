package com.example.appweathersolutionconfig

import org.json.JSONObject

/**
 * Modelo de configuração enviado ao ESP32 via BLE.
 * O JSON gerado por toJson() tem de coincidir com o que o firmware espera.
 */
data class ConfigData(
    val wifiSsid: String = "",
    val wifiPassword: String = "",
    val mqttServer: String = "ritoluis.duckdns.org",
    val mqttPort: Int = 1883,
    val mqttUser: String = "SensorJardim",
    val mqttPassword: String = "",
    val apiHost: String = "ritoluis.duckdns.org",
    val apiPort: Int = 443,
    val deviceId: Int = 1
) {
    /**
     * Converte para o JSON esperado pelo ESP32.
     *
     * Estrutura:
     * {
     *   "wifi":   { "ssid": "...", "password": "..." },
     *   "mqtt":   { "server": "...", "port": 1883, "user": "...", "password": "..." },
     *   "api":    { "host": "...", "port": 443 },
     *   "deviceId": 1
     * }
     */
    fun toJson(): String {
        val wifi = JSONObject().apply {
            put("ssid", wifiSsid)
            put("password", wifiPassword)
        }
        val mqtt = JSONObject().apply {
            put("server", mqttServer)
            put("port", mqttPort)
            put("user", mqttUser)
            put("password", mqttPassword)
        }
        val api = JSONObject().apply {
            put("host", apiHost)
            put("port", apiPort)
        }
        val root = JSONObject().apply {
            put("wifi", wifi)
            put("mqtt", mqtt)
            put("api", api)
            put("deviceId", deviceId)
        }
        return root.toString()
    }

    /**
     * Validação mínima antes de enviar.
     * Só a Wi-Fi é obrigatória; os restantes campos têm valores por defeito.
     */
    fun validate(): String? {
        if (wifiSsid.isBlank()) return "Wi-Fi SSID é obrigatório"
        if (wifiPassword.isBlank()) return "Wi-Fi password é obrigatória"
        if (mqttServer.isBlank()) return "MQTT server é obrigatório"
        if (mqttPort !in 1..65535) return "MQTT port inválido"
        if (apiHost.isBlank()) return "API host é obrigatório"
        if (apiPort !in 1..65535) return "API port inválido"
        if (deviceId <= 0) return "Device ID inválido"
        return null
    }
}