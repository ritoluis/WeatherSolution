package com.example.appweathersolutionconfig.ui

import androidx.compose.foundation.layout.*
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.automirrored.filled.ArrowBack
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.text.input.PasswordVisualTransformation
import androidx.compose.ui.text.input.VisualTransformation
import androidx.compose.ui.unit.dp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import com.example.appweathersolutionconfig.BleConfigClient
import com.example.appweathersolutionconfig.BleDevice
import com.example.appweathersolutionconfig.ConfigData

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun ConfigFormScreen(
    device: BleDevice,
    client: BleConfigClient,
    onBack: () -> Unit
) {
    val connectionState by client.connectionState.collectAsStateWithLifecycle()
    val logs by client.logs.collectAsStateWithLifecycle()
    val errorMessage by client.errorMessage.collectAsStateWithLifecycle()

    var wifiSsid by remember { mutableStateOf("") }
    var wifiPassword by remember { mutableStateOf("") }
    var mostrarPassword by remember { mutableStateOf(false) }

    var mqttServer by remember { mutableStateOf("ritoluis.duckdns.org") }
    var mqttPort by remember { mutableStateOf("1883") }
    var mqttUser by remember { mutableStateOf("SensorJardim") }
    var mqttPassword by remember { mutableStateOf("") }

    var apiHost by remember { mutableStateOf("ritoluis.duckdns.org") }
    var apiPort by remember { mutableStateOf("443") }
    var deviceId by remember { mutableStateOf("1") }

    var validacaoErro by remember { mutableStateOf<String?>(null) }

    // Ligar ao dispositivo ao entrar no ecrã
    LaunchedEffect(device.address) {
        client.connect(device.address)
    }

    Scaffold(
        topBar = {
            TopAppBar(
                title = { Text("Configurar ${device.name}") },
                navigationIcon = {
                    IconButton(onClick = {
                        client.disconnect()
                        onBack()
                    }) {
                        Icon(Icons.AutoMirrored.Filled.ArrowBack, contentDescription = "Voltar")
                    }
                }
            )
        }
    ) { padding ->
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .verticalScroll(rememberScrollState())
                .padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            // Estado da ligação
            StatusCard(connectionState, errorMessage)

            // Wi-Fi (obrigatório)
            Text("Wi-Fi", style = MaterialTheme.typography.titleMedium)
            OutlinedTextField(
                value = wifiSsid,
                onValueChange = { wifiSsid = it },
                label = { Text("SSID *") },
                singleLine = true,
                modifier = Modifier.fillMaxWidth(),
                enabled = connectionState == BleConfigClient.ConnectionState.READY
            )
            OutlinedTextField(
                value = wifiPassword,
                onValueChange = { wifiPassword = it },
                label = { Text("Password *") },
                singleLine = true,
                visualTransformation = if (mostrarPassword) VisualTransformation.None else PasswordVisualTransformation(),
                trailingIcon = {
                    TextButton(onClick = { mostrarPassword = !mostrarPassword }) {
                        Text(if (mostrarPassword) "Ocultar" else "Ver")
                    }
                },
                modifier = Modifier.fillMaxWidth(),
                enabled = connectionState == BleConfigClient.ConnectionState.READY
            )

            HorizontalDivider()

            // MQTT
            Text("MQTT", style = MaterialTheme.typography.titleMedium)
            OutlinedTextField(
                value = mqttServer,
                onValueChange = { mqttServer = it },
                label = { Text("Servidor") },
                singleLine = true,
                modifier = Modifier.fillMaxWidth(),
                enabled = connectionState == BleConfigClient.ConnectionState.READY
            )
            OutlinedTextField(
                value = mqttPort,
                onValueChange = { mqttPort = it.filter { c -> c.isDigit() } },
                label = { Text("Porta") },
                singleLine = true,
                keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number),
                modifier = Modifier.fillMaxWidth(),
                enabled = connectionState == BleConfigClient.ConnectionState.READY
            )
            OutlinedTextField(
                value = mqttUser,
                onValueChange = { mqttUser = it },
                label = { Text("Utilizador") },
                singleLine = true,
                modifier = Modifier.fillMaxWidth(),
                enabled = connectionState == BleConfigClient.ConnectionState.READY
            )
            OutlinedTextField(
                value = mqttPassword,
                onValueChange = { mqttPassword = it },
                label = { Text("Password") },
                singleLine = true,
                visualTransformation = PasswordVisualTransformation(),
                modifier = Modifier.fillMaxWidth(),
                enabled = connectionState == BleConfigClient.ConnectionState.READY
            )

            HorizontalDivider()

            // API
            Text("API", style = MaterialTheme.typography.titleMedium)
            OutlinedTextField(
                value = apiHost,
                onValueChange = { apiHost = it },
                label = { Text("Host") },
                singleLine = true,
                modifier = Modifier.fillMaxWidth(),
                enabled = connectionState == BleConfigClient.ConnectionState.READY
            )
            OutlinedTextField(
                value = apiPort,
                onValueChange = { apiPort = it.filter { c -> c.isDigit() } },
                label = { Text("Porta") },
                singleLine = true,
                keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number),
                modifier = Modifier.fillMaxWidth(),
                enabled = connectionState == BleConfigClient.ConnectionState.READY
            )

            HorizontalDivider()

            // Dispositivo
            Text("Dispositivo", style = MaterialTheme.typography.titleMedium)
            OutlinedTextField(
                value = deviceId,
                onValueChange = { deviceId = it.filter { c -> c.isDigit() } },
                label = { Text("Device ID") },
                singleLine = true,
                keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number),
                modifier = Modifier.fillMaxWidth(),
                enabled = connectionState == BleConfigClient.ConnectionState.READY
            )

            if (validacaoErro != null) {
                Text(
                    validacaoErro!!,
                    color = MaterialTheme.colorScheme.error,
                    style = MaterialTheme.typography.bodySmall
                )
            }

            Spacer(Modifier.height(8.dp))

            // Botões
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                OutlinedButton(
                    onClick = {
                        client.sendCancel()
                    },
                    enabled = connectionState == BleConfigClient.ConnectionState.READY,
                    modifier = Modifier.weight(1f)
                ) {
                    Text("Cancelar")
                }
                Button(
                    onClick = {
                        validacaoErro = null
                        val config = ConfigData(
                            wifiSsid = wifiSsid.trim(),
                            wifiPassword = wifiPassword,
                            mqttServer = mqttServer.trim(),
                            mqttPort = mqttPort.toIntOrNull() ?: 0,
                            mqttUser = mqttUser.trim(),
                            mqttPassword = mqttPassword,
                            apiHost = apiHost.trim(),
                            apiPort = apiPort.toIntOrNull() ?: 0,
                            deviceId = deviceId.toIntOrNull() ?: 0
                        )
                        val erro = config.validate()
                        if (erro != null) {
                            validacaoErro = erro
                        } else {
                            client.sendConfig(config.toJson())
                        }
                    },
                    enabled = connectionState == BleConfigClient.ConnectionState.READY,
                    modifier = Modifier.weight(2f)
                ) {
                    Text("Enviar configuração")
                }
            }

            // Logs
            if (logs.isNotEmpty()) {
                Spacer(Modifier.height(16.dp))
                Text("Logs do dispositivo", style = MaterialTheme.typography.titleMedium)
                Card(modifier = Modifier.fillMaxWidth()) {
                    Column(modifier = Modifier.padding(12.dp)) {
                        logs.takeLast(20).forEach { linha ->
                            Text(
                                linha,
                                style = MaterialTheme.typography.bodySmall,
                                modifier = Modifier.padding(vertical = 2.dp)
                            )
                        }
                    }
                }
            }
        }
    }
}

@Composable
private fun StatusCard(
    state: BleConfigClient.ConnectionState,
    error: String?
) {
    val (texto, cor) = when (state) {
        BleConfigClient.ConnectionState.DISCONNECTED -> "Desligado" to MaterialTheme.colorScheme.outline
        BleConfigClient.ConnectionState.CONNECTING -> "A ligar..." to MaterialTheme.colorScheme.primary
        BleConfigClient.ConnectionState.CONNECTED -> "Ligado" to MaterialTheme.colorScheme.primary
        BleConfigClient.ConnectionState.DISCOVERING_SERVICES -> "A descobrir serviços..." to MaterialTheme.colorScheme.primary
        BleConfigClient.ConnectionState.READY -> "Pronto" to MaterialTheme.colorScheme.primary
        BleConfigClient.ConnectionState.ERROR -> "Erro" to MaterialTheme.colorScheme.error
    }

    Card(
        modifier = Modifier.fillMaxWidth(),
        colors = CardDefaults.cardColors(containerColor = cor.copy(alpha = 0.1f))
    ) {
        Column(modifier = Modifier.padding(12.dp)) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                when (state) {
                    BleConfigClient.ConnectionState.CONNECTING,
                    BleConfigClient.ConnectionState.DISCOVERING_SERVICES -> {
                        CircularProgressIndicator(
                            modifier = Modifier.size(16.dp),
                            strokeWidth = 2.dp
                        )
                        Spacer(Modifier.width(8.dp))
                    }
                    else -> {}
                }
                Text(texto, color = cor, style = MaterialTheme.typography.bodyMedium)
            }
            if (error != null) {
                Spacer(Modifier.height(4.dp))
                Text(
                    error,
                    color = MaterialTheme.colorScheme.error,
                    style = MaterialTheme.typography.bodySmall
                )
            }
        }
    }
}