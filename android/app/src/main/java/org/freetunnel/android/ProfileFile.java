package org.freetunnel.android;

import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.ByteBuffer;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.LinkedHashSet;
import java.util.List;

/** A single split profile. Never serialize the config, active mode or geo cache. */
final class ProfileFile {
    private static final String FORMAT = "freetunnel-profile";
    private static final int LIMIT = 1024 * 1024;
    final String name;
    final List<String> bypassDomains, bypassApps, vpnDomains, vpnApps;
    final List<GeoDefinition> geo;
    final boolean skippedApps;

    ProfileFile(SplitProfiles model) {
        name = model.edited();
        bypassDomains = new ArrayList<>(model.rules(name, false, false));
        bypassApps = new ArrayList<>(model.rules(name, false, true));
        vpnDomains = new ArrayList<>(model.rules(name, true, false));
        vpnApps = new ArrayList<>(model.rules(name, true, true));
        geo = new ArrayList<>(model.geoLists(name));
        skippedApps = false;
    }

    private static JSONObject mode(List<String> domains, List<String> apps) throws JSONException {
        return new JSONObject().put("domains", new JSONArray(domains)).put("apps", new JSONArray(apps));
    }

    byte[] encode() throws JSONException {
        JSONArray lists = new JSONArray();
        for (GeoDefinition list : geo) {
            JSONObject item = list.toJson();
            item.remove("id");
            lists.put(item);
        }
        byte[] bytes = new JSONObject().put("format", FORMAT).put("version", 1).put("name", name)
                .put("platform", "android").put("bypass", mode(bypassDomains, bypassApps))
                .put("vpn", mode(vpnDomains, vpnApps)).put("geo", lists)
                .toString().getBytes(StandardCharsets.UTF_8);
        require(bytes.length <= LIMIT);
        return bytes;
    }

    static ProfileFile read(InputStream input) throws IOException, JSONException {
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        byte[] buffer = new byte[8192];
        for (int count; (count = input.read(buffer)) != -1;) {
            require(count <= LIMIT - bytes.size());
            bytes.write(buffer, 0, count);
        }
        String text = StandardCharsets.UTF_8.newDecoder().decode(ByteBuffer.wrap(bytes.toByteArray())).toString();
        org.json.JSONTokener tokener = new org.json.JSONTokener(text);
        // Android's recursive JSON parser has no nesting limit.
        try {
            Object value = tokener.nextValue();
            require(value instanceof JSONObject && tokener.nextClean() == 0);
            return new ProfileFile((JSONObject) value);
        } catch (StackOverflowError tooDeep) {
            throw new JSONException("Profile nesting too deep");
        }
    }

    private static void require(boolean valid) throws JSONException {
        if (!valid) throw new JSONException("Invalid routing profile");
    }

    private static String text(Object value) throws JSONException {
        require(value instanceof String);
        String s = (String) value;
        require(!s.trim().isEmpty() && s.chars().noneMatch(Character::isISOControl));
        return s;
    }

    private static List<String> rules(JSONArray items, boolean apps, boolean local) throws JSONException {
        LinkedHashSet<String> result = new LinkedHashSet<>();
        for (int i = 0; i < items.length(); i++) {
            String value = text(items.get(i));
            if (apps && !local) continue;
            require(apps ? value.matches("[a-zA-Z0-9_]+(?:\\.[a-zA-Z0-9_]+)*") : SplitRules.INSTANCE.core(value) != null);
            result.add(value);
        }
        return new ArrayList<>(result);
    }

    private ProfileFile(JSONObject root) throws JSONException {
        require(FORMAT.equals(root.get("format")) && Integer.valueOf(1).equals(root.get("version")));
        name = text(root.get("name")).trim();
        require(name.length() <= SplitProfiles.MAX_NAME);
        String platform = text(root.get("platform"));
        require(Arrays.asList("android", "windows", "linux", "macos").contains(platform));
        boolean local = platform.equals("android");
        JSONObject bypass = root.getJSONObject("bypass");
        JSONObject vpn = root.getJSONObject("vpn");
        bypassDomains = rules(bypass.getJSONArray("domains"), false, local);
        vpnDomains = rules(vpn.getJSONArray("domains"), false, local);
        bypassApps = rules(bypass.getJSONArray("apps"), true, local);
        vpnApps = rules(vpn.getJSONArray("apps"), true, local);
        skippedApps = !local && (bypass.getJSONArray("apps").length() > 0 || vpn.getJSONArray("apps").length() > 0);
        JSONArray lists = root.getJSONArray("geo");
        geo = new ArrayList<>();
        for (int i = 0; i < lists.length(); i++) {
            JSONObject item = lists.getJSONObject(i);
            text(item.get("name"));
            text(item.get("source"));
            require(item.get("enabled") instanceof Boolean);
            GeoDefinition list = GeoDefinition.fromJson(item.put("id", "import"));
            require(list != null);
            geo.add(list);
        }
    }
}
