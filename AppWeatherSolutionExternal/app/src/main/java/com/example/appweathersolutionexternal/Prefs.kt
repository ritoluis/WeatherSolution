
package com.example.appweathersolutionexternal

import android.content.Context

object Prefs {
    private const val PREFS_NAME = "api_config"
    private const val KEY_URL = "api_url"
    private const val KEY_TOKEN = "api_token"

    fun save(context: Context, url: String, token: String) {
        context.getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE)
            .edit()
            .putString(KEY_URL, url)
            .putString(KEY_TOKEN, token)
            .apply()
    }

    fun getUrl(context: Context): String =
        context.getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE)
            .getString(KEY_URL, "https://ritoluis.duckdns.org") ?: ""

    fun getToken(context: Context): String =
        context.getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE)
            .getString(KEY_TOKEN, "") ?: ""
}