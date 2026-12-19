package org.freetunnel.android;

import android.Manifest;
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
    private final MainActivity host;
    private final Ui ui;
    private final Consumer<String> toast;
    private final Set<String> excluded;
    private final Set<String> included;
    private final int[] selections = new int[2];
    private final ToggleView[] toggles = new ToggleView[3];
    private final TextView[] modeText = new TextView[1];
    private final LinearLayout body;
    private Set<String> trusted;
    private boolean enabled;
    private int mode;
    private final int[] delaysByMode = new int[2];
    private int delayPosition;
    private final LinearLayout networks;
    private final Button add;
    private final TextView info;
    private final FlowLayout chips;
    private final EditText wifiName;
    private String offeredWifi;
    private boolean explaining;
    private boolean requested;
    private boolean requestedBackground;

    NetworkSettings(MainActivity host, Ui ui, SharedPreferences prefs, Consumer<String> toast) {
        this.host = host;
        this.ui = ui;
        this.toast = toast;
        int previous = prefs.getInt(NetworkAutomation.TYPES, 0);
        enabled = previous != 0;
        delaysByMode[0] = NetworkAutomation.delay(prefs, false);
        delaysByMode[1] = NetworkAutomation.delay(prefs, true);
        mode = prefs.getBoolean(NetworkAutomation.THROUGH, false) ? 1 : 0;
        selections[0] = prefs.getInt(NetworkAutomation.EXCLUDE_TYPES,
                enabled ? NetworkPolicy.ALL & ~previous : 0);
        selections[1] = prefs.getInt(NetworkAutomation.INCLUDE_TYPES, 0);
        excluded = new TreeSet<>(prefs.getStringSet(NetworkAutomation.TRUSTED, java.util.Collections.emptySet()));
        included = new TreeSet<>(prefs.getStringSet(NetworkAutomation.INCLUDED, java.util.Collections.emptySet()));
        trusted = mode == 0 ? excluded : included;
        body = ui.column();
        networks = ui.column();
        chips = new FlowLayout(host, ui.dp(6));
        wifiName = ui.pageInput(text(R.string.network_name), "network:name", true);
        wifiName.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS);
        wifiName.setImeOptions(EditorInfo.IME_ACTION_DONE | EditorInfo.IME_FLAG_NO_EXTRACT_UI);
        wifiName.setOnEditorActionListener((field, action, event) -> {
            if (field.length() > 0 && (event == null || event.getAction() == KeyEvent.ACTION_DOWN)) addByName();
            return true;
        });
        info = ui.label("", 12, ui.t().textDim);
        add = ui.button("", Ui.Kind.NEUTRAL, 0, "network:add");
        add.setOnClickListener(v -> addCurrent());
    }

    private String text(int id) { return host.getString(id); }
    int types() { return enabled ? NetworkPolicy.mask(mode == 1, selections[mode]) : 0; }

    private boolean allWifi() { return (selections[mode] & NetworkPolicy.WIFI) != 0; }

    private void selectMode(int index, String[] options) {
        if (mode == index) return;
        if (wifiName.length() > 0 && !addByName()) return;
        mode = index;
        modeText[0].setText(options[index]);
        body.removeViewAt(delayPosition);
        addDelaySelector();
        trusted = mode == 0 ? excluded : included;
        explaining = false;
        for (int i = 0; i < toggles.length; ++i) {
            toggles[i].setChecked((selections[mode] & (1 << i)) != 0);
        }
        refresh();
    }

    boolean changed(SharedPreferences prefs) {
        return delaysByMode[0] != NetworkAutomation.delay(prefs, false) ||
                delaysByMode[1] != NetworkAutomation.delay(prefs, true) || rulesChanged(prefs);
    }

    private boolean rulesChanged(SharedPreferences prefs) {
        return types() != prefs.getInt(NetworkAutomation.TYPES, 0) ||
                (mode == 1) != prefs.getBoolean(NetworkAutomation.THROUGH, false) ||
                selections[0] != prefs.getInt(NetworkAutomation.EXCLUDE_TYPES, 0) ||
                selections[1] != prefs.getInt(NetworkAutomation.INCLUDE_TYPES, 0) ||
                !excluded.equals(prefs.getStringSet(NetworkAutomation.TRUSTED, java.util.Collections.emptySet())) ||
                !included.equals(prefs.getStringSet(NetworkAutomation.INCLUDED, java.util.Collections.emptySet()));
    }

    void save(SharedPreferences prefs) {
        SharedPreferences.Editor editor = prefs.edit();
        if (rulesChanged(prefs)) NetworkAutomation.clearChoice(editor);
        editor.putInt(NetworkAutomation.DELAY, delaysByMode[0])
                .putInt(NetworkAutomation.CONNECT_DELAY, delaysByMode[1])
                .putInt(NetworkAutomation.TYPES, types())
                .putBoolean(NetworkAutomation.THROUGH, mode == 1)
                .putInt(NetworkAutomation.EXCLUDE_TYPES, selections[0])
                .putInt(NetworkAutomation.INCLUDE_TYPES, selections[1])
                .putStringSet(NetworkAutomation.TRUSTED, new TreeSet<>(excluded))
                .putStringSet(NetworkAutomation.INCLUDED, new TreeSet<>(included)).apply();
        if (enabled && !allWifi() && !trusted.isEmpty() && !NetworkAutomation.canReadWifi(host)) {
            toast.accept(text(precise() ? R.string.network_background : R.string.network_location));
        }
    }

    LinearLayout card(Runnable close, Runnable save) {
        LinearLayout card = ui.column();
        card.addView(ui.cardHeader(text(R.string.network_title), "network:back", text(R.string.text_back),
                v -> close.run()), ui.lp(-1, -2));
        int inset = ui.dp(18);
        body.setPadding(inset, ui.dp(4), inset, ui.dp(2));
        // focusRowLp extends the rounded highlight into the side padding.
        body.setClipToPadding(false);
        ToggleView active = ui.toggle(enabled, false, "network:enabled");
        active.setListener((v, on) -> { enabled = on; refresh(); });
        body.addView(ui.toggleRow(text(R.string.network_types), "", active), ui.focusRowLp());
        String[] options = {text(R.string.text_bypass_vpn_61), text(R.string.text_through_vpn_62)};
        body.addView(ui.dropdown(text(R.string.text_mode), options[mode], "network:mode", modeText,
                v -> host.selectNetworkOption("network:mode", options, mode, index -> selectMode(index, options))), ui.lp(-1, -2));
        transport(R.string.network_wifi, NetworkPolicy.WIFI, "network:wifi");
        transport(R.string.network_mobile, NetworkPolicy.MOBILE, "network:mobile");
        transport(R.string.network_ethernet, NetworkPolicy.ETHERNET, "network:ethernet");
        delayPosition = body.getChildCount();
        addDelaySelector();
        ui.gap(networks, 8);
        networks.addView(ui.sectionLabel(text(R.string.network_trusted)), ui.lp(-1, -2));
        ui.gap(networks, 4);
        networks.addView(ui.label(text(R.string.network_trusted_hint), 12, ui.t().textDim), ui.lp(-1, -2));
        // Keep the permission hint before the last focusable control so it
        // remains reachable with a TV remote when the list scrolls.
        info.setPadding(0, ui.dp(4), 0, 0);
        networks.addView(info, ui.lp(-1, -2));
        LinearLayout.LayoutParams list = ui.lp(-1, -2);
        list.topMargin = ui.dp(6);
        networks.addView(chips, list);
        ui.gap(networks, 6);
        networks.addView(wifiName, ui.lp(-1, 36));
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

    private void addDelaySelector() {
        java.util.List<Integer> delays = NetworkPolicy.Companion.getDelays();
        String[] options = new String[delays.size()];
        for (int i = 0; i < options.length; ++i) {
            int value = delays.get(i);
            options[i] = value == 0 ? text(R.string.network_now)
                    : value < 60 ? host.getString(R.string.network_seconds, value)
                    : host.getString(R.string.network_minutes, value / 60);
        }
        TextView[] label = new TextView[1];
        int title = mode == 1 ? R.string.network_connect_delay : R.string.network_delay;
        int selectedMode = mode;
        String value = options[delays.indexOf(delaysByMode[selectedMode])];
        body.addView(ui.dropdown(text(title), value, "network:delay", label, v ->
                host.selectNetworkOption("network:delay", options, delays.indexOf(delaysByMode[selectedMode]), index -> {
                    delaysByMode[selectedMode] = delays.get(index);
                    label[0].setText(options[index]);
                })), delayPosition, ui.lp(-1, -2));
    }

    private void transport(int label, int flag, String key) {
        ToggleView toggle = ui.toggle((selections[mode] & flag) != 0, false, key);
        toggles[Integer.numberOfTrailingZeros(flag)] = toggle;
        toggle.setContentDescription(text(label));
        toggle.setListener((v, on) -> {
            if (on && flag == NetworkPolicy.WIFI && wifiName.length() > 0 && !addByName()) {
                v.setChecked(false);
                return;
            }
            selections[mode] = on ? selections[mode] | flag : selections[mode] & ~flag;
            refresh();
        });
        LinearLayout row = ui.toggleRow(text(label), "", toggle);
        row.setMinimumHeight(ui.dp(36));
        body.addView(row, ui.focusRowLp());
    }

    private boolean addByName() {
        String name = wifiName.getText().toString();
        String rule = NetworkPolicy.typedRule(name);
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
        // The master switch stays visible. Keep all other rows in the same
        // padded column so the remote focus outline fits within its bounds.
        for (int i = 1; i < body.getChildCount(); ++i) {
            View row = body.getChildAt(i);
            if (row != networks) row.setVisibility(enabled ? View.VISIBLE : View.GONE);
        }
        networks.setVisibility(enabled && !allWifi() ? View.VISIBLE : View.GONE);
        add.setVisibility(networks.getVisibility());
        if (networks.getVisibility() == View.GONE) return;
        chips.removeAllViews();
        int index = 0;
        for (String id : trusted) {
            String name = NetworkPolicy.wifiName(id);
            if (!id.startsWith("pattern:") && (name.contains("*") || name.contains("?"))) {
                name = host.getString(R.string.network_literal, name);
            }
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
        updateAccess();
    }

    private boolean locationOff() {
        return NetworkAutomation.canReadWifi(host) && !NetworkAutomation.locationEnabled(host);
    }

    private void updateAccess() {
        if (locationOff()) {
            offeredWifi = null;
            info.setVisibility(View.VISIBLE);
            info.setText(R.string.network_location_off);
            add.setText(R.string.network_location_settings);
            return;
        }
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
        if (locationOff()) {
            Intent intent = new Intent(Settings.ACTION_LOCATION_SOURCE_SETTINGS);
            if (intent.resolveActivity(host.getPackageManager()) != null) host.startActivity(intent);
            else toast.accept(text(R.string.network_location_off));
        } else if (NetworkAutomation.canReadWifi(host)) {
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
