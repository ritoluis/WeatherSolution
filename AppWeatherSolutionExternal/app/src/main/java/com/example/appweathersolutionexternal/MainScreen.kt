package com.example.appweathersolutionexternal


import androidx.compose.foundation.layout.*
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Settings
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.unit.dp
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun MainScreen(onOpenConfig: () -> Unit) {
    val context = LocalContext.current
    val scope = rememberCoroutineScope()
    var result by remember { mutableStateOf<ApiResult?>(null) }
    var loading by remember { mutableStateOf(false) }

    val url = Prefs.getUrl(context)
    val token = Prefs.getToken(context)

    Scaffold(
        topBar = {
            TopAppBar(
                title = { Text("Teste da API") },
                actions = {
                    IconButton(onClick = onOpenConfig) {
                        Icon(Icons.Default.Settings, contentDescription = "Configuração")
                    }
                }
            )
        }
    ) { padding ->
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(16.dp)
        ) {
            Text("URL: $url", style = MaterialTheme.typography.bodySmall)
            Text(
                "Token: ${if (token.length > 20) token.take(20) + "..." else token}",
                style = MaterialTheme.typography.bodySmall
            )

            Button(
                onClick = {
                    scope.launch {
                        loading = true
                        result = withContext(Dispatchers.IO) {
                            ApiClient.testConnection(url, token)
                        }
                        loading = false
                    }
                },
                enabled = !loading,
                modifier = Modifier.fillMaxWidth()
            ) {
                Text("Testar ligação")
            }

            Button(
                onClick = {
                    scope.launch {
                        loading = true
                        result = withContext(Dispatchers.IO) {
                            ApiClient.getYesterdayTemperature(url, token)
                        }
                        loading = false
                    }
                },
                enabled = !loading,
                modifier = Modifier.fillMaxWidth()
            ) {
                Text("Obter temperatura de ontem")
            }

            if (loading) {
                Box(modifier = Modifier.fillMaxWidth(), contentAlignment = Alignment.Center) {
                    CircularProgressIndicator()
                }
            }

            result?.let { r ->
                Card(
                    modifier = Modifier.fillMaxWidth(),
                    colors = CardDefaults.cardColors(
                        containerColor = if (r.success)
                            MaterialTheme.colorScheme.primaryContainer
                        else
                            MaterialTheme.colorScheme.errorContainer
                    )
                ) {
                    Column(modifier = Modifier.padding(16.dp)) {
                        Text(r.message, style = MaterialTheme.typography.bodyLarge)
                        r.temperature?.let {
                            Spacer(Modifier.height(8.dp))
                            Text(
                                "Temperatura: $it °C",
                                style = MaterialTheme.typography.headlineMedium
                            )
                        }
                    }
                }
            }
        }
    }
}