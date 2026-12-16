package org.freetunnel.android;

import java.io.ByteArrayInputStream;
import java.nio.charset.StandardCharsets;
import org.json.JSONException;
import org.json.JSONObject;
import org.junit.Test;
import static org.junit.Assert.*;

public class ProfileFileTest {
    private static ProfileFile read(byte[] b) throws Exception {
        return ProfileFile.read(new ByteArrayInputStream(b));
    }

    @Test public void copyBothListsWithoutSwitchingOrReassigning() throws Exception {
        SplitProfiles p = SplitProfiles.empty();
        p.addDomains("Default", "example.org");
        p.addApp("Default", "com.example.browser");
        p.putGeoList("Default", new GeoDefinition("local", "Sites", "https://example.org/a.txt",
                GeoLists.Kind.SITES, false, true));
        p.setThrough(true);
        p.addDomains("Default", "*.example.net");
        byte[] file = new ProfileFile(p).encode();
        p.setThrough(false);
        p.importProfile(read(file));
        assertEquals("Default 2", p.edited());
        assertEquals("Default", p.mirrored());
        assertEquals("example.org", p.domains(p.edited()).get(0));
        assertEquals("com.example.browser", p.apps(p.edited()).get(0));
        assertNotEquals("local", p.geoLists(p.edited()).get(0).id);
        assertTrue(p.geoLists(p.edited()).get(0).enabled);
        p.clearDomains(p.edited());
        assertEquals(1, p.domains("Default").size());
        p.setThrough(true);
        assertEquals("*.example.net", p.domains(p.edited()).get(0));
        p.importProfile(read(file));
        assertEquals("Default 3", p.edited());
    }

    @Test public void foreignAppsAreNotReinterpreted() throws Exception {
        SplitProfiles p = SplitProfiles.empty();
        p.addApp("Default", "/usr/bin/app");
        JSONObject file = new JSONObject(new String(new ProfileFile(p).encode(), StandardCharsets.UTF_8));
        ProfileFile imported = read(file.put("platform", "linux").toString().getBytes(StandardCharsets.UTF_8));
        assertTrue(imported.skippedApps);
        assertTrue(imported.bypassApps.isEmpty());
    }

    @Test(expected = JSONException.class) public void rejectInvalidRules() throws Exception {
        JSONObject file = new JSONObject(new String(new ProfileFile(SplitProfiles.empty()).encode(), StandardCharsets.UTF_8));
        file.getJSONObject("vpn").getJSONArray("domains").put("0.0.0.0/0");
        read(file.toString().getBytes(StandardCharsets.UTF_8));
    }

    @Test public void unavailableAndResetCountersAreNotTraffic() {
        assertEquals(-1L, SessionTotals.delta(-1L, 4L));
        assertEquals(-1L, SessionTotals.delta(200L, 0L));
        assertEquals(80L, SessionTotals.delta(100L, 180L));
    }
}
