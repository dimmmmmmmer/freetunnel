package org.freetunnel.android;

import android.Manifest;
import android.app.Activity;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.Build;
import android.provider.Settings;
import android.view.Gravity;
import android.view.View;
import android.widget.Button;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.TextView;

import java.util.Set;
import java.util.TreeSet;

/** A draft until Save. Location access is optional and requested only for Wi-Fi exceptions. */
final class NetworkSettings {
    static final int REQUEST_WIFI = 31;
    private final Activity host;
    private final Ui ui;
    private final Set<String> trusted;
    private final LinearLayout networks;
    private final TextView summary;
    private final Button add;
    private final TextView info;
    private final FlowLayout chips;
    private String offeredWifi;
    private boolean explaining;
    private boolean requested;
    private boolean requestedBackground;
    private int types;

    NetworkSettings(Activity host, Ui ui, SharedPreferences prefs) {
        this.host = host;
        this.ui = ui;
        types = prefs.getInt(NetworkAutomation.TYPES, 0);
        trusted = new TreeSet<>(prefs.getStringSet(NetworkAutomation.TRUSTED, java.util.Collections.emptySet()));
        summary = ui.label("", 12, ui.t().textDim);
        networks = ui.column();
        chips = new FlowLayout(host, ui.dp(6));
        info = ui.label("", 12, ui.t().textDim);
        add = ui.button("", Ui.Kind.NEUTRAL, 0, "network:add");
        add.setOnClickListener(v -> addCurrent());
    }

    private String text(int id) { return host.getString(id); }
    int types() { return types; }

    boolean changed(SharedPreferences prefs) {
        return types != prefs.getInt(NetworkAutomation.TYPES, 0) ||
                !trusted.equals(prefs.getStringSet(NetworkAutomation.TRUSTED, java.util.Collections.emptySet()));
    }

    void save(SharedPreferences prefs) {
        NetworkAutomation.clearChoice(prefs.edit()).putInt(NetworkAutomation.TYPES, types)
                .putStringSet(NetworkAutomation.TRUSTED, new TreeSet<>(trusted)).apply();
    }

    LinearLayout card(Runnable close, Runnable save) {
        LinearLayout card = ui.column();
        card.addView(ui.cardHeader(text(R.string.network_title), "network:back", text(R.string.text_back),
                v -> close.run()), ui.lp(-1, -2));
        LinearLayout body = ui.column();
        int inset = ui.dp(18);
        body.setPadding(inset, ui.dp(4), inset, ui.dp(2));
        body.addView(ui.sectionLabel(text(R.string.network_types)), ui.lp(-1, -2));
        transport(body, R.string.network_wifi, NetworkPolicy.WIFI, "network:wifi");
        transport(body, R.string.network_mobile, NetworkPolicy.MOBILE, "network:mobile");
        transport(body, R.string.network_ethernet, NetworkPolicy.ETHERNET, "network:ethernet");
        ui.gap(body, 3);
        body.addView(summary, ui.lp(-1, -2));
        ui.section(networks, text(R.string.network_trusted));
        ui.gap(networks, 6);
        networks.addView(chips, ui.lp(-1, -2));
        networks.addView(info, ui.lp(-1, -2));
        ui.gap(networks, 10);
        networks.addView(add, ui.lp(-2, 34));
        body.addView(networks, ui.lp(-1, -2));
        CappedScrollView scroll = new CappedScrollView(host);
        scroll.addView(body);
        card.addView(scroll, new LinearLayout.LayoutParams(-1, -2, 1));
        LinearLayout buttons = ui.row();
        buttons.setPadding(inset, ui.dp(14), inset, ui.dp(16));
        buttons.setGravity(Gravity.END | Gravity.CENTER_VERTICAL);
        Button apply = ui.button(text(R.string.text_save), Ui.Kind.PRIMARY, 100, "network:save");
        apply.setOnClickListener(v -> save.run());
        buttons.addView(apply, ui.lp(-2, 34));
        card.addView(buttons, ui.lp(-1, -2));
        refresh();
        return card;
    }

    private void transport(LinearLayout body, int label, int flag, String key) {
        ToggleView toggle = ui.toggle((types & flag) != 0, false, key);
        toggle.setContentDescription(text(label));
        toggle.setListener((v, on) -> {
            types = on ? types | flag : types & ~flag;
            refresh();
        });
        body.addView(ui.toggleRow(text(label), "", toggle), ui.focusRowLp());
    }

    private static String name(String key) { return key.substring(key.indexOf(':') + 1); }

    void refresh() {
        summary.setText(types == 0 ? R.string.network_default : R.string.network_rule);
        networks.setVisibility((types & NetworkPolicy.WIFI) == 0 ? View.GONE : View.VISIBLE);
        if (networks.getVisibility() == View.GONE) return;
        chips.removeAllViews();
        int index = 0;
        for (String id : trusted) {
            LinearLayout chip = ui.chip(name(id), false, false, null, false);
            ImageView remove = ui.chipX("network:remove:" + index++, false);
            remove.setContentDescription(text(R.string.text_delete) + " " + name(id));
            remove.setOnClickListener(v -> {
                trusted.remove(id);
                refresh();
                if (!add.isInTouchMode()) add.requestFocus();
            });
            chip.addView(remove, ui.chipXLp());
            chips.addView(chip);
        }
        chips.setVisibility(trusted.isEmpty() ? View.GONE : View.VISIBLE);
        info.setPadding(0, trusted.isEmpty() ? 0 : ui.dp(8), 0, 0);
        info.setText(R.string.network_trusted_hint);
        add.setEnabled(true);
        add.setText(R.string.network_add);
        offeredWifi = NetworkAutomation.currentWifi(host);
        if (NetworkAutomation.canReadWifi(host)) {
            String id = offeredWifi;
            if (id != null && trusted.contains(id)) {
                add.setText(R.string.network_saved);
                add.setEnabled(false);
            } else if (id != null) {
                add.setText(host.getString(R.string.network_add_named, name(id)));
            } else if (explaining) info.setText(R.string.network_no_wifi);
        } else if (explaining || !trusted.isEmpty()) {
            explaining = true;
            info.setText(precise() ? R.string.network_background : R.string.network_location);
            add.setText(needsSettings() ? R.string.network_settings : R.string.network_allow);
        }
    }

    private boolean precise() {
        return host.checkSelfPermission(Manifest.permission.ACCESS_FINE_LOCATION) == PackageManager.PERMISSION_GRANTED;
    }

    private boolean needsSettings() {
        if (precise()) return Build.VERSION.SDK_INT >= 30 ||
                (Build.VERSION.SDK_INT == 29 && requestedBackground &&
                        !host.shouldShowRequestPermissionRationale(Manifest.permission.ACCESS_BACKGROUND_LOCATION));
        return requested && !host.shouldShowRequestPermissionRationale(Manifest.permission.ACCESS_FINE_LOCATION);
    }

    private void addCurrent() {
        if (NetworkAutomation.canReadWifi(host)) {
            String id = NetworkAutomation.currentWifi(host);
            // If Wi-Fi changed beneath the button, show the new name for confirmation.
            if (id != null && id.equals(offeredWifi)) trusted.add(id);
            explaining = true;
            refresh();
        } else if (!explaining) {
            explaining = true;
            refresh();
        } else if (needsSettings()) {
            Intent intent = new Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS,
                    Uri.fromParts("package", host.getPackageName(), null));
            if (intent.resolveActivity(host.getPackageManager()) != null) host.startActivity(intent);
        } else if (Build.VERSION.SDK_INT == 29 && precise()) {
            requestedBackground = true;
            host.requestPermissions(new String[]{Manifest.permission.ACCESS_BACKGROUND_LOCATION}, REQUEST_WIFI);
        } else {
            requested = true;
            host.requestPermissions(new String[]{Manifest.permission.ACCESS_COARSE_LOCATION,
                    Manifest.permission.ACCESS_FINE_LOCATION}, REQUEST_WIFI);
        }
    }
}
