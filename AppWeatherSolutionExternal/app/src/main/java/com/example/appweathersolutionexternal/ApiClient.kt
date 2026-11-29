
package com.example.appweathersolutionexternal

import okhttp3.OkHttpClient
import okhttp3.Request
import java.util.concurrent.TimeUnit

data class ApiResult(
    val success: Boolean,
    val message: String,
    val temperature: Double? = null
)

object ApiClient {
    private val client = OkHttpClient.Builder()
        .connectTimeout(10, TimeUnit.SECONDS)
        .readTimeout(10, TimeUnit.SECONDS)
        .build()

    // Testa se a API está online e o token é válido.
    // Usa o endpoint /api/public/temperature/yesterday (agente externo).
    fun testConnection(baseUrl: String, token: String): ApiResult {
        return try {
            val url = baseUrl.trimEnd('/') + "/api/public/temperature/yesterday"
            val request = Request.Builder()
                .url(url)
                .addHeader("Authorization", "Bearer $token")
                .build()

            client.newCall(request).execute().use { response ->
                when (response.code) {
                    200 -> ApiResult(true, "API online e token válido. Há leitura para ontem.")
                    404 -> {
                        // A API respondeu: está online e o token é válido.
                        // O 404 só significa que não há leitura para ontem.
                        ApiResult(true, "API online e token válido. (Sem leitura para ontem — 404, mas a ligação está OK.)")
                    }
                    401 -> ApiResult(false, "Token inválido ou expirado (401).")
                    403 -> ApiResult(false, "Token sem permissão para este endpoint (403).")
                    else -> ApiResult(false, "Erro HTTP ${response.code}: ${response.message}")
                }
            }
        } catch (e: Exception) {
            ApiResult(false, "Falha de rede: ${e.message}")
        }
    }

    // Obtém a temperatura do dia anterior.
    fun getYesterdayTemperature(baseUrl: String, token: String): ApiResult {
        return try {
            val url = baseUrl.trimEnd('/') + "/api/public/temperature/yesterday"
            val request = Request.Builder()
                .url(url)
                .addHeader("Authorization", "Bearer $token")
                .build()

            client.newCall(request).execute().use { response ->
                val body = response.body?.string() ?: ""
                when (response.code) {
                    200 -> {
                        // Parse simples do JSON: {"date":"...","averageTemperature":21.5}
                        val tempRegex = """"averageTemperature"\s*:\s*([0-9.]+)""".toRegex()
                        val match = tempRegex.find(body)
                        val temp = match?.groupValues?.get(1)?.toDoubleOrNull()
                        if (temp != null) {
                            ApiResult(true, "Temperatura obtida.", temp)
                        } else {
                            ApiResult(false, "Resposta inválida: $body")
                        }
                    }
                    401 -> ApiResult(false, "Token inválido (401).")
                    403 -> ApiResult(false, "Sem permissão (403).")
                    404 -> ApiResult(false, "Sem leitura para ontem (404).")
                    else -> ApiResult(false, "Erro HTTP ${response.code}")
                }
            }
        } catch (e: Exception) {
            ApiResult(false, "Falha de rede: ${e.message}")
        }
    }
}
