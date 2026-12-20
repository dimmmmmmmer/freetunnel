// cppcheck-suppress-file missingIncludeSystem
#pragma once

// Bridge object exposed to QML. Wraps the VPN client + config/settings storage
// so the QML UI never touches the C++ core directly. Phase 1 wires the home
// screen (connect/disconnect, state, live speeds, active config); other screens
// are wired incrementally.

#include <QElapsedTimer>
#include <QObject>
#include <QPointer>

#include <functional>
#include <optional>
#include <atomic>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>

class QHostAddress;

#include "app/LogModel.h"
#include "app/SpeedHistory.h"
#include "core/AppSettings.h"
#include "app/ProfileFile.h"
#include "core/CredentialStore.h"
#include "vpn/vpn_helper_client.h"

class QHotkey;
class QLocalServer;
class SubscriptionController;
struct HeldSubscriptionUpdate;
class UpdateChecker;

namespace freetunnel {
class GeoListController;
struct ConfigToml;
struct ControlCommand;
struct PreparedImport;
struct SubscriptionFetchResult;
}

class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool connected READ connected NOTIFY stateChanged)
    Q_PROPERTY(bool connecting READ connecting NOTIFY stateChanged) // connecting/reconnecting
    Q_PROPERTY(bool disconnecting READ disconnecting NOTIFY stateChanged) // tearing the tunnel down
    Q_PROPERTY(QString sessionTime READ sessionTime NOTIFY tick)
    Q_PROPERTY(QVariantMap lastSession READ lastSession NOTIFY stateChanged)
    Q_PROPERTY(QString peakDown READ peakDown NOTIFY tick)
    Q_PROPERTY(QString peakUp READ peakUp NOTIFY tick)
    Q_PROPERTY(QString downSpeed READ downSpeed NOTIFY tick)
    Q_PROPERTY(QString upSpeed READ upSpeed NOTIFY tick)
    // The last minute of both speeds in bytes/s, oldest first, and what the top of
    // Home's graph stands for. Empty while there is no session.
    Q_PROPERTY(QVariantList downHistory READ downHistory NOTIFY tick)
    Q_PROPERTY(QVariantList upHistory READ upHistory NOTIFY tick)
    Q_PROPERTY(double historyScale READ historyScale NOTIFY tick)
    Q_PROPERTY(QString activeConfig READ activeConfig NOTIFY configChanged)
    Q_PROPERTY(QStringList configs READ configs NOTIFY configsChanged)
    Q_PROPERTY(int activeIndex READ activeIndex NOTIFY configChanged)
    // settings (read/write; persisted on set)
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(QString themeMode READ themeMode WRITE setThemeMode NOTIFY settingsChanged)
    Q_PROPERTY(bool networkManual READ networkManual NOTIFY networkStatusChanged)
    Q_PROPERTY(QString networkStatus READ networkStatus NOTIFY networkStatusChanged)
    Q_PROPERTY(QVariantMap networkRules READ networkRules NOTIFY settingsChanged)
    Q_PROPERTY(bool autoConnect READ autoConnect WRITE setAutoConnect NOTIFY settingsChanged)
    Q_PROPERTY(bool dnsThroughVpn READ dnsThroughVpn WRITE setDnsThroughVpn NOTIFY settingsChanged)
    Q_PROPERTY(bool stunThroughVpn READ stunThroughVpn WRITE setStunThroughVpn NOTIFY settingsChanged)
    Q_PROPERTY(bool killSwitch READ killSwitch WRITE setKillSwitch NOTIFY settingsChanged)
    // Let the VPN config's own kill-switch exceptions (killswitch_allow_ports)
    // apply. Off by default: the config then has no say in what the kill switch
    // lets through. Only the Windows core has such exceptions.
    Q_PROPERTY(bool killSwitchPortsFromConfig READ killSwitchPortsFromConfig WRITE
                       setKillSwitchPortsFromConfig NOTIFY settingsChanged)
    Q_PROPERTY(QObject *logModel READ logModel CONSTANT)
    Q_PROPERTY(bool splitEnabled READ splitEnabled WRITE setSplitEnabled NOTIFY splitChanged)
    Q_PROPERTY(QString vpnMode READ vpnMode WRITE setVpnMode NOTIFY splitChanged) // general|selective
    // True while "Through VPN" is selected with nothing to route through it. The
    // tunnel is kept full in that state (see selectiveModeActive), so this is what
    // the UI needs in order to explain why the chosen mode is not in effect.
    Q_PROPERTY(bool selectiveModeWouldLeak READ selectiveModeWouldLeak NOTIFY splitChanged)
    // The split profile the active CONFIG uses. It decides what the tunnel does,
    // and it need not be the one the Split page is showing.
    Q_PROPERTY(QString activeConfigProfile READ activeConfigProfile NOTIFY splitChanged)
    Q_PROPERTY(QVariantList geoLists READ geoLists NOTIFY splitChanged)
    Q_PROPERTY(QVariantList geoPresets READ geoPresets CONSTANT)
    Q_PROPERTY(int geoUpdateHours READ geoUpdateHours WRITE setGeoUpdateHours NOTIFY splitChanged)
    Q_PROPERTY(bool geoLimitExceeded READ geoLimitExceeded NOTIFY splitChanged)
    Q_PROPERTY(QStringList domains READ domains NOTIFY splitChanged)
    Q_PROPERTY(QStringList excludedRoutes READ excludedRoutes NOTIFY splitChanged)
    Q_PROPERTY(QStringList appRules READ appRules NOTIFY splitChanged)
    // The same names the picker shows, one per rule and in the same order, so a
    // chip reads as what the person chose rather than as whatever the file on
    // disk happens to be called. A rule stores a path — /usr/lib/firefox/firefox
    // — and the file name of that path is "firefox" where the list says "Firefox
    // Web Browser".
    //
    // NOTIFY splitChanged rather than a signal of its own: the labels change
    // when the rules change, and once more when the scan of installed
    // applications finishes, which emits splitChanged for exactly that reason.
    Q_PROPERTY(QStringList appRuleLabels READ appRuleLabels NOTIFY splitChanged)
    // Whether the scan of installed applications has finished; the picker waits on it.
    Q_PROPERTY(bool installedAppsReady READ installedAppsReady NOTIFY splitChanged)
    Q_PROPERTY(QStringList profiles READ profiles NOTIFY splitChanged)
    Q_PROPERTY(QString activeProfile READ activeProfile NOTIFY splitChanged)
    // Global hotkeys (portable key sequences, e.g. "Ctrl+Alt+T"; empty = unbound)
    // hotkeysSupported is false where the platform can't deliver global hotkeys
    // (Wayland) so the UI can disable the feature outright. Fixed for the session.
    Q_PROPERTY(bool hotkeysSupported READ hotkeysSupported CONSTANT)
    Q_PROPERTY(bool hotkeysEnabled READ hotkeysEnabled WRITE setHotkeysEnabled NOTIFY hotkeysChanged)
    Q_PROPERTY(QString hotkeyToggle READ hotkeyToggle WRITE setHotkeyToggle NOTIFY hotkeysChanged)
    Q_PROPERTY(QString hotkeyConnect READ hotkeyConnect WRITE setHotkeyConnect NOTIFY hotkeysChanged)
    Q_PROPERTY(QString hotkeyDisconnect READ hotkeyDisconnect WRITE setHotkeyDisconnect NOTIFY hotkeysChanged)
    // "toggle", "connect", "disconnect": set, switched on, and not in effect —
    // refused as unsafe, or held by another application or the desktop.
    Q_PROPERTY(QStringList unavailableHotkeys READ unavailableHotkeys NOTIFY hotkeyAvailabilityChanged)
    // Updater (GitHub Releases)
    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
    Q_PROPERTY(QString coreVersion READ coreVersion CONSTANT)
    Q_PROPERTY(QString updateState READ updateState NOTIFY updateChanged) // ""|checking|current|available|downloading|ready|error
    Q_PROPERTY(QString updateMessage READ updateMessage NOTIFY updateChanged)
    Q_PROPERTY(QString latestVersion READ latestVersion NOTIFY updateChanged)
    // In "error": the row's action opens the release page, not a retry. The
    // release has no installer for this platform, so retrying cannot help.
    Q_PROPERTY(bool updateErrorOpensPage READ updateErrorOpensPage NOTIFY updateChanged)
    // Misc
    Q_PROPERTY(QString logPath READ logPath CONSTANT)
    Q_PROPERTY(bool loggingEnabled READ loggingEnabled WRITE setLoggingEnabled NOTIFY settingsChanged)
    Q_PROPERTY(bool verboseLogs READ verboseLogs WRITE setVerboseLogs NOTIFY settingsChanged)
    Q_PROPERTY(bool autoStart READ autoStart WRITE setAutoStart NOTIFY settingsChanged)
    Q_PROPERTY(bool minimizeToTray READ minimizeToTray WRITE setMinimizeToTray NOTIFY settingsChanged)
    Q_PROPERTY(QVariantList pings READ pings NOTIFY pingsChanged) // per-config latency text
    Q_PROPERTY(QString credentialStorageWarning READ credentialStorageWarning NOTIFY credentialStorageChanged)

public:
    explicit Backend(QObject *parent = nullptr);
    ~Backend() override;
    // Say again, in the language just put in place, what Backend worded earlier
    // and kept: the credential-storage warning, the update line, ping times.
    void retranslate();

    bool connected() const { return m_connected; }
    bool connecting() const { return m_connecting; }
    bool disconnecting() const { return m_disconnecting; }
    QString sessionTime() const;
    QVariantMap lastSession() const;
    QString peakDown() const;
    QString peakUp() const;
    QString downSpeed() const;
    QString upSpeed() const;
    QVariantList downHistory() const;
    QVariantList upHistory() const;
    double historyScale() const { return m_speedHistory.scale(); }
    QString activeConfig() const;
    const QStringList &configs() const { return m_names; }
    int activeIndex() const { return m_paths.indexOf(m_activePath); }

    const QString &language() const { return m_settings.language; }
    const QString &themeMode() const { return m_settings.theme_mode; }
    bool autoConnect() const { return m_settings.auto_connect_on_start; }
    bool minimizeToTray() const { return m_settings.minimize_to_tray; }
    bool dnsThroughVpn() const { return m_settings.dns_through_vpn; }
    bool stunThroughVpn() const { return m_settings.stun_through_vpn; }
    void setDnsThroughVpn(bool enabled);
    void setStunThroughVpn(bool enabled);
    bool killSwitch() const { return m_settings.killswitch_enabled; }
    bool killSwitchPortsFromConfig() const { return m_settings.killswitch_ports_from_config; }
    bool loggingEnabled() const { return m_settings.logging_enabled; }
    bool verboseLogs() const { return m_settings.verbose_logs; }
    void setLanguage(const QString &v);
    void setThemeMode(const QString &v);
    void setAutoConnect(bool v);
    bool networkManual() const { return m_networkMonitor.manualChoice(); }
    Q_INVOKABLE void resumeNetworkRules();
    Q_INVOKABLE int networkSeconds() const;
    QString networkStatus() const { return m_networkMonitor.status(); }
    QVariantMap networkRules() const;
    Q_INVOKABLE bool saveNetworks(const QVariantMap &draft);
    Q_INVOKABLE bool validWifiName(const QString &name) const;
    Q_INVOKABLE void requestCurrentWifi();
    void setMinimizeToTray(bool v);
    void setKillSwitch(bool v);
    void setKillSwitchPortsFromConfig(bool v);
    void setLoggingEnabled(bool v);
    void setVerboseLogs(bool v);

    Q_INVOKABLE void toggle();
    Q_INVOKABLE void connectVpn();
    Q_INVOKABLE void disconnectVpn();
    Q_INVOKABLE void prepareQuit();
    Q_INVOKABLE void quitApplication();
    Q_INVOKABLE bool applicationClosingDown() const;
    // Handle a control command from a deep link / second instance:
    // "freetunnel://toggle|connect|disconnect" or a "tt://" config import, run
    // as a command or opened as a link (see parseControlCommand). Returns true
    // when it asked the user instead of acting — a link that would turn the VPN
    // off — so the caller can bring the window forward for the question.
    bool handleControl(const QString &command);
    Q_INVOKABLE void selectConfig(int index);
    Q_INVOKABLE void removeConfig(int index);
    Q_INVOKABLE void moveConfig(int from, int to); // manual reorder (drag in the list)
    Q_INVOKABLE bool importDeepLink(const QString &link);
    Q_INVOKABLE bool confirmDeepLinkImport(const QString &link, bool replaceExisting = false);
    Q_INVOKABLE bool importFile(const QString &path);
    Q_INVOKABLE void importFiles(const QStringList &paths);
    bool importLinkBatch(const QString &text);
    Q_INVOKABLE bool createConfig(const QVariantMap &fields);
    // Parse a config for editing. With a secret the credential store could not be
    // asked for, only {path, secretError: the message}: the editor shows it and
    // closes, as a form made without the secret would save over the config.
    Q_INVOKABLE QVariantMap configFields(int index);
    // Export: a shareable tt:// deep link, or a full .toml written to disk
    // (both carry the password — pulled from the OS keychain). Each says why by
    // errorOccurred() when it fails, so the window shows only what succeeded; and
    // neither is made at all when a secret the config has could not be read.
    Q_INVOKABLE QString configDeepLink(int index);
    // The same credential-checked link as modules, never copied to the clipboard.
    Q_INVOKABLE QVariantMap configQrCode(int index);
    // A row's config file, and back. An action that outlives its row — a menu, a
    // save dialog, a confirmation — remembers the file: an import prepends to the
    // list and every row below moves.
    Q_INVOKABLE QString configPath(int index) const { return m_paths.value(index); }
    Q_INVOKABLE int configIndex(const QString &path) const
    {
        return path.isEmpty() ? -1 : static_cast<int>(m_paths.indexOf(path));
    }
    Q_INVOKABLE bool exportConfigToml(int index, const QString &fileUrl);

    QObject *logModel() { return &m_logModel; }
    Q_INVOKABLE void clearLogs();
    Q_INVOKABLE void openLogFolder();
    Q_INVOKABLE QString logText() const; // whole log as plain text (for Copy)
    // The Logs page calls it after each text it gives its TextEdit, which can go
    // blank otherwise (see WholeTextRendering.h).
    Q_INVOKABLE void renderWholeText(QObject *textEdit) const;
    Q_INVOKABLE void copyToClipboard(const QString &text) const;
    // For the certificate field: the file's text, or empty and errorOccurred()
    // saying why the file was not read.
    Q_INVOKABLE QString readTextFile(const QString &pathOrUrl);
    Q_INVOKABLE QString readBundledText(const QUrl &url) const; // qrc-only (icon recolor)

    QVariantList geoLists() const;
    QVariantList geoPresets() const;
    int geoUpdateHours() const { return m_settings.geo_update_hours; }
    void setGeoUpdateHours(int hours);
    bool geoLimitExceeded() const;
    Q_INVOKABLE bool addGeoList(const QString &name, const QString &source, bool ips, bool bypass);
    Q_INVOKABLE void setGeoListEnabled(const QString &id, bool enabled);
    Q_INVOKABLE void setGeoListDirection(const QString &id, bool bypass);
    Q_INVOKABLE void removeGeoList(const QString &id);
    Q_INVOKABLE void refreshGeoList(const QString &id);

    bool splitEnabled() const { return m_settings.domain_bypass_enabled; }
    const QStringList &domains() const { return m_settings.domain_bypass_rules; }
    void setSplitEnabled(bool v);
    const QString &vpnMode() const { return m_settings.vpn_mode; }
    void setVpnMode(const QString &mode);
    Q_INVOKABLE QVariantMap checkDomainRoute(const QString &input) const;
    bool selectiveModeActive() const;    // what the core is actually told
    bool selectiveModeWouldLeak() const; // selected, but with no rules to route
    QString activeConfigProfile() const; // split profile assigned to the active config
    Q_INVOKABLE bool addDomain(const QString &domain); // accepts a list; true if any added
    Q_INVOKABLE void removeDomain(int index);
    Q_INVOKABLE void clearDomains();

    const QStringList &excludedRoutes() const { return m_settings.excluded_routes; }
    Q_INVOKABLE bool addExcludedRoute(const QString &route);
    Q_INVOKABLE void removeExcludedRoute(int index);
    Q_INVOKABLE void clearExcludedRoutes();

    const QStringList &appRules() const { return m_settings.app_rules; }
    Q_INVOKABLE bool addAppRule(const QString &rule);
    Q_INVOKABLE bool setAppRules(const QString &profile, const QString &mode, const QStringList &rules);
    Q_INVOKABLE QString applicationRuleFromPath(const QString &pathOrUrl);
    // Whatever was dropped on the window or picked in the dialog: a program, a
    // .desktop entry, a .lnk shortcut, an .app bundle. Resolved to the program
    // it stands for, because that is the only name a rule can match.
    Q_INVOKABLE bool addApplicationFromPath(const QString &pathOrUrl);
    // Everything the system lists as installed, as {name, path} rows for the
    // picker. Scanned on a worker on first use and kept for the session: the
    // answer only changes when something is installed or removed, and on Windows
    // the scan has to resolve every Start Menu shortcut through the shell. Empty
    // until the scan finishes, which installedAppsReady tells.
    Q_INVOKABLE QVariantList installedApplications();
    Q_INVOKABLE void refreshInstalledApps();
    bool installedAppsReady() const { return m_installedAppsScanned; }
    QStringList appRuleLabels();
    // Installed applications whose name or path contains `query`, at most
    // `limit` of them, for completing what someone is typing. Empty while the
    // scan has not finished, which is why it also starts it.
    Q_INVOKABLE QVariantList matchingApplications(const QString &query, int limit = 24);
    Q_INVOKABLE void removeAppRule(int index);
    Q_INVOKABLE void clearAppRules();
    Q_INVOKABLE void restoreDefaultExcludedRoutes();

    // Add the built-in "Recommended for Russia" domain set to the active profile.
    Q_INVOKABLE void addRecommendedRussia();

    const QStringList &profiles() const;
    const QString &activeProfile() const { return m_settings.active_profile; }
    Q_INVOKABLE void selectProfile(const QString &name);
    Q_INVOKABLE void addProfile(const QString &name);
    Q_INVOKABLE void duplicateProfile();
    Q_INVOKABLE bool exportProfile(const QString &name, const QString &fileUrl);
    Q_INVOKABLE QString previewProfileImport(const QString &fileUrl);
    Q_INVOKABLE void confirmProfileImport();
    Q_INVOKABLE void removeProfile(const QString &name);

    bool hotkeysSupported() const;
    bool hotkeysEnabled() const { return m_settings.hotkeys_enabled; }
    void setHotkeysEnabled(bool v);
    const QString &hotkeyToggle() const { return m_settings.hotkey_toggle; }
    const QString &hotkeyConnect() const { return m_settings.hotkey_connect; }
    const QString &hotkeyDisconnect() const { return m_settings.hotkey_disconnect; }
    void setHotkeyToggle(const QString &v);
    void setHotkeyConnect(const QString &v);
    void setHotkeyDisconnect(const QString &v);
    const QStringList &unavailableHotkeys() const { return m_unavailableHotkeys; }
    // Held while a hotkey field records a combo; counted, see the definition.
    Q_INVOKABLE void suspendHotkeys(bool suspend);
    bool hotkeysSuspended() const { return m_hotkeySuspensions > 0; }
    // Whether a combo may be taken system-wide: it needs Ctrl, Alt or Meta, or is
    // one of F1–F12. Anything else is a key people type.
    static bool isSafeGlobalHotkey(const QString &sequence);
    // Maps a key's physical position (QKeyEvent::nativeScanCode) to its Latin
    // letter "A".."Z", or "" if it isn't a letter key. Lets hotkey capture work
    // under a non-Latin layout (e.g. Russian), where key()/text() are Cyrillic.
    Q_INVOKABLE QString physicalLetterForKey(quint32 nativeScanCode, quint32 nativeVirtualKey) const;

    QString appVersion() const;
    QString coreVersion() const;
    const QString &updateState() const { return m_updateState; }
    const QString &updateMessage() const { return m_updateMessage; }
    const QString &latestVersion() const { return m_latestVersion; }
    bool updateErrorOpensPage() const { return m_updateErrorOpensPage; }
    Q_INVOKABLE void checkForUpdates(bool userInitiated = true);
    Q_INVOKABLE void downloadUpdate();
    Q_INVOKABLE void openLatestRelease();
    Q_INVOKABLE void openUrl(const QString &url);
    // The single-instance listener (startSingleInstanceServer), handed over by
    // wireInstanceServer(). Replacing a running AppImage gives up its name for the
    // new build, and listens on it again if that build does not start.
    void setInstanceServer(QLocalServer *server);
    QLocalServer *instanceServer() const;
    // Begin a native window move (drag). `window` is the QML Window root.
    Q_INVOKABLE void startWindowDrag(QObject *window);

    QString logPath() const;
    bool autoStart() const;
    void setAutoStart(bool v);
    QVariantList pings() const { return m_pings; }
    Q_INVOKABLE void pingConfigs();
    Q_INVOKABLE bool importFromClipboard();

    QString credentialStorageWarning() const;
    // Ask again, and tell QML if the answer moved. See the definition.
    void recheckCredentialStorage();

    // TrustTunnel subscriptions (BackendSubscriptions.cpp).
    // Window actions preserve the controller's consent and credential-storage rules.
    // Answers and status come through subscriptions()'s signals; the question about
    // what a fetch gave is deepLinkImportConfirmationRequired()'s, with a token for
    // a link, and the answer confirmDeepLinkImport()'s.
    Q_INVOKABLE bool hasSubscription(const QString &path) const;
    SubscriptionController *subscriptions() const { return m_subscriptions; }
    Q_INVOKABLE bool beginSubscriptionImport(const QString &url); // "Add from subscription URL"; asks first
    Q_INVOKABLE bool fetchSubscriptionForImport(const QString &token); // the user agreed to the fetch
    bool confirmSubscriptionImport(const QString &token, bool replaceExisting, bool useLinkFallback);
    Q_INVOKABLE void cancelSubscriptionImport(const QString &token);
    Q_INVOKABLE bool refreshSubscription(const QString &path);
    Q_INVOKABLE bool detachSubscription(const QString &path);
    Q_INVOKABLE bool answerHostnameChange(const QString &path, bool accept);
    // The config the editor has open, or empty once it closes: an update to it waits.
    Q_INVOKABLE void setConfigOpenInEditor(const QString &path);

signals:
    void subscriptionConsentRequired(const QString &token, const QVariantMap &details);
    void subscriptionHostnameChanged(const QString &path, const QString &oldHostname, const QString &newHostname);
    void stateChanged();
    void tick();
    void configChanged();
    void configsChanged();
    void networkStatusChanged();
    void settingsChanged();
    void currentWifiReady(const QString &name);
    void splitChanged();
    void hotkeysChanged();
    void hotkeyAvailabilityChanged();
    void updateChanged();
    void pingsChanged();
    void languageChanged(const QString &lang);
    void credentialStorageChanged();
    void errorOccurred(const QString &msg);
    // existingName is the config this link would collide with, or empty when the
    // name is free — the UI offers "replace" only in the first case.
    void deepLinkImportConfirmationRequired(const QString &message, const QString &link,
                                            const QString &existingName);
    // A link asked to turn the VPN off; the UI asks, and disconnects on a yes.
    void deepLinkDisconnectConfirmationRequired();
    void configImported(const QString &name); // a config was added via file/clipboard/deep-link
    void aboutToShutdown();
    // The single-instance name was given up to a new build that started
    // (applyLinuxUpdate). The token stored from then on is that build's.
    void instanceNameHandedOver();

private:
    QString statusText() const; // human-readable state line (log only; QML reads the bool flags)
    void reportPasswordNotStored(); // a save or import the credential store refused
    // A config's secret the credential store could not be asked for. Asks the store
    // again (the banner and the wording depend on whether it is there), logs, and
    // returns what to tell the user; reportSecretNotRead() tells them with a toast.
    QString noteSecretNotRead(freetunnel::SecretUnreadable which);
    void reportSecretNotRead(freetunnel::SecretUnreadable which);
    void resolveSquirrelUpdaterRules(); // rules an earlier version stored for Update.exe
    void reloadConfigs();
    void persistSettings();
    void trySaveSettings();
    QTimer m_saveRetry;
    int m_saveAttempt = 0;
    bool m_saveErrorShown = false;
    void applySplitRules(bool warnOfLeak = true); // push the active CONFIG's profile rules to the core
    void startGeoLists();
    void syncGeoLists();
    bool geoRulesFit(const QString &profile) const;
    bool profileUsesSelectiveMode(const QString &profile) const;
    void applyProfileEdit(); // persist, apply and announce an edit to the Split page's profile
    void reconnectActiveConfig(bool endpointOnly = false);
    void onEndpointRequestFinished(bool accepted);
    void restoreSessionSelection();
    void startConnectAttempt();   // connectVpn() past its "already busy" check
    void settleRefusedConnect();  // an error with no state ends the optimistic "Connecting…"
    void firePendingReconnect();  // run the deferred reconnect once the old tunnel is down
    void reapplyIfConnected(); // rebuild the tunnel when an edit needs a new session
    void reapplyIfEditingActiveProfile(); // live-apply only if the edited profile is the active config's
    void trimLogFile();     // cap the log file size so it never grows unbounded
    void loadLogTail();     // restore recent on-disk log lines into the view at startup
    void registerHotkeys(); // (re)bind global hotkeys from current settings
    QHotkey *makeHotkey(const QString &seq, const QString &label, void (Backend::*slot)(),
                        const QString &platform); // bind one hotkey + log the outcome
    void unregisterHotkeys();
    void wireHotkeyLifecycle();
    void ensureHotkeysRegistered();
    void appendLog(const QString &level, const QString &msg);
    // Append one already-timestamped line to the model and the on-disk log.
    void recordLogLine(const QString &time, const QString &level, const QString &msg);
    void appendCoreLog(const QString &raw); // parse the core's own time/level out
    QString nameForPath(const QString &path) const;
    void ensureUpdater();
    void wireUpdaterSignals();
    void onUpdateDownloadReady(const QString &path); // start or install a verified download
    void wireVpnClientSignals();
    void onVpnClientStateChanged(VpnHelperClient::State st);
    void onVpnErrorReceived(const QString &m);
    void onStatsTick();
    bool isInternalVpnError(const QString &m) const;
    QString friendlyVpnError(const QString &m) const;
    void emitDedupedVpnError(const QString &friendly);
    struct CreatedConfigFinalize {
        QVariantMap form;
        QString oldPath;
        QString target;
        QString password;
        QString authKey;
        QString tomlBody;
        QString editContent;
        QString editPassword;
        QString editAuthKey;
        QString editProfile;
        bool editingSnapshot = false;
        int editIndex = -1;
    };
    void emitCreateConfigError(const QString &parseErr);
    std::optional<int> editIndexForSave(const QVariantMap &f); // createConfig()'s row, or nothing if gone
    bool writeCreatedConfig(const QString &target, const QString &tomlBody,
                            const QString &password, const QString &previousPassword,
                            const QString &authKey, const QString &previousAuthKey);
    bool finalizeCreatedConfig(const CreatedConfigFinalize &ctx);
    void markConfigPingFailed(int index);
    void runConfigPing(int index, const QHostAddress &ip, quint16 port);
    // physical = probe over the physical interface (bypass the tunnel); the active
    // server while connected uses physical=false (already direct via the core's
    // endpoint exclusion, and a physical bind can stall there on Windows).
    void startPingProbe(int index, const QHostAddress &ip, quint16 port, bool physical);
    void pingConfigAtIndex(int index);
    bool finalizeImportedConfig(const QString &target, bool hadNoActive,
                                bool targetPreExisted = false);
    QString importTargetFor(const freetunnel::PreparedImport &prepared, bool replaceExisting) const;
    bool importPreparedDeepLink(const freetunnel::PreparedImport &prepared, const QString &target);
    QString deepLinkCollisionPath(const freetunnel::PreparedImport &prepared) const;
    // The question before a link or export is added, with `notes` after what it says.
    void askToImport(const freetunnel::PreparedImport &prepared, const QStringList &notes = {});
    bool importEndpointExport(const QString &content, const QString &fileName); // a file the endpoint exported
    // Subscriptions (BackendSubscriptions.cpp).
    void startSubscriptions();
    bool offerSubscriptionLink(const QString &link);
    bool offerSubscriptionExport(const QString &content, const QString &fileName);
    bool offerSubscription(const QString &url, const freetunnel::ConfigToml &trustSource,
                           const freetunnel::PreparedImport *given, bool fromFile);
    bool confirmPendingSubscriptionImport(const QString &token, bool replaceExisting);
    void onSubscriptionFetched(const QString &key, bool manual, const freetunnel::SubscriptionFetchResult &result);
    void onSubscriptionImportFetched(const QString &token, const freetunnel::SubscriptionFetchResult &result);
    bool startSubscriptionRefresh(const QString &path, bool manual);
    bool automaticRefreshAllowed(const QString &path) const;
    void applySubscriptionUpdate(const QString &path, const HeldSubscriptionUpdate &update);
    bool subscriptionUpdateWaits(const QString &path) const;
    void rebuildForSubscriptionUpdate(const QString &path);
    void flushHeldSubscriptionUpdates();
    void forgetSubscription(const QString &path);
    bool keepSubscriptionOwnedFields(const QString &path, const QString &fileText, const QString &storedPassword,
                                     freetunnel::ConfigToml *ct, QString *password) const;
    void noteSubscriptionNotApplied(const QString &path, const QString &code);
    void logSubscription(const QString &path, const QString &line, const QString &detail);
    SubscriptionController *m_subscriptions = nullptr;
    QString m_configOpenInEditor;
    // A refresh wrote the active config while its tunnel was coming up from the
    // old one: rebuilt once it is up, unless a new attempt reads the file first.
    bool m_subscriptionRebuildPending = false;
#if !defined(Q_OS_WIN) && !defined(Q_OS_MACOS)
    // Install a verified Linux download: replace the running .AppImage and
    // restart, or explain why the user has to finish the job themselves.
    void applyLinuxUpdate(const QString &path);
    void failAppImageUpdate(std::function<QString()> words, const QString &path);
    void quitForTheNewBuild();
#endif
    void restoreReplacedConfig(const QString &target, const QByteArray &previousToml);
    void persistCreatedConfigPaths(const QString &oldPath, const QString &target, bool editing,
                                   bool wasActive);
    void maybeReapplyCreatedConfig(const CreatedConfigFinalize &ctx);
    void applyVpnClientState(VpnHelperClient::State st);
    void clearReapplyingIfDone(VpnHelperClient::State st, bool nowConnected);
    bool shouldSkipConnectAttempt() const;
    bool linkWouldTurnVpnOff(const freetunnel::ControlCommand &cmd) const;
    void logConnectAttempt();
    // Linux: whether DNS queries will reach the tunnel now that it is up, said
    // in the log and a notice when they will not (BackendConnect.cpp).
    void checkSystemDnsAfterConnect();
    void checkResolvedLinks();
    void reportResolvedLinks(const QString &output);
    // The connect TOML is built off the GUI thread: assembling it reads the
    // password out of the OS credential store, and that call blocks — on macOS
    // it can sit in securityd for as long as an authorization dialog is up.
    void buildConnectTomlAsync();
#ifdef FT_ENABLE_TEST_HOOKS
    friend class TestBackendSettings;
    // Which thread actually built the config. The point of buildConnectTomlAsync()
    // is that this is never the GUI thread — it reads the keychain, which blocks —
    // and getting that wrong is invisible from the outside: the app still works,
    // it just freezes. Recorded so a test can say so out loud.
public:
    QThread *lastTomlBuildThread() const { return m_lastTomlBuildThread; }

private:
    std::atomic<QThread *> m_lastTomlBuildThread{nullptr};
#endif
    void onConnectTomlReady(quint64 generation, const freetunnel::ConnectConfig &config);
    void failConnectWithoutSecrets(freetunnel::ConnectConfig::Problem problem);

    VpnHelperClient m_client;
    AppSettings m_settings;
    void refreshNetwork();
    void applyNetwork(const freetunnel::NetworkLink &link);
    freetunnel::NetworkMonitor m_networkMonitor;
    QTimer m_networkTimer;
    int m_networkRevision = 0;
    bool m_applyingNetwork = false;
    bool m_networkBusy = false;
    std::optional<ProfileFile> m_importProfile;
    void insertProfile(const ProfileFile &profile);
    freetunnel::GeoListController *m_geoLists = nullptr;
    // Scanned once per Backend when first asked for; see
    // installedApplications() for why this is not a function-local static.
    QVariantList m_installedApps;
    bool m_installedAppsScanned = false;
    bool m_installedAppsScanning = false;
    // Start the scan on a worker if it has not run. Reading every Start Menu
    // shortcut on Windows means resolving each one through the shell, which is
    // too much to do while a page is drawing; on the other two it is a few
    // milliseconds and this costs nothing either way.
    void startInstalledAppsScan();
    void adoptInstalledApps(const QVariantList &apps);
    void indexInstalledApps();
    // path -> displayed name, for the chips. See indexInstalledApps().
    QHash<QString, QString> m_installedAppNames;
    QHotkey *m_hkToggle = nullptr;
    QHotkey *m_hkConnect = nullptr;
    QHotkey *m_hkDisconnect = nullptr;
    bool m_waylandHotkeyWarned = false; // log the Wayland limitation only once
    int m_hotkeySuspensions = 0;
    QStringList m_unavailableHotkeys;
    void noteUnavailableHotkeys();

    UpdateChecker *m_updater = nullptr;
    // Owned by the application, not by us; see setInstanceServer().
    QPointer<QLocalServer> m_instanceServer;
    bool m_updateCheckUserInitiated = false;
    QString m_updateState, m_updateMessage, m_latestVersion, m_latestUrl;
    std::function<QString()> m_updateWords; // says m_updateMessage; see setUpdateMessage()
    void setUpdateMessage(std::function<QString()> words);
    // Which side failed: m_latestVersion cannot answer that — it only says "this
    // process has ever seen a release" and is never cleared.
    bool m_updateErrorFromDownload = false;
    bool m_updateErrorOpensPage = false;
    QVariantList m_pings;
    int m_pingGeneration = 0;  // bumped on every ping run / config reload so
                               // in-flight probe callbacks from a previous run
                               // can't write results into the wrong rows
    QStringList m_paths;       // config file paths
    QStringList m_names;       // display names, parallel to m_paths
    QString m_activePath;
    bool m_connected = false;
    bool m_connecting = false; // Connecting / Reconnecting / WaitingForNetwork
    // Answered once and kept: the probe behind it spawns a subprocess and runs a
    // nested event loop on this thread. mutable because the property reader is
    // const, as a property reader has to be.
    mutable std::optional<bool> m_credentialStoreMissing;
    bool m_disconnecting = false; // Disconnecting (tearing down / cancelling)
    LogModel m_logModel;

    QElapsedTimer m_session;
    struct Session {
        QString duration;
        quint64 up = 0, down = 0;
    };
    Session m_currentSession, m_lastSession;
    double m_peakDown = 0, m_peakUp = 0;
    QTimer m_ticker;
    QTimer m_logTrimTimer; // hourly size check; startup-only trim let long
                           // sessions grow the file without bound
    QTimer m_autoConnectTimer; // "Connect on startup", until it fires or a disconnect stops it
    quint64 m_accUp = 0, m_accDown = 0; // bytes accumulated since last tick
    double m_upRate = 0, m_downRate = 0; // bytes/sec
    SpeedHistory m_speedHistory;         // the last minute of them, while connected

    QString m_lastErrorMsg;       // last error shown as a toast (for de-duping)
    qint64 m_lastErrorAt = 0;     // ms epoch of that toast
    // A config switch or live re-apply is a teardown followed by a fresh connect.
    // m_reapplying covers only the part before that connect reaches the helper:
    // the old tunnel going down, then the credential read. States and errors
    // there belong to the old session. Once the connect is issued it is an
    // ordinary attempt, and its failures are the user's to see.
    bool m_reapplying = false;
    bool m_pendingReconnect = false; // disconnect issued; reconnect once it lands on Disconnected
    quint64 m_reconnectGen = 0; // per rebuild: only the latest one's safety net may fire
    QString m_sessionConfigPath;
    QString m_sentConfigPath;
    bool m_endpointAckPending = false;
    bool m_awaitingToml = false;  // credential read in flight; nothing sent to the helper yet
    bool m_inConnect = false;     // inside onConnectTomlReady(): suppress live-reapply
    // Bumped by anything that supersedes an in-flight connect, so a credential
    // read that finishes late cannot start a session nobody asked for any more.
    quint64 m_connectGen = 0;
    // The connect attempt whose DNS was last checked (checkSystemDnsAfterConnect):
    // a reconnect inside one session says nothing new.
    quint64 m_dnsCheckedGen = 0;
    bool m_quitting = false;      // user requested quit — allow window close on macOS
    bool m_shutdownPrepared = false; // prepareQuit() already ran
};
