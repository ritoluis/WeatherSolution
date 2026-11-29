
package com.example.appweathersolutionexternal

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.compose.runtime.*
import com.example.appweathersolutionexternal.ui.theme.AppWeatherSolutionExternalTheme

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        setContent {
            AppWeatherSolutionExternalTheme {
                var showConfig by remember { mutableStateOf(false) }

                if (showConfig) {
                    ConfigScreen(onSaved = { showConfig = false })
                } else {
                    MainScreen(onOpenConfig = { showConfig = true })
                }
            }
        }
    }
}