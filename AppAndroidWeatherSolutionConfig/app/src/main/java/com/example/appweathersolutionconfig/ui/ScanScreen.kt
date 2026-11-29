package com.example.appweathersolutionconfig.ui

import android.Manifest
import android.os.Build
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Bluetooth
import androidx.compose.material.icons.filled.Refresh
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import com.example.appweathersolutionconfig.BleDevice
import com.example.appweathersolutionconfig.BleScanner

/**
 * Ecrã de scan BLE.
 * Lista os dispositivos PROV-Sensor* encontrados e permite selecionar um.
 */
@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun ScanScreen(
    onDeviceSelected: (BleDevice) -> Unit
) {
    val context = LocalContext.current
    val scanner = remember { BleScanner(context) }

    val devices by scanner.devices.collectAsStateWithLifecycle()
    val isScanning by scanner.isScanning.collectAsStateWithLifecycle()

    var permissionDenied by remember { mutableStateOf(false) }

    val permissionLauncher = rememberLauncherForActivityResult(
        ActivityResultContracts.RequestMultiplePermissions()
    ) { resultado ->
        val todasConcedidas = resultado.values.all { it }
        permissionDenied = !todasConcedidas
        if (todasConcedidas) {
            scanner.startScan()
        }
    }

    // Pedir permissões ao entrar no ecrã
    LaunchedEffect(Unit) {
        if (!scanner.hasPermissions()) {
            permissionLauncher.launch(scanner.requiredPermissions())
        } else {
            scanner.startScan()
        }
    }

    // Parar o scan quando o ecrã é fechado
    DisposableEffect(Unit) {
        onDispose { scanner.stopScan() }
    }

    Scaffold(
        topBar = {
            TopAppBar(
                title = { Text("Escolher dispositivo") },
                actions = {
                    IconButton(
                        onClick = { scanner.startScan() },
                        enabled = !isScanning && scanner.hasPermissions()
                    ) {
                        Icon(Icons.Default.Refresh, contentDescription = "Procurar novamente")
                    }
                }
            )
        }
    ) { padding ->
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .padding(16.dp)
        ) {
            if (permissionDenied) {
                Card(
                    modifier = Modifier.fillMaxWidth(),
                    colors = CardDefaults.cardColors(
                        containerColor = MaterialTheme.colorScheme.errorContainer
                    )
                ) {
                    Column(modifier = Modifier.padding(16.dp)) {
                        Text(
                            "Permissões de Bluetooth necessárias",
                            fontWeight = FontWeight.Bold
                        )
                        Spacer(Modifier.height(8.dp))
                        Text(
                            "A app precisa de permissão para procurar e ligar a dispositivos BLE. " +
                                    "Concede as permissões nas definições do Android."
                        )
                        Spacer(Modifier.height(8.dp))
                        Button(
                            onClick = {
                                permissionLauncher.launch(scanner.requiredPermissions())
                            }
                        ) {
                            Text("Tentar novamente")
                        }
                    }
                }
                Spacer(Modifier.height(16.dp))
            }

            if (!scanner.isBluetoothEnabled()) {
                Card(
                    modifier = Modifier.fillMaxWidth(),
                    colors = CardDefaults.cardColors(
                        containerColor = MaterialTheme.colorScheme.errorContainer
                    )
                ) {
                    Text(
                        "Bluetooth desligado. Liga o Bluetooth para continuar.",
                        modifier = Modifier.padding(16.dp)
                    )
                }
                Spacer(Modifier.height(16.dp))
            }

            if (isScanning) {
                Row(
                    verticalAlignment = Alignment.CenterVertically,
                    modifier = Modifier.padding(bottom = 16.dp)
                ) {
                    CircularProgressIndicator(modifier = Modifier.size(24.dp))
                    Spacer(Modifier.width(12.dp))
                    Text("A procurar dispositivos...")
                }
            }

            if (devices.isEmpty() && !isScanning) {
                Box(
                    modifier = Modifier.fillMaxSize(),
                    contentAlignment = Alignment.Center
                ) {
                    Column(horizontalAlignment = Alignment.CenterHorizontally) {
                        Icon(
                            Icons.Default.Bluetooth,
                            contentDescription = null,
                            modifier = Modifier.size(64.dp),
                            tint = MaterialTheme.colorScheme.outline
                        )
                        Spacer(Modifier.height(8.dp))
                        Text(
                            "Nenhum dispositivo encontrado",
                            style = MaterialTheme.typography.titleMedium
                        )
                        Spacer(Modifier.height(4.dp))
                        Text(
                            "Pressiona o botão de configuração no dispositivo e tenta novamente.",
                            style = MaterialTheme.typography.bodySmall,
                            color = MaterialTheme.colorScheme.outline
                        )
                    }
                }
            } else {
                LazyColumn(
                    verticalArrangement = Arrangement.spacedBy(8.dp)
                ) {
                    items(devices) { device ->
                        DeviceItem(device) { onDeviceSelected(device) }
                    }
                }
            }
        }
    }
}

@Composable
private fun DeviceItem(device: BleDevice, onClick: () -> Unit) {
    Card(
        modifier = Modifier
            .fillMaxWidth()
            .clickable(onClick = onClick)
    ) {
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .padding(16.dp),
            verticalAlignment = Alignment.CenterVertically
        ) {
            Icon(
                Icons.Default.Bluetooth,
                contentDescription = null,
                tint = MaterialTheme.colorScheme.primary
            )
            Spacer(Modifier.width(12.dp))
            Column(modifier = Modifier.weight(1f)) {
                Text(device.name, fontWeight = FontWeight.Medium)
                Text(
                    device.address,
                    style = MaterialTheme.typography.bodySmall,
                    color = MaterialTheme.colorScheme.outline
                )
            }
        }
    }
}