package com.example.appweathersolutionconfig

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.platform.LocalContext
import androidx.navigation.compose.NavHost
import androidx.navigation.compose.composable
import androidx.navigation.compose.rememberNavController
import com.example.appweathersolutionconfig.ui.ConfigFormScreen
import com.example.appweathersolutionconfig.ui.ScanScreen
import com.example.appweathersolutionconfig.ui.theme.AppWeatherSolutionConfigTheme

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        setContent {
            AppWeatherSolutionConfigTheme {
                AppNavigation()
            }
        }
    }
}

@Composable
fun AppNavigation() {
    val navController = rememberNavController()
    val context = LocalContext.current

    // Guardar o dispositivo selecionado entre ecrãs
    var dispositivoSelecionado by remember { mutableStateOf<BleDevice?>(null) }

    // Guardar o cliente BLE para não o recriar a cada recomposição
    var bleClient by remember { mutableStateOf<BleConfigClient?>(null) }

    NavHost(navController = navController, startDestination = "scan") {
        composable("scan") {
            ScanScreen(
                onDeviceSelected = { device ->
                    dispositivoSelecionado = device
                    // Desligar cliente anterior, se existir
                    bleClient?.disconnect()
                    bleClient = BleConfigClient(context)
                    navController.navigate("config")
                }
            )
        }

        composable("config") {
            val device = dispositivoSelecionado
            val client = bleClient

            if (device == null || client == null) {
                // Caso de segurança: se algo falhar, volta ao scan
                navController.popBackStack()
            } else {
                ConfigFormScreen(
                    device = device,
                    client = client,
                    onBack = {
                        client.disconnect()
                        navController.popBackStack()
                    }
                )
            }
        }
    }
}