package org.freetunnel.android

import android.Manifest
import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.content.SharedPreferences
import android.content.pm.PackageManager
import android.location.LocationManager
import android.net.ConnectivityManager
import android.net.Network
import android.net.NetworkCapabilities
import android.net.NetworkRequest
import android.net.VpnService
import android.net.wifi.WifiInfo
import android.net.wifi.WifiManager
import android.os.Build
import android.os.Handler
import android.os.Looper
import android.os.SystemClock
import android.provider.Settings
import android.util.Base64
import androidx.core.content.ContextCompat
import androidx.core.content.edit
import androidx.core.location.LocationManagerCompat
import java.security.MessageDigest

/** All policy changes and tunnel decisions run on the VPN worker. The UI
 * and boot receiver only request monitoring after the user opts in. */
internal class NetworkAutomation(private val context: Context, private val prefs: SharedPreferences,
                                 private val evaluate: () -> Unit) {
    companion object {
        const val TYPES = "network_auto_types"
        const val DELAY = "network_auto_delay_seconds"
        const val CONNECT_DELAY = "network_auto_connect_delay_seconds"
        @JvmStatic fun delay(prefs: SharedPreferences, through: Boolean): Int {
            val fallback = if (through) 0 else NetworkPolicy.DEFAULT_DELAY
            val key = if (through) CONNECT_DELAY else DELAY
            return prefs.getInt(key, fallback).takeIf { it in NetworkPolicy.delays } ?: fallback
        }
        const val TRUSTED = "network_auto_trusted"
        const val THROUGH = "network_auto_through"
        const val INCLUDED = "network_auto_included"
        const val EXCLUDE_TYPES = "network_auto_excluded_types"
        const val INCLUDE_TYPES = "network_auto_included_types"

        private fun names(prefs: SharedPreferences): Set<String> {
            val through = prefs.getBoolean(THROUGH, false)
            // An entire Wi-Fi class takes priority over its hidden names.
            val wifiOn = prefs.getInt(TYPES, 0) and NetworkPolicy.WIFI != 0
            if (wifiOn == through) return emptySet()
            return prefs.getStringSet(if (through) INCLUDED else TRUSTED, emptySet()).orEmpty()
        }
        private const val MANUAL = "network_manual_link"
        private const val FINGERPRINT = "network_manual_fingerprint"
        private const val CHOICE = "network_manual_on"
        @JvmStatic fun enabled(prefs: SharedPreferences) = prefs.getInt(TYPES, 0) != 0

        @JvmStatic fun canReadWifi(context: Context): Boolean =
            context.checkSelfPermission(Manifest.permission.ACCESS_FINE_LOCATION) == PackageManager.PERMISSION_GRANTED &&
                (Build.VERSION.SDK_INT < 29 || context.checkSelfPermission(
                    Manifest.permission.ACCESS_BACKGROUND_LOCATION) == PackageManager.PERMISSION_GRANTED)

        @JvmStatic fun locationEnabled(context: Context): Boolean {
            val manager = context.getSystemService(LocationManager::class.java) ?: return false
            return LocationManagerCompat.isLocationEnabled(manager)
        }

        // Keep the ID for exceptions added from the current connection.
        // NetworkPolicy also supports explicit name-only exceptions.
        private fun identity(info: WifiInfo?): String? {
            if (info == null || info.networkId < 0) return null
            val name = info.ssid?.removeSurrounding("\"") ?: return null
            if (name.isBlank() || name == WifiManager.UNKNOWN_SSID) return null
            return "${info.networkId}:$name"
        }

        @Suppress("DEPRECATION")
        @JvmStatic fun currentWifi(context: Context): String? {
            if (!canReadWifi(context) || !locationEnabled(context)) return null
            val manager = context.getSystemService(ConnectivityManager::class.java)
            val network = manager.activeNetwork ?: return null
            val caps = manager.getNetworkCapabilities(network) ?: return null
            if (!caps.hasTransport(NetworkCapabilities.TRANSPORT_WIFI) ||
                !caps.hasCapability(NetworkCapabilities.NET_CAPABILITY_NOT_VPN)) return null
            val wifi = context.applicationContext.getSystemService(WifiManager::class.java) ?: return null
            return runCatching { identity(wifi.connectionInfo) }.getOrNull()
        }

        @JvmStatic fun clearChoice(editor: SharedPreferences.Editor) = editor.remove(MANUAL).remove(FINGERPRINT).remove(CHOICE)
    }

    private val manager = context.getSystemService(ConnectivityManager::class.java)
    private val boot by lazy {
        runCatching { Settings.Global.getInt(context.contentResolver, Settings.Global.BOOT_COUNT, -1) }.getOrDefault(-1)
    }
    private val handler = Handler(Looper.getMainLooper())
    private var callback: ConnectivityManager.NetworkCallback? = null
    private var policy = NetworkPolicy()
    private val settled = Runnable { evaluate() }
    private val recheck = Runnable { evaluate() }
    val deadline get() = policy.deadline
    val reason get() = policy.reason
    private var probing: Network? = null
    private var probeDeadline = 0L
    private var handoffUntil = 0L
    private val locationChanged = object : BroadcastReceiver() {
        override fun onReceive(context: Context, intent: Intent) = evaluate()
    }

    // A default callback can follow the VPN itself even when activeNetwork
    // returns the underlying link. Observe physical changes, then re-read the
    // effective default after settling. An idle cellular link must not win.
    fun start() {
        if (callback != null) return
        val listener = object : ConnectivityManager.NetworkCallback() {
            override fun onAvailable(network: Network) = changed()
            override fun onLost(network: Network) = changed()
            override fun onCapabilitiesChanged(network: Network, caps: NetworkCapabilities) = changed()
            private fun changed() {
                handler.removeCallbacks(settled)
                handler.postDelayed(settled, 700)
            }
        }
        val physical = NetworkRequest.Builder()
            .addCapability(NetworkCapabilities.NET_CAPABILITY_INTERNET)
            .addCapability(NetworkCapabilities.NET_CAPABILITY_NOT_VPN)
            .build()
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
            manager.registerBestMatchingNetworkCallback(physical, listener, handler)
        } else {
            manager.registerNetworkCallback(physical, listener, handler)
        }
        callback = listener
        ContextCompat.registerReceiver(context, locationChanged, IntentFilter(LocationManager.MODE_CHANGED_ACTION),
            ContextCompat.RECEIVER_NOT_EXPORTED)
    }

    fun stop() {
        callback?.let { runCatching { manager.unregisterNetworkCallback(it) } }
        if (callback != null) runCatching { context.unregisterReceiver(locationChanged) }
        callback = null
        handoffUntil = 0L
        probing = null
        handler.removeCallbacks(settled)
        handler.removeCallbacks(recheck)
        policy = NetworkPolicy()
    }

    private fun current(automatic: Boolean): NetworkPolicy.Link? {
        val network = manager.activeNetwork ?: return null
        val caps = manager.getNetworkCapabilities(network) ?: return null
        if (!caps.hasCapability(NetworkCapabilities.NET_CAPABILITY_NOT_VPN) ||
            !caps.hasCapability(NetworkCapabilities.NET_CAPABILITY_INTERNET)) return null
        val type = when {
            caps.hasTransport(NetworkCapabilities.TRANSPORT_ETHERNET) -> NetworkPolicy.ETHERNET
            caps.hasTransport(NetworkCapabilities.TRANSPORT_WIFI) -> NetworkPolicy.WIFI
            caps.hasTransport(NetworkCapabilities.TRANSPORT_CELLULAR) -> NetworkPolicy.MOBILE
            else -> 0
        }
        // The default route can arrive before Android tests Wi-Fi for a sign-in
        // page. Give that probe a bounded window. Some networks block the test
        // server, so lack of validation on its own must not disable VPN forever.
        val portal = caps.hasCapability(NetworkCapabilities.NET_CAPABILITY_CAPTIVE_PORTAL)
        val wifi = type == NetworkPolicy.WIFI
        if (automatic && wifi && !portal && !caps.hasCapability(NetworkCapabilities.NET_CAPABILITY_VALIDATED)) {
            val now = SystemClock.uptimeMillis()
            if (probing != network) {
                probing = network
                probeDeadline = now + 4_000
            }
            if (now < probeDeadline) {
                handler.removeCallbacks(settled)
                handler.postAtTime(settled, probeDeadline)
                return null
            }
        } else if (automatic) probing = null
        val readName = !automatic || prefs.contains(MANUAL) || names(prefs).isNotEmpty()
        val key = if (wifi && readName) currentWifi(context) else null
        if (manager.activeNetwork != network) return null
        return NetworkPolicy.Link("$boot:${network.networkHandle}:$type", type, key, portal)
    }

    private fun NetworkPolicy.Link.manualNetwork(): ManualNetwork {
        // Hash Android's saved network ID plus its name, never a gateway or a
        // reusable network handle. Do not retain an extra copy of the SSID.
        val fingerprint = wifi?.let {
            val digest = MessageDigest.getInstance("SHA-256").digest(it.toByteArray())
            Base64.encodeToString(digest, Base64.NO_WRAP)
        }
        return ManualNetwork(id, fingerprint)
    }

    private fun remember(network: ManualNetwork, on: Boolean) {
        prefs.edit {
            putString(MANUAL, network.handle)
            putString(FINGERPRINT, network.fingerprint)
            putBoolean(CHOICE, on)
        }
    }

    fun resumeRules() {
        handler.removeCallbacks(recheck)
        handoffUntil = 0L
        prefs.edit { clearChoice(this) }
        policy = NetworkPolicy()
    }

    fun manual(on: Boolean) {
        val link = current(automatic = false)?.takeIf { it.transport != 0 }
        if (link == null) {
            // The old default can disappear before the new one arrives. Bind
            // this command to the first settled link only during that handoff.
            handoffUntil = SystemClock.uptimeMillis() + 5_000
            prefs.edit { clearChoice(this).putBoolean(CHOICE, on) }
        } else {
            handoffUntil = 0L
            remember(link.manualNetwork(), on)
        }
        handler.removeCallbacks(recheck)
        policy = NetworkPolicy()
        // Consume this decision even if the user's attempt subsequently fails.
        policy.decide(link, prefs.getInt(TYPES, 0), emptySet(), on, on, false, false)
    }

    private fun manualChoice(link: NetworkPolicy.Link?, now: Long): Boolean? {
        if (link == null || link.transport == 0 || !prefs.contains(CHOICE)) return null
        val on = prefs.getBoolean(CHOICE, false)
        val current = link.manualNetwork()
        val saved = prefs.getString(MANUAL, null)?.let { ManualNetwork(it, prefs.getString(FINGERPRINT, null)) }
        val matches = saved?.matches(current) ?: (handoffUntil > 0 && now <= handoffUntil)
        handoffUntil = 0L
        if (!matches) {
            prefs.edit { clearChoice(this) }
            return null
        }
        if (saved != current && (current.fingerprint != null || saved == null)) remember(current, on)
        return on
    }

    fun action(running: Boolean, alwaysOn: Boolean, blocked: Boolean): NetworkPolicy.Action {
        handler.removeCallbacks(recheck)
        val link = current(automatic = true)
        val now = SystemClock.uptimeMillis()
        val manual = manualChoice(link, now)
        val through = prefs.getBoolean(THROUGH, false)
        val action = policy.decide(link, prefs.getInt(TYPES, 0), names(prefs),
            manual, running, alwaysOn, blocked, through, delay(prefs, through), now)
        // A timeout only requests a fresh reading of the physical link and preferences.
        if (policy.deadline > 0) handler.postAtTime(recheck, policy.deadline)
        return action
    }
}

class NetworkBootReceiver : BroadcastReceiver() {
    override fun onReceive(context: Context, intent: Intent) {
        if (intent.action != Intent.ACTION_BOOT_COMPLETED) return
        val prefs = context.getSharedPreferences("freetunnel", Context.MODE_PRIVATE)
        if (!NetworkAutomation.enabled(prefs)) return
        if (VpnService.prepare(context) == null) runCatching { FreeTunnelVpnService.monitor(context) }
    }
}
