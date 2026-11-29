
package com.example.appweathersolutionexternal

import androidx.compose.foundation.layout.*
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.unit.dp

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun ConfigScreen(onSaved: () -> Unit) {
    val context = LocalContext.current
    var url by remember { mutableStateOf(Prefs.getUrl(context)) }
    var token by remember { mutableStateOf(Prefs.getToken(context)) }

    Scaffold(
        topBar = { TopAppBar(title = { Text("Configuração da API") }) }
    ) { padding ->
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            OutlinedTextField(
                value = url,
                onValueChange = { url = it },
                label = { Text("URL da API") },
                placeholder = { Text("https://ritoluis.duckdns.org") },
                singleLine = true,
                modifier = Modifier.fillMaxWidth()
            )

            OutlinedTextField(
                value = token,
                onValueChange = { token = it },
                label = { Text("Token Bearer") },
                placeholder = { Text("eyJhbGciOi...") },
                singleLine = true,
                keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Text),
                modifier = Modifier.fillMaxWidth()
            )

            Button(
                onClick = {
                    Prefs.save(context, url.trim(), token.trim())
                    onSaved()
                },
                modifier = Modifier.fillMaxWidth()
            ) {
                Text("Guardar")
            }
        }
    }
}