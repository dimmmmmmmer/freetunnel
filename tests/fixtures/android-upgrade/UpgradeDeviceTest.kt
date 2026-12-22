package org.freetunnel.android

import androidx.test.platform.app.InstrumentationRegistry
import org.junit.Assert.*
import org.junit.Test

/** Only installed on an empty CI emulator. The target APK changes between runs. */
class UpgradeDeviceTest {
    private val context get() = InstrumentationRegistry.getInstrumentation().targetContext
    private val prefs get() = context.getSharedPreferences("freetunnel", 0)
    private val profile = "Work"
    private val directDomain = "direct.example"
    private val saved = """[{"name":"Sample","profile":"$profile","toml":"vpn_mode = 'general'"}]"""

    private fun checkVersion() {
        val expected = requireNotNull(InstrumentationRegistry.getArguments().getString("expectedVersion"))
        val (major, minor, patch) = expected.split('.').map { it.toLong() }
        val installed = context.packageManager.getPackageInfo(context.packageName, 0)
        assertEquals(expected, installed.versionName)
        assertEquals(major * 10000 + minor * 100 + patch, installed.longVersionCode)
    }

    /** Persist the sample through the previous stable release's storage classes. */
    @Test fun seed() {
        checkVersion()
        assertTrue(ConfigStore.write(prefs, saved))
        assertTrue(SplitStore.edit(SplitPrefs(prefs), null) {
            it.setThrough(false)
            it.add(profile)
            it.addDomains(profile, directDomain)
            it.addApp(profile, "org.example.browser")
            it.setThrough(true)
            it.addDomains(profile, "192.0.2.0/24")
            it.addApp(profile, "org.example.editor")
        })
        assertTrue(prefs.edit()
            .putBoolean("split_enabled", true)
            .putInt("network_auto_types", NetworkPolicy.mask(true, NetworkPolicy.MOBILE))
            .putBoolean("network_auto_through", true)
            .putInt("network_auto_included_types", NetworkPolicy.MOBILE)
            .putInt("network_auto_excluded_types", NetworkPolicy.ETHERNET)
            .putInt("network_auto_delay_seconds", 30)
            .putStringSet("network_auto_included", setOf("pattern:Name-*"))
            .putStringSet("network_auto_trusted", setOf("ssid:Home"))
            .commit())
        checkSaved()
    }

    /** Read the same files after package replacement, then switch modes and save again. */
    @Test fun upgraded() {
        checkVersion()
        checkSaved()
        assertTrue(SplitStore.edit(SplitPrefs(prefs), null) { it.setThrough(false) })
        assertEquals(listOf(directDomain), SplitStore.load(SplitPrefs(prefs), null).domains(profile))
        assertTrue(SplitStore.edit(SplitPrefs(prefs), null) { it.setThrough(true) })
        checkSaved()
    }

    private fun checkSaved() {
        assertEquals(saved, ConfigStore.read(prefs))
        assertTrue(prefs.contains("configs_encrypted"))
        val profiles = SplitStore.load(SplitPrefs(prefs), null)
        assertTrue(prefs.getBoolean("split_enabled", false))
        assertTrue(profiles.through())
        assertEquals(profile, profiles.edited())
        assertEquals(listOf(directDomain), profiles.rules(profile, false, false))
        assertEquals(listOf("org.example.browser"), profiles.rules(profile, false, true))
        assertEquals(listOf("192.0.2.0/24"), profiles.rules(profile, true, false))
        assertEquals(listOf("org.example.editor"), profiles.rules(profile, true, true))
        assertTrue(prefs.getBoolean("network_auto_through", false))
        assertEquals(NetworkPolicy.mask(true, NetworkPolicy.MOBILE), prefs.getInt("network_auto_types", 0))
        assertEquals(NetworkPolicy.MOBILE, prefs.getInt("network_auto_included_types", 0))
        assertEquals(NetworkPolicy.ETHERNET, prefs.getInt("network_auto_excluded_types", 0))
        assertEquals(setOf("pattern:Name-*"), prefs.getStringSet("network_auto_included", null))
        assertEquals(setOf("ssid:Home"), prefs.getStringSet("network_auto_trusted", null))
        assertEquals(30, prefs.getInt("network_auto_delay_seconds", -1))
    }
}
