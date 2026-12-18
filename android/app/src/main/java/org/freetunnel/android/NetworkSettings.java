package org.freetunnel.android;

import android.Manifest;
import android.app.Activity;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.Build;
import android.provider.Settings;
import android.text.InputType;
import android.view.KeyEvent;
import android.view.View;
import android.view.inputmethod.EditorInfo;
import android.widget.Button;
import android.widget.EditText;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.TextView;

import java.util.Set;
import java.util.TreeSet;
import java.util.function.Consumer;

/** A draft until Save. Location access is optional and requested only for Wi-Fi exceptions. */
final class NetworkSettings {
    static final int REQUEST_WIFI = 31;
    private final Activity host;
    private final Ui ui;
    private final Consumer<String> toast;
    private final Set<String> trusted;
    private final LinearLayout networks;
    private final TextView summary;
    private final Button add;
    private final TextView info;
    private final FlowLayout chips;
    private final EditText wifiName;
    private String offeredWifi;
    private boolean explaining;
    private boolean requested;
    private boolean requestedBackground;
    private int types;

    NetworkSettings(Activity host, Ui ui, SharedPreferences prefs, Consumer<String> toast) {
        this.host = host;
        this.ui = ui;
        this.toast = toast;
        types = prefs.getInt(NetworkAutomation.TYPES, 0);
        trusted = new TreeSet<>(prefs.getStringSet(NetworkAutomation.TRUSTED, java.util.Collections.emptySet()));
        summary = ui.label("", 12, ui.t().textDim);
        networks = ui.column();
        chips = new FlowLayout(host, ui.dp(6));
        wifiName = ui.pageInput(text(R.string.network_name), "network:name", true);
        wifiName.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS);
        wifiName.setImeOptions(EditorInfo.IME_ACTION_DONE | EditorInfo.IME_FLAG_NO_EXTRACT_UI);
        wifiName.setOnEditorActionListener((field, action, event) -> {
            if (event == null || event.getAction() == KeyEvent.ACTION_DOWN) addByName();
            return true;
        });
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
        if ((types & NetworkPolicy.WIFI) != 0 && !trusted.isEmpty() && !NetworkAutomation.canReadWifi(host)) {
            toast.accept(text(precise() ? R.string.network_background : R.string.network_location));
        }
    }

    LinearLayout card(Runnable close, Runnable save) {
        LinearLayout card = ui.column();
        card.addView(ui.cardHeader(text(R.string.network_title), "network:back", text(R.string.text_back),
                v -> close.run()), ui.lp(-1, -2));
        LinearLayout body = ui.column();
        int inset = ui.dp(18);
        body.setPadding(inset, ui.dp(4), inset, ui.dp(2));
        // focusRowLp extends the rounded highlight into the side padding.
        body.setClipToPadding(false);
        body.addView(ui.sectionLabel(text(R.string.network_types)), ui.lp(-1, -2));
        transport(body, R.string.network_wifi, NetworkPolicy.WIFI, "network:wifi");
        transport(body, R.string.network_mobile, NetworkPolicy.MOBILE, "network:mobile");
        transport(body, R.string.network_ethernet, NetworkPolicy.ETHERNET, "network:ethernet");
        ui.gap(body, 3);
        body.addView(summary, ui.lp(-1, -2));
        ui.section(networks, text(R.string.network_trusted));
        ui.gap(networks, 6);
        networks.addView(ui.label(text(R.string.network_trusted_hint), 12, ui.t().textDim), ui.lp(-1, -2));
        LinearLayout.LayoutParams list = ui.lp(-1, -2);
        list.topMargin = ui.dp(8);
        networks.addView(chips, list);
        ui.gap(networks, 8);
        LinearLayout entry = ui.row();
        entry.addView(wifiName, new LinearLayout.LayoutParams(0, ui.dp(36), 1));
        ui.gapH(entry, 8);
        TextView plus = ui.plusChip(text(R.string.network_add_by_name), "network:plus");
        plus.setOnClickListener(v -> addByName());
        entry.addView(plus, ui.lp(36, 32));
        networks.addView(entry, ui.lp(-1, -2));
        info.setPadding(0, ui.dp(8), 0, 0);
        networks.addView(info, ui.lp(-1, -2));
        body.addView(networks, ui.lp(-1, -2));
        CappedScrollView scroll = new CappedScrollView(host);
        scroll.addView(body);
        card.addView(scroll, new LinearLayout.LayoutParams(-1, -2, 1));
        LinearLayout buttons = ui.row();
        buttons.setPadding(inset, ui.dp(14), inset, ui.dp(16));
        // Reserve Save's width first. A long Wi-Fi name may wrap on the left.
        LinearLayout left = ui.row();
        add.setSingleLine(false);
        add.setMaxLines(2);
        add.setMinHeight(ui.dp(34));
        left.addView(add, ui.lp(-2, -2));
        buttons.addView(left, new LinearLayout.LayoutParams(0, -2, 1));
        ui.gapH(buttons, 10);
        Button apply = ui.button(text(R.string.text_save), Ui.Kind.PRIMARY, 100, "network:save");
        apply.setOnClickListener(v -> {
            if (networks.getVisibility() == View.VISIBLE && wifiName.length() > 0 && !addByName()) return;
            save.run();
        });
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

    private boolean addByName() {
        String name = wifiName.getText().toString();
        String rule = NetworkPolicy.nameRule(name);
        if (rule == null) {
            toast.accept(text(R.string.network_invalid_name));
            wifiName.requestFocus();
            return false;
        }
        // Typing the same name must not silently broaden an existing ID rule.
        for (String saved : trusted) {
            if (name.equals(NetworkPolicy.wifiName(saved))) {
                toast.accept(text(R.string.network_saved));
                wifiName.setText("");
                return true;
            }
        }
        trusted.add(rule);
        wifiName.setText("");
        refresh();
        return true;
    }

    void refresh() {
        summary.setText(types == 0 ? R.string.network_default : R.string.network_rule);
        networks.setVisibility((types & NetworkPolicy.WIFI) == 0 ? View.GONE : View.VISIBLE);
        add.setVisibility(networks.getVisibility());
        if (networks.getVisibility() == View.GONE) return;
        chips.removeAllViews();
        int index = 0;
        for (String id : trusted) {
            String name = NetworkPolicy.wifiName(id);
            LinearLayout chip = ui.chip(name, false, false, null, false);
            ImageView remove = ui.chipX("network:remove:" + index++, false);
            remove.setContentDescription(text(R.string.text_delete) + " " + name);
            remove.setOnClickListener(v -> {
                trusted.remove(id);
                refresh();
                if (!add.isInTouchMode() && !add.requestFocus()) wifiName.requestFocus();
            });
            chip.addView(remove, ui.chipXLp());
            chips.addView(chip);
        }
        chips.setVisibility(trusted.isEmpty() ? View.GONE : View.VISIBLE);
        info.setVisibility(View.GONE);
        add.setEnabled(true);
        add.setText(R.string.network_add);
        offeredWifi = NetworkAutomation.currentWifi(host);
        if (NetworkAutomation.canReadWifi(host)) {
            String id = offeredWifi;
            if (NetworkPolicy.isTrusted(id, trusted)) {
                add.setText(R.string.network_saved);
                add.setEnabled(false);
            } else if (id != null) {
                add.setText(host.getString(R.string.network_add_named, NetworkPolicy.wifiName(id)));
            } else if (explaining) {
                info.setVisibility(View.VISIBLE);
                info.setText(R.string.network_no_wifi);
            }
        } else if (explaining || !trusted.isEmpty()) {
            explaining = true;
            info.setVisibility(View.VISIBLE);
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
