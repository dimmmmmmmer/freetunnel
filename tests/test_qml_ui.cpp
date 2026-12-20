// cppcheck-suppress-file missingIncludeSystem
// Qt Widgets is linked only for Qt.labs.platform's fallback (tests/CMakeLists.txt)
// and never used here. Its QT_WIDGETS_LIB makes <QtTest> bring in the widget
// helpers, whose qApp is a QApplication; this application is a QGuiApplication,
// like the real one, so every QTest::mouseClick() downcast it to a type it is
// not. Only to call a static, but undefined behaviour all the same, and UBSan
// stops the test on it.
#undef QT_WIDGETS_LIB
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <functional>

#include <QDirIterator>
#include <QSysInfo>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineF>
#include <QRegularExpression>
#include <QPointer>
#include <QScopeGuard>
#include <QFontDatabase>
#include <QFontInfo>
#include <QFontMetricsF>
#include <QGuiApplication>
#include <QStandardPaths>
#include <QStyleHints>
#include <QTranslator>
#include <QWindow>
#include <QtGui/private/qguiapplication_p.h>
#include <qpa/qplatformsystemtrayicon.h>
#include <qpa/qplatformtheme.h>
#include <qpa/qwindowsysteminterface.h>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQmlContext>
#include <QQmlExpression>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSGRendererInterface>

#include "ui/MockBackend.h"
#include "ui/MockDesktop.h"
#include "app/AppFont.h"
#include "app/DesktopChrome.h"
#include "ui/MockShell.h"
#include "ui/UiTheme.h"

class TestQmlUi : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();
    void popupContentsAreRendered_data();
    void popupContentsAreRendered();
    void homePageLoads();
    void configsPageLoads();
    void splitPageLoads();
    void geoListsShowStatusAndDirection();
    void customGeoListUsesAModalDialog();
    void networkSettingsKeepSeparateDrafts();
    void splitPageNamesApplicationsTheWayThePickerDoes();
    void typingAProgramNameOffersTheProgram();
    void switchingProfileSwitchesTheApplicationList();
    void everyFileDialogActuallyOpens();
    void everyFileDialogActuallyOpens_data();
    void multipleConfigFilesReachTheBackend();
    void settingsPageLoads();
    void logsPageLoads();
    void createConfigOverlayLoads();
    void mainWindowLoads();
    void subscriptionConsentIsQueuedAndCancellationDoesNotFetch();
    void subscriptionRefreshAsksBeforeDiscardingEditorChanges();
    void mainWindowPageNavigation();
    void clickingTheTitleBarCloseUsesTheAvailableTray();
    void everythingTheWindowsAgentLooksForCanBeFound();
    void theWindowButtonsFollowTheDesktopLayout();
    void theTitleBarStepsAsideForOverlays();
    void titleBarClicksDoWhatTheDesktopSays();
    void aTitleBarPressIsNotYetAMove();
    void theDesktopDecidesDarkOnlyWhenQtCannot();
    void showFreeTunnelInTheTrayMenuBringsTheWindowForward();
    void theTrayIconBringsTheWindowForward_data();
    void theTrayIconBringsTheWindowForward();
    void theTrayMenuShowsConfigNamesAsTyped_data();
    void theTrayMenuShowsConfigNamesAsTyped();
    void doubleClickingTheLogoTogglesOnce();
    void theLogoIsGreenWhileConnected();
    void aToastWaitsForAWindowThatIsAway();
    void aWindowHiddenWithTheAppIsAway();
    void onlyATrayActionsFailureIsNotified();
    void theTickedConfigInTheTrayTurnsTheConnectionOnAndOff();
    void aMinimisedWindowIsBroughtBack();
    void minimisingKeepsAWindowMaximised();
    void hidingAFullScreenWindowLeavesFullScreenFirst();
    void theWindowsOwnButtonsMinimiseThroughTheDesktop();
    void theMacKeysForCloseAndMinimise();
    void aTrayHostThatAppearsLateGetsAnIcon();
    void theEmptyConfigsPageOffersToAdd();
    void configActionsFollowTheConfigNotTheRow();
    void aLinkOrExportThatFailsAddsNoToastOfItsOwn();
    void theExportDialogOffersTheWholeName();
    void aLongHostnameWrapsInsideTheConfirm();
    void aClickInsideTheConfirmCardDoesNotCancelIt();
    void threeButtonsStayInsideTheConfirmCard();
    void aShortQuestionGetsANarrowCard();
    void aTwoLineToastIsAsWideAsItsLongestLine();
    void aWrappedQuestionHasNoEmptySides();
    void aWrappedToastHasNoEmptySides();
    void aLongToastIsShownWholeAndForLonger();
    void aToastOnHomeKeepsOffTheSelectorAndTheTiles();
    void homeShowsTheSpeedGraphOverTheTiles();
    void profileActionsAndLastSession();
    void theConfigPickerIsAsWideAsItsNames();
    void theActiveConfigNameUsesTheRoomItHas();
    void theConnectedConfigKeepsRoomForItsName();
    void theImportMenuIsAsWideAsItsItems();
    void theSelectPopupElidesWhatTheWindowCannotHold();
    void popupsCloseWhenTheWindowIsResized();
    void theEditorsButtonsFitTheirLabels();
    void linksActOnlyOverTheirWords();
    void chipsAreCutOnlyWhereTheRowEnds();
    void theWindowConfirmOwnsTheKeysOverTheEditorsPrompt();
    void escapeStandsDownForTheEditorsFileDialog();
    void aRefusedCertificateFileKeepsTheField();
    void anUnchangedEditClosesWithoutSaving();
    void theEditorHasAMaskedAuthKeyFieldThatSavesWithTheForm();
    void pasteImportsOnlyWhileTheConfigsPageIsInFront();
    void tabMovesThroughTheEditorsFields();
    void aToastStaysOffTheEditorsButtons();
    void clearEmptiesTheLogEvenWithASelection();
    void aHeldLogCatchesUpWhenTheSelectionGoes();
    void aShorterLogIsStillDrawn_data();
    void aShorterLogIsStillDrawn();
    void theLogsPageSaysWhenLoggingIsOff();
    void theUpdateLineDoesWhatItOffers();
    void restoringDefaultRoutesAsksFirst();
    void theKillSwitchPortsSwitchIsBoundToItsSetting();
    void privacySwitchesWorkIndependently();
    void theMinimizeToTraySwitchIsBoundToItsSetting();
    void anEmptyThroughVpnProfileShowsTheRuleControlsWithoutABanner();
    void theBuiltInProfileIsShownInTheUsersLanguage();
    void textOnTheAccentIsReadableInTheDarkTheme();
    void headingLinksStayOnANarrowPage_data();
    void headingLinksStayOnANarrowPage();
    void russianFitsAtTheDefaultWidth_data();
    void russianFitsAtTheDefaultWidth();
    void everyComponentLoadsOnItsOwn();
    void everyComponentLoadsOnItsOwn_data();
    void confirmDialogShowsTheThirdButtonOnlyWhenItHasOne();
    void confirmDialogAnswersReturnAndEscape();
    void aSecondConfirmQueuesInsteadOfReplacingTheLiveOne();
    void aLinkAsksOnceBeforeDisconnecting();
    void aLinksImportIsAnsweredByAClick();
    void aHotkeyNeedsAModifierAndBackspaceUnbinds();
    void aConfirmDialogTakesTheKeyboardFromAHotkeyField();
    void theUpdateArrowBendsUnderThePointerAndBack();
    void theUpdateArrowTurnsWhileItWorks();
    void theUpdateArrowBendsFromDownIntoAClockwiseCircle();
    void theConnectingLogoPulses();
    void onlyTheLogoConnects();
    void homeLeadsStraightToTheAddMenu();
    void whatAPopupCoversDoesNotLightUp();
    void theTrayConnectItemSaysWhatItDoes();
    void anUpdateIsAnnouncedOnce();
    void theConfigListSaysWhenItIsConnecting();
    void theWindowThemeWorksInBothModes();
    void noPropertyIsNamedLikeASignalHandler();
    void theHotkeyFieldFillStaysOpaque();
    void footerLinksUnderlineLikeTheOthers();
    void theEditorsBackArrowTakesANearMiss();
    void theEditorClosesWithOneToastWhenASecretCannotBeRead();
    void thePickerWaitsForTheScanWithoutFreezing();
    void applicationSelectionsWaitForApplyAndSurviveFiltering();
    void qrDialogFitsAndClearsItsSecretOnClose();
    void theSelectPopupFadesOutAndLetsGo();
    void aDoubleClickThatOpensTheAddMenuLeavesItOpen();
    void theCloseButtonAndATray();
    void theCloseButtonHidesToTheTrayWhenAsked();
    void theCloseButtonQuitsWithoutATrayEvenWhenMinimizeToTrayIsOn();
    void theMinimiseButtonStaysAMinimiseWhenMinimizeToTrayIsOn();
    void aTrayWithNoHostIsNotAPlaceToHideTheWindow();
    void theMinimiseButtonNeverHidesOrQuits();
    void aWindowManagersCloseQuitsWithATray();
    void aWindowManagersCloseQuitsWhenThereIsNoTray();
    void aClosingApplicationIsNotRefused();
    void aMinimiseTheWindowManagerIgnoredIsTakenBack();
    void aMinimiseTheWindowManagerHonouredIsLeftAlone();
    void aWindowRestoredOrDestroyedBeforeTheCheckIsNotTouched();
    void theDesktopSaysWhatCameOfAMinimise();
    void theDesktopAsksTheWindowManagerWhetherItMinimised();
    void aBringForwardThatTookEffectIsLeftAlone();
    void aBringForwardTheWindowManagerIgnoredMapsTheWindowAgain();
    void mappingTheWindowAgainKeepsItMaximised();
    void aWindowThatIsNeverWithdrawnIsMappedAtTheWaitCap();
    void aWindowManagerThatCannotBeAskedIsNotWaitedFor();
    void aHiddenWindowIsOnlyMapped();
    void aWindowHiddenDuringTheCheckStaysHidden();
    void aWindowThatWasActiveAndMovedOnIsNotMappedAgain();
    void aWindowActiveWhenRequestedAndMovedOnIsNotMappedAgain();
    void twoBringForwardsDuringOneCheckMapTheWindowAgainOnce();
    void aBringForwardDuringTheWaitEndsTheWait();
    void aBringForwardNeedsNoOneToTellWhatCameOfIt();
    void aWindowDestroyedDuringTheCheckOrTheWaitIsLeftAlone();
    void theDesktopKnowsWhetherThereIsATray();
    void theDesktopAsksWhetherTheTrayHasAHost();

private:
    QObject *loadPage(const char *qmlPath);

    QQmlEngine m_engine;
    MockBackend m_backend;
    MockDesktop m_desktop;
    MockShell m_shell;
    UiTheme m_theme;
};

namespace {

// A QML binding that names something which does not exist is not an error to the
// engine — it warns, leaves the property undefined, and carries on. On screen
// that is a blank where a value should be, or a control that does nothing, and it
// survives every test that only asks whether the page loaded. So the warnings are
// collected and a test that produced one fails.
//
// Only the engine's own diagnostics. "does not have a property called shell" is a
// different thing entirely — it comes from handing every component the same three
// initial properties on purpose, and is expected on the ones that take fewer.
QStringList g_qmlErrors;
QtMessageHandler g_previousHandler = nullptr;

void collectQmlErrors(QtMsgType type, const QMessageLogContext &ctx, const QString &msg)
{
    static const char *const kEngineErrors[] = {"ReferenceError", "TypeError",
                                                "Unable to assign", "Cannot assign"};
    for (const char *needle : kEngineErrors) {
        if (msg.contains(QLatin1String(needle))) {
            g_qmlErrors << msg;
            break;
        }
    }
    if (g_previousHandler != nullptr)
        g_previousHandler(type, ctx, msg);
}

} // namespace

void TestQmlUi::initTestCase()
{
    // The font the app ships, not whichever the machine has: every test that
    // measures a text, here and in widestLine(), measures Inter, on all three CI
    // systems alike. The fit tests below were laid out against fonts that differ
    // from one system to the next, and a result that depends on the runner's
    // fonts is a result for that runner.
    QVERIFY2(freetunnel::useInterFont(), "the Inter font did not load");
    QCOMPARE(QFontInfo(QGuiApplication::font()).family(), QStringLiteral("Inter"));
    // Icons load through backend.readBundledText — no QML XHR file access needed.
    m_engine.rootContext()->setContextProperty(QStringLiteral("backend"), &m_backend);
    m_engine.rootContext()->setContextProperty(QStringLiteral("desktop"), &m_desktop);
    // The drawn dialog rather than the platform's own: it is the one that has to
    // work where the desktop offers nothing, and it does not put a modal native
    // window in front of a CI runner.
    QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    // Chained, not replaced: the one already installed is Qt Test's, and it is
    // what turns a qWarning into the QWARN lines in the report.
    g_previousHandler = qInstallMessageHandler(collectQmlErrors);
}

void TestQmlUi::cleanup()
{
    const QStringList errors = g_qmlErrors;
    g_qmlErrors.clear();
    QVERIFY2(errors.isEmpty(), qPrintable(QStringLiteral("QML engine errors:\n  ")
                                          + errors.join(QStringLiteral("\n  "))));
}

// Every `text` in the tree. Chips are built by a Repeater inside a Flow, so
// there is no single object to ask; what a person would read off the screen is
// the union of all of them.
//
// Visual children as well as QObject ones: a Repeater's delegates are parented
// into the layout as items, and a walk that only followed QObject::children()
// found the page's fixed labels and not one chip — which is exactly the half
// that matters here.
static QStringList everyText(QObject *node)
{
    QStringList out;
    const QVariant text = node->property("text");
    if (text.isValid() && !text.toString().isEmpty())
        out << text.toString();
    QSet<QObject *> visited;
    const QObjectList children = node->children();
    for (QObject *child : children) {
        visited.insert(child);
        out << everyText(child);
    }
    if (auto *item = qobject_cast<QQuickItem *>(node)) {
        const QList<QQuickItem *> items = item->childItems();
        for (QQuickItem *child : items) {
            if (!visited.contains(child))
                out << everyText(child);
        }
    }
    return out;
}

QObject *TestQmlUi::loadPage(const char *qmlPath)
{
    QQmlComponent component(&m_engine, QUrl(QStringLiteral("qrc:/%1").arg(QLatin1String(qmlPath))));
    if (!QTest::qVerify(component.isReady(), "component.isReady()", component.errorString().toUtf8().constData(), __FILE__, __LINE__))
        return nullptr;
    QVariantMap props;
    props[QStringLiteral("shell")] = QVariant::fromValue(static_cast<QObject *>(&m_shell));
    props[QStringLiteral("backend")] = QVariant::fromValue(static_cast<QObject *>(&m_backend));
    props[QStringLiteral("theme")] = QVariant::fromValue(static_cast<QObject *>(&m_theme));
    QObject *root = component.createWithInitialProperties(props, m_engine.rootContext());
    if (!QTest::qVerify(root != nullptr, "root != nullptr", component.errorString().toUtf8().constData(), __FILE__, __LINE__))
        return nullptr;
    return root;
}

void TestQmlUi::homePageLoads()
{
    QObject *root = loadPage("pages/HomePage.qml");
    QVERIFY(root);
    QVERIFY(root->property("backend").isValid());
    delete root;
}

void TestQmlUi::configsPageLoads()
{
    QObject *root = loadPage("pages/ConfigsPage.qml");
    QVERIFY(root);
    delete root;
}

void TestQmlUi::splitPageLoads()
{
    QObject *root = loadPage("pages/SplitPage.qml");
    QVERIFY(root);
    delete root;
}

void TestQmlUi::geoListsShowStatusAndDirection()
{
    m_backend.geoLists = {QVariantMap{
        {QStringLiteral("id"), QStringLiteral("example")},
        {QStringLiteral("name"), QStringLiteral("Example sites")},
        {QStringLiteral("enabled"), true}, {QStringLiteral("bypass"), false},
        {QStringLiteral("busy"), false}, {QStringLiteral("entries"), 120},
        {QStringLiteral("skipped"), 0}, {QStringLiteral("updated"), QStringLiteral("01.11.2026 22:00")},
        {QStringLiteral("error"), QStringLiteral("Last update failed; cached list is available")}}};
    const auto reset = qScopeGuard([this] { m_backend.geoLists.clear(); });
    QObject *root = loadPage("components/GeoListsBlock.qml");
    QVERIFY(root);
    const auto texts = everyText(root);
    QVERIFY(texts.contains(QStringLiteral("Example sites")));
    QVERIFY(texts.contains(QStringLiteral("Through VPN")));
    QVERIFY(texts.contains(QStringLiteral("120 entries · 01.11.2026 22:00")));
    QVERIFY(texts.contains(QStringLiteral("Last update failed; cached list is available")));
    const QString previewDirectory = qEnvironmentVariable("FT_GEO_PREVIEW_DIR");
    if (!previewDirectory.isEmpty()) {
        QTranslator russian;
        QVERIFY(russian.load(QStringLiteral(":/i18n/freetunnel_ru.qm")));
        QCoreApplication::installTranslator(&russian);
        const auto removeTranslation = qScopeGuard([&] { QCoreApplication::removeTranslator(&russian); m_engine.retranslate(); });
        QVariantMap vpn = m_backend.geoLists.first().toMap();
        vpn[QStringLiteral("name")] = QString::fromUtf8("Заблокированные сайты в России");
        vpn[QStringLiteral("entries")] = 73515;
        vpn[QStringLiteral("error")] = QString{};
        QVariantMap direct = vpn;
        direct[QStringLiteral("id")] = QStringLiteral("ru");
        direct[QStringLiteral("name")] = QString::fromUtf8("Российские сайты");
        direct[QStringLiteral("entries")] = 1145;
        direct[QStringLiteral("bypass")] = true;
        m_backend.geoLists = {vpn, direct};
        emit m_backend.splitChanged();
        m_engine.retranslate();
        QQuickWindow window;
        window.setColor(QColor(QStringLiteral("#181818")));
        auto *item = qobject_cast<QQuickItem *>(root);
        QVERIFY(item);
        item->setParentItem(window.contentItem());
        item->setX(24); item->setY(24); item->setWidth(432);
        window.resize(480, 800); window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QTest::qWait(100);
        window.resize(480, int(std::ceil(item->implicitHeight())) + 48);
        QTest::qWait(100);
        QVERIFY(QDir().mkpath(previewDirectory));
        const QImage frame = window.grabWindow();
        QVERIFY(!frame.isNull());
        QVERIFY(frame.save(QDir(previewDirectory).filePath(QStringLiteral("geo-desktop-%1.png").arg(QSysInfo::kernelType()))));
        item->setParentItem(nullptr);
    }
    delete root;
}

// A rule is stored as a path, and the file at the end of that path is not what
// the person recognises: they picked "Firefox Web Browser" from a list and the
// file is called firefox. The mock's labels are deliberately not derivable from
// its rules, so a page that ignored them could not pass this by accident.
void TestQmlUi::splitPageNamesApplicationsTheWayThePickerDoes()
{
    QObject *root = loadPage("pages/SplitPage.qml");
    QVERIFY(root);
    const QStringList texts = everyText(root);
    QVERIFY2(texts.contains(QStringLiteral("Firefox Web Browser")),
             "the chip must say what the picker said");
    QVERIFY2(texts.contains(QStringLiteral("Some App")), "and so must the second one");
    QVERIFY2(!texts.contains(QStringLiteral("firefox")),
             "not the file name the rule happens to end with");
    delete root;
}

// Applications belong to the profile, the same as the addresses above them. The
// page has to show that: switch profile and the chips have to change, or the
// list is lying about what the tunnel will do.
void TestQmlUi::switchingProfileSwitchesTheApplicationList()
{
    QObject *root = loadPage("pages/SplitPage.qml");
    QVERIFY(root);
    QVERIFY2(everyText(root).contains(QStringLiteral("Firefox Web Browser")),
             "the Default profile's applications");

    m_backend.addProfile(QStringLiteral("Work"));
    m_backend.selectProfile(QStringLiteral("Work"));
    QCoreApplication::processEvents();
    QVERIFY2(!everyText(root).contains(QStringLiteral("Firefox Web Browser")),
             "a new profile starts with no applications of its own");

    m_backend.selectProfile(QStringLiteral("Default"));
    QCoreApplication::processEvents();
    QVERIFY2(everyText(root).contains(QStringLiteral("Firefox Web Browser")),
             "and switching back brings them back");
    delete root;
}

// Typing a name has to find the program. A name on its own is not a rule anyone
// should be asked to spell — it is only a way of pointing at one of the
// installed applications — so what the field offers comes from the same list the
// picker shows.
void TestQmlUi::typingAProgramNameOffersTheProgram()
{
    QObject *root = loadPage("pages/SplitPage.qml");
    QVERIFY(root);

    QObject *input = root->findChild<QObject *>(QStringLiteral("appPathInput"));
    QVERIFY2(input, "the path field");
    QObject *suggestions = root->findChild<QObject *>(QStringLiteral("appSuggestions"));
    QVERIFY2(suggestions, "the suggestion list");
    QVERIFY2(suggestions->property("rows").toList().isEmpty(), "nothing offered before anything is typed");

    input->setProperty("text", QStringLiteral("fire"));
    const QVariantList rows = suggestions->property("rows").toList();
    QCOMPARE(rows.size(), 1);
    QCOMPARE(rows.first().toMap().value(QStringLiteral("name")).toString(), QStringLiteral("Firefox"));

    // A name that matches nothing offers nothing, rather than everything.
    input->setProperty("text", QStringLiteral("nothing-is-called-this"));
    QVERIFY(suggestions->property("rows").toList().isEmpty());
    delete root;
}

void TestQmlUi::everyFileDialogActuallyOpens_data()
{
    QTest::addColumn<QString>("page");
    QTest::addColumn<QString>("dialog");

    QTest::newRow("choose an application") << QStringLiteral("AppPickerOverlay.qml")
                                           << QStringLiteral("appFileDialog");
    QTest::newRow("import a config") << QStringLiteral("pages/ConfigsPage.qml")
                                     << QStringLiteral("configImportDialog");
    QTest::newRow("export a config") << QStringLiteral("pages/ConfigsPage.qml")
                                     << QStringLiteral("configExportDialog");
    QTest::newRow("import a profile") << QStringLiteral("pages/SplitPage.qml")
                                      << QStringLiteral("profileImportDialog");
    QTest::newRow("export a profile") << QStringLiteral("pages/SplitPage.qml")
                                      << QStringLiteral("profileExportDialog");
    QTest::newRow("pick a certificate") << QStringLiteral("CreateConfigOverlay.qml")
                                        << QStringLiteral("certificateDialog");
}

// Every one of these opened nothing at all on a desktop with no native file
// dialog, and said so only on stderr: Qt.labs.platform falls back to Qt Widgets,
// which this application does not link — it is a QGuiApplication. Reported as
// "no file manager opens" for the application picker; choosing a config file or
// a certificate had been broken the same way for as long as they existed.
//
// AA_DontUseNativeDialogs is set for the whole test binary, so this exercises
// the drawn dialog — the one that has to exist when the desktop offers nothing —
// rather than opening a native modal window on a CI runner.
void TestQmlUi::multipleConfigFilesReachTheBackend()
{
    QObject *root = loadPage("pages/ConfigsPage.qml");
    QVERIFY(root);
    QObject *dialog = root->findChild<QObject *>(QStringLiteral("configImportDialog"));
    QVERIFY(dialog);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QList<QUrl> files{QUrl::fromLocalFile(directory.filePath(QStringLiteral("Work #1.toml"))),
                           QUrl::fromLocalFile(directory.filePath(QStringLiteral("Second.txt")))};
    for (const QUrl &url : files) {
        QFile file(url.toLocalFile());
        QVERIFY(file.open(QIODevice::WriteOnly));
    }
    QCOMPARE(dialog->property("fileMode").toInt(), 1); // FileDialog.OpenFiles
    // currentFiles is Qt's writable compatibility alias for selectedFiles.
    // Exercise our accepted handler with both URLs, including an escaped name.
    QVERIFY(dialog->setProperty("currentFiles", QVariant::fromValue(files)));
    QVERIFY(QMetaObject::invokeMethod(dialog, "accepted"));
    QCOMPARE(m_backend.importedFiles, QStringList({files[0].toString(), files[1].toString()}));
    delete root;
}

void TestQmlUi::everyFileDialogActuallyOpens()
{
    QFETCH(QString, page);
    QFETCH(QString, dialog);

    QQuickWindow window;
    window.resize(520, 640);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    m_shell.setEditIndex(-1);
    QQmlComponent component(&m_engine, QUrl(QStringLiteral("qrc:/%1").arg(page)));
    QVERIFY2(component.isReady(), qPrintable(component.errorString()));

    // The window has to be in place BEFORE creation finishes: a dialog looks for
    // it once, on component-complete. A Loader parents its item first, so this is
    // what the running application does; reparenting afterwards is not.
    QObject *root = component.beginCreate(m_engine.rootContext());
    QVERIFY2(root, qPrintable(component.errorString()));
    QVariantMap props;
    props[QStringLiteral("shell")] = QVariant::fromValue(static_cast<QObject *>(&m_shell));
    props[QStringLiteral("backend")] = QVariant::fromValue(static_cast<QObject *>(&m_backend));
    props[QStringLiteral("theme")] = QVariant::fromValue(static_cast<QObject *>(&m_theme));
    component.setInitialProperties(root, props);
    auto *item = qobject_cast<QQuickItem *>(root);
    QVERIFY(item);
    item->setParentItem(window.contentItem());
    item->setWidth(window.width());
    item->setHeight(window.height());
    component.completeCreate();

    QObject *fileDialog = root->findChild<QObject *>(dialog);
    QVERIFY2(fileDialog, qPrintable(QStringLiteral("no dialog called %1").arg(dialog)));
    QVERIFY2(!fileDialog->property("visible").toBool(), "not open before it is opened");

    QVERIFY(QMetaObject::invokeMethod(fileDialog, "open"));
    QTRY_VERIFY_WITH_TIMEOUT(fileDialog->property("visible").toBool(), 5000);
    QVERIFY(QMetaObject::invokeMethod(fileDialog, "close"));
    QTRY_VERIFY(!fileDialog->property("visible").toBool());
    delete root;
}

void TestQmlUi::settingsPageLoads()
{
    QObject *root = loadPage("pages/SettingsPage.qml");
    QVERIFY(root);
    delete root;
}

void TestQmlUi::logsPageLoads()
{
    QObject *root = loadPage("pages/LogsPage.qml");
    QVERIFY(root);
    delete root;
}

void TestQmlUi::createConfigOverlayLoads()
{
    m_shell.setEditIndex(-1);
    QObject *root = loadPage("CreateConfigOverlay.qml");
    QVERIFY(root);
    delete root;
}

void TestQmlUi::mainWindowLoads()
{
    QQmlComponent component(&m_engine, QUrl(QStringLiteral("qrc:/Main.qml")));
    QVERIFY2(component.isReady(), component.errorString().toUtf8().constData());
    QObject *root = component.create();
    QVERIFY2(root, component.errorString().toUtf8().constData());
    QVERIFY(qobject_cast<QQuickWindow *>(root));
    delete root;
}

void TestQmlUi::mainWindowPageNavigation()
{
    QQmlComponent component(&m_engine, QUrl(QStringLiteral("qrc:/Main.qml")));
    QVERIFY2(component.isReady(), component.errorString().toUtf8().constData());
    QObject *root = component.create();
    QVERIFY(root);
    // Writing an int and reading it back cannot fail. What navigation is FOR is
    // the Loader the property drives — onCurrentPageChanged calls setSource with
    // pagePaths[currentPage] and pageProps(), and neither of those was observed
    // by anything: the per-page tests build each page directly with their own
    // property map and never go through this path at all. A page that failed to
    // load left this green.
    QObject *loader = root->findChild<QObject *>(QStringLiteral("pageLoader"));
    QVERIFY2(loader, "the page Loader");
    for (int page = 0; page < 5; ++page) {
        root->setProperty("currentPage", page);
        QCoreApplication::processEvents();
        QCOMPARE(root->property("currentPage").toInt(), page);
        QCOMPARE(loader->property("status").toInt(), 1); // Loader.Ready
        QVERIFY2(loader->property("item").value<QObject *>() != nullptr,
                 "navigation has to produce a page, not just set a number");
    }
    delete root;
}

// The pages instantiate most of these, but not all on every path — a component
// behind a Loader or a conditional can be broken for weeks and only show up as
// an empty panel when a user finally opens it. Loading each one on its own turns
// that into a build failure.
void TestQmlUi::everyComponentLoadsOnItsOwn_data()
{
    QTest::addColumn<QString>("path");
    // Read out of the resource rather than listed here. A hand-written list
    // covers the components that existed when it was written, and the next one
    // added is exactly the one nobody thinks to add to it — so the check would
    // be weakest against the newest code, which is where it is needed most.
    QDirIterator it(QStringLiteral(":/components"), {QStringLiteral("*.qml")}, QDir::Files);
    int found = 0;
    while (it.hasNext()) {
        const QString path = it.next().mid(2); // ":/components/Foo.qml" -> "components/Foo.qml"
        QTest::newRow(path.toUtf8().constData()) << path;
        ++found;
    }
    // An empty iteration would report a pass for every component at once, which
    // is the one result this test must never be able to give.
    QVERIFY(found > 0);
    // These two predate components/ and still sit at the top of the tree, where
    // everything else is a page or a window that needs a whole context.
    for (const char *p : {"Field.qml", "Toggle.qml"})
        QTest::newRow(p) << QString::fromLatin1(p);
}

// Click the title-bar button with the tray availability reported by this platform.
void TestQmlUi::clickingTheTitleBarCloseUsesTheAvailableTray()
{
#ifdef Q_OS_MACOS
    // There is no ✕ of ours there. macOS keeps its native traffic lights, the
    // window controls this is about are drawn only where the window is
    // frameless, and closing goes through installMacWindowCloseToTray instead —
    // to a Dock icon, which is always a way back whatever the tray is doing.
    QSKIP("the custom window controls exist only on Linux and Windows");
#else
    QQmlComponent component(&m_engine, QUrl(QStringLiteral("qrc:/Main.qml")));
    QVERIFY2(component.isReady(), qPrintable(component.errorString()));
    QObject *root = component.create();
    QVERIFY2(root, qPrintable(component.errorString()));

    QObject *tray = root->findChild<QObject *>(QStringLiteral("systemTray"));
    QVERIFY2(tray, "the tray icon");
    const bool trayAvailable = tray->property("available").toBool();

    auto *window = qobject_cast<QQuickWindow *>(root);
    QVERIFY(window);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));

    auto *close = root->findChild<QQuickItem *>(QStringLiteral("windowCloseButton"));
    QVERIFY2(close, "the window's own close button");
    // A click on something invisible lands nowhere and proves nothing, which is
    // how this first passed everywhere and then failed on the platform that does
    // not draw it.
    QVERIFY2(close->isVisible(), "and it has to be on screen for a click to mean anything");
    QVERIFY(!m_backend.applicationClosingDown());

#ifdef Q_OS_LINUX
    const int hides = m_desktop.hideRequests;
    const int minimises = m_desktop.minimizeRequests;
#endif
    // A real click rather than the signal: what is being tested is the handler
    // the button actually has, reached the way a person reaches it.
    const QPointF centre =
            close->mapToScene(QPointF(close->width() / 2.0, close->height() / 2.0));
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, centre.toPoint());
    QCoreApplication::processEvents();

#ifdef Q_OS_LINUX
    QVERIFY(!m_backend.applicationClosingDown());
    QCOMPARE(m_desktop.hideRequests, hides + (trayAvailable ? 1 : 0));
    QCOMPARE(m_desktop.minimizeRequests, minimises + (trayAvailable ? 0 : 1));
#else
    QCOMPARE(m_backend.applicationClosingDown(), !trayAvailable);
#endif
    delete root;
#endif
}

void TestQmlUi::everyComponentLoadsOnItsOwn()
{
    QFETCH(QString, path);
    QObject *root = loadPage(path.toLatin1().constData());
    QVERIFY(root);
    delete root;
}

// The deep-link dialog grew a third button so a link that collides with an
// existing config can offer Replace next to Add copy. Every other caller —
// delete a config, remove a profile — must still get two buttons: an extra
// destructive-looking action appearing in those would be its own bug.
// Return confirms and Escape cancels, but Return only after the dialog has been
// on screen for a moment. A deep link can raise this dialog with no warning while
// the user is typing, and a keystroke already in flight must not answer a
// question nobody has read yet.
void TestQmlUi::confirmDialogAnswersReturnAndEscape()
{
    QObject *root = loadPage("components/ConfirmDialog.qml");
    QVERIFY(root);
    auto *item = qobject_cast<QQuickItem *>(root);
    QVERIFY(item);
    QQuickWindow window;
    item->setParentItem(window.contentItem());
    item->setWidth(400);
    item->setHeight(400);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    QSignalSpy confirmed(root, SIGNAL(confirmed()));
    QVERIFY(confirmed.isValid());

    QMetaObject::invokeMethod(root, "open");
    QVERIFY(root->property("visible").toBool());

    // Immediately after opening the dialog is deliberately deaf to Return.
    QVERIFY(!root->property("armed").toBool());
    QTest::keyClick(&window, Qt::Key_Return);
    QCOMPARE(confirmed.count(), 0);
    QVERIFY2(root->property("visible").toBool(),
             "Return closed the dialog before it had been on screen long enough to read");

    // Once armed, Return is the confirm button.
    QTRY_VERIFY(root->property("armed").toBool());
    QTest::keyClick(&window, Qt::Key_Return);
    QCOMPARE(confirmed.count(), 1);
    QVERIFY(!root->property("visible").toBool());

    // Escape cancels: the dialog closes and confirmed() must NOT fire.
    QMetaObject::invokeMethod(root, "open");
    QTRY_VERIFY(root->property("armed").toBool());
    QTest::keyClick(&window, Qt::Key_Escape);
    QVERIFY(!root->property("visible").toBool());
    QCOMPARE(confirmed.count(), 1);

    // The three-button form is the deep-link name collision: its primary action
    // replaces an existing config with one a link chose, so there is no answer
    // safe enough to be the keyboard default and Return must stay inert.
    root->setProperty("altText", QStringLiteral("Add copy"));
    QMetaObject::invokeMethod(root, "open");
    QTRY_VERIFY(root->property("armed").toBool());
    QTest::keyClick(&window, Qt::Key_Return);
    QCOMPARE(confirmed.count(), 1);
    QVERIFY(root->property("visible").toBool());

    // A two-button question can ask for the same: a link's request to turn the
    // VPN off is answered by clicking, and Escape still cancels it.
    QMetaObject::invokeMethod(root, "close");
    root->setProperty("altText", QString());
    root->setProperty("returnConfirms", false);
    QMetaObject::invokeMethod(root, "open");
    QTRY_VERIFY(root->property("armed").toBool());
    QTest::keyClick(&window, Qt::Key_Return);
    QTest::keyClick(&window, Qt::Key_Enter);
    QCOMPARE(confirmed.count(), 1);
    QVERIFY(root->property("visible").toBool());
    QTest::keyClick(&window, Qt::Key_Escape);
    QVERIFY(!root->property("visible").toBool());
}

void TestQmlUi::confirmDialogShowsTheThirdButtonOnlyWhenItHasOne()
{
    QObject *root = loadPage("components/ConfirmDialog.qml");
    QVERIFY(root);

    // A Quick item reports EFFECTIVE visibility, which stays false while it is
    // not in a scene — so put it in a window before judging any of it.
    auto *item = qobject_cast<QQuickItem *>(root);
    QVERIFY(item);
    QQuickWindow window;
    item->setParentItem(window.contentItem());
    window.show();

    QObject *alternate = root->findChild<QObject *>(QStringLiteral("alternateButton"));
    QVERIFY2(alternate, "the dialog has no alternate button at all");
    QVERIFY(root->findChild<QObject *>(QStringLiteral("cancelButton")));
    QVERIFY(root->findChild<QObject *>(QStringLiteral("confirmButton")));

    // The dialog starts hidden and open()/close() drive it. A child item reports
    // EFFECTIVE visibility, so the buttons can only be judged while it is open.
    QVERIFY(!root->property("visible").toBool());
    QMetaObject::invokeMethod(root, "open");
    QVERIFY(root->property("visible").toBool());

    // Default: a plain two-button confirmation, as every delete/remove uses.
    QVERIFY2(!alternate->property("visible").toBool(),
             "a third button showed up in an ordinary confirmation");

    root->setProperty("altText", QStringLiteral("Add copy"));
    QVERIFY2(alternate->property("visible").toBool(),
             "the collision dialog offers no way to add a copy");

    QMetaObject::invokeMethod(root, "close");
    QVERIFY(!root->property("visible").toBool());
}

// Main.qml carries a comment describing a bug that already happened: a second
// confirm request used to overwrite the live dialog in place, so the user
// answered a question they never read, with the buttons of the previous one, and
// the callback that ran belonged to the new one. Deep links arrive
// asynchronously and can legitimately land back to back, so the fix was to queue.
//
// Nothing tested the queue. Both halves could be deleted — the queueing itself
// and the Qt.callLater that defers the next dialog — with the suite still green.
// Checked first that a QML edit reaches this binary at all, by breaking Main.qml
// on purpose and watching qml_ui fail: a mutation that never got into the
// resource would have "survived" for the wrong reason entirely.
void TestQmlUi::aSecondConfirmQueuesInsteadOfReplacingTheLiveOne()
{
    QQmlComponent component(&m_engine, QUrl(QStringLiteral("qrc:/Main.qml")));
    QVERIFY2(component.isReady(), component.errorString().toUtf8().constData());
    QScopedPointer<QObject> root(component.create());
    QVERIFY2(!root.isNull(), component.errorString().toUtf8().constData());

    // The dialog is an unnamed child of the window; find it by the property set it
    // exposes rather than by an id C++ cannot see.
    QObject *dialog = nullptr;
    const QList<QObject *> children = root->findChildren<QObject *>();
    for (QObject *child : children) {
        if (child->property("confirmText").isValid() && child->property("armed").isValid()) {
            dialog = child;
            break;
        }
    }
    QVERIFY2(dialog, "could not find the confirm dialog inside Main.qml");

    auto showConfirm = [&](const QString &message) {
        return QMetaObject::invokeMethod(root.data(), "showConfirm",
                                         Q_ARG(QVariant, QVariant(message)),
                                         Q_ARG(QVariant, QVariant(QStringLiteral("Yes"))),
                                         Q_ARG(QVariant, QVariant()));
    };

    QVERIFY(showConfirm(QStringLiteral("first question")));
    QVERIFY(dialog->property("visible").toBool());
    QCOMPARE(dialog->property("text").toString(), QStringLiteral("first question"));

    // The second request must wait its turn, and the dialog on screen must still
    // be asking the first question — that is the whole point.
    QVERIFY(showConfirm(QStringLiteral("second question")));
    QCOMPARE(root->property("confirmQueue").toList().size(), 1);
    QVERIFY2(dialog->property("text").toString() == QStringLiteral("first question"),
             "the second request replaced the question already on screen");

    // Answering the first hands over to the second, deferred so the current answer
    // runs before confirmCb is reassigned.
    QVERIFY(QMetaObject::invokeMethod(dialog, "close"));
    QTRY_COMPARE(dialog->property("text").toString(), QStringLiteral("second question"));
    QVERIFY(dialog->property("visible").toBool());
    QCOMPARE(root->property("confirmQueue").toList().size(), 0);

    // And nothing queues behind the last one.
    QVERIFY(QMetaObject::invokeMethod(dialog, "close"));
    QTRY_VERIFY(!dialog->property("visible").toBool());

    // The other half of the fix is that showNextConfirm is DEFERRED. The dialog
    // clears `visible` before it emits confirmed(), so handing over inline would
    // reassign win.confirmCb before the answer to the question on screen had run —
    // the user confirms one thing and a different callback fires. Queueing alone
    // does not prevent that, and the check above cannot see it, because close()
    // never emits confirmed() at all.
    //
    // Driven exactly as the confirm button does it: visible = false, then
    // confirmed(). The callbacks record into the mock backend because a QML
    // closure has nowhere else to write that C++ can read back.
    m_backend.setProperty("confirmLog", QString());
    QQmlExpression setup(qmlContext(root.data()), root.data(),
                         QStringLiteral(
                                 "showConfirm('first', 'Yes', function() { "
                                 "    backend.confirmLog = backend.confirmLog + 'A' });"
                                 "showConfirm('second', 'Yes', function() { "
                                 "    backend.confirmLog = backend.confirmLog + 'B' });"));
    setup.evaluate();
    QVERIFY2(!setup.hasError(), qPrintable(setup.error().toString()));
    QCOMPARE(dialog->property("text").toString(), QStringLiteral("first"));

    dialog->setProperty("visible", false);
    QVERIFY(QMetaObject::invokeMethod(dialog, "confirmed"));
    QCOMPARE(m_backend.property("confirmLog").toString(), QStringLiteral("A"));

    // Only now does the second question appear, with its own callback intact.
    QTRY_COMPARE(dialog->property("text").toString(), QStringLiteral("second"));
    dialog->setProperty("visible", false);
    QVERIFY(QMetaObject::invokeMethod(dialog, "confirmed"));
    QCOMPARE(m_backend.property("confirmLog").toString(), QStringLiteral("AB"));
}

// A freetunnel:// link that would turn the VPN off is asked about, and the
// question has to be answerable: a yes disconnects. A page can open the link as
// often as it likes, and every one used to be a dialog of its own to dismiss.
//
// And only a click answers yes. The page chose the moment the question comes up,
// with the window brought forward to take the keys, so a page that has the user
// hold Enter first had auto-repeat answer Disconnect as soon as the dialog armed.
// Checked on both ways it reaches the screen, directly and from the queue behind
// another question, since the queue carries the setting separately.
void TestQmlUi::aLinkAsksOnceBeforeDisconnecting()
{
    QQmlComponent component(&m_engine, QUrl(QStringLiteral("qrc:/Main.qml")));
    QVERIFY2(component.isReady(), component.errorString().toUtf8().constData());
    QScopedPointer<QObject> root(component.create());
    QVERIFY2(!root.isNull(), component.errorString().toUtf8().constData());
    auto *window = qobject_cast<QQuickWindow *>(root.data());
    QVERIFY(window);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    QObject *dialog = root->findChild<QObject *>(QStringLiteral("windowConfirm"));
    QVERIFY(dialog);

    m_backend.setConnected(true);
    auto restore = qScopeGuard([&] { m_backend.setConnected(false); });
    QVERIFY(QMetaObject::invokeMethod(&m_backend, "deepLinkDisconnectConfirmationRequired"));
    QVERIFY2(dialog->property("visible").toBool(), "a link that disconnects was not asked about");
    QCOMPARE(dialog->property("confirmText").toString(), QStringLiteral("Disconnect"));
    const QString question = dialog->property("text").toString();
    QVERIFY(!question.isEmpty());

    // A click already on its way when the window comes forward lands on the
    // question before anyone has read it: a click is no answer until the dialog
    // has armed, just as Return is not.
    auto *button = dialog->findChild<QQuickItem *>(QStringLiteral("confirmButton"));
    QVERIFY(button);
    const QPoint onDisconnect =
            button->mapToScene(QPointF(button->width() / 2, button->height() / 2)).toPoint();
    QVERIFY(!dialog->property("armed").toBool());
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, onDisconnect);
    QVERIFY2(m_backend.connected(), "a click before the question armed answered Disconnect");
    QVERIFY(dialog->property("visible").toBool());

    QVERIFY(QMetaObject::invokeMethod(&m_backend, "deepLinkDisconnectConfirmationRequired"));
    QVERIFY(QMetaObject::invokeMethod(&m_backend, "deepLinkDisconnectConfirmationRequired"));
    QCOMPARE(root->property("confirmQueue").toList().size(), 0);
    QCOMPARE(dialog->property("text").toString(), question);
    QVERIFY(m_backend.connected()); // nothing happens before the answer

    // Return held past the arming delay, as auto-repeat sends it.
    const auto holdReturn = [&] {
        if (!QTest::qWaitFor([&] { return dialog->property("armed").toBool(); }))
            return false;
        QTest::keyClick(window, Qt::Key_Return);
        QTest::keyClick(window, Qt::Key_Enter);
        return true;
    };
    QVERIFY(holdReturn());
    QVERIFY2(dialog->property("visible").toBool() && m_backend.connected(),
             "Return answered Disconnect to a question a link put up");
    QTest::keyClick(window, Qt::Key_Escape); // Escape still says no
    QVERIFY(!dialog->property("visible").toBool());
    QVERIFY(m_backend.connected());

    // Behind another question: it waits its turn, still once, and comes up just
    // as deaf to Return.
    QVERIFY(QMetaObject::invokeMethod(root.data(), "showConfirm",
                                      Q_ARG(QVariant, QStringLiteral("Import it?")),
                                      Q_ARG(QVariant, QStringLiteral("Import")),
                                      Q_ARG(QVariant, QVariant())));
    QVERIFY(QMetaObject::invokeMethod(&m_backend, "deepLinkDisconnectConfirmationRequired"));
    QVERIFY(QMetaObject::invokeMethod(&m_backend, "deepLinkDisconnectConfirmationRequired"));
    QCOMPARE(root->property("confirmQueue").toList().size(), 1);
    QTest::keyClick(window, Qt::Key_Escape);
    QTRY_COMPARE(dialog->property("text").toString(), question);
    QVERIFY(holdReturn());
    QVERIFY2(dialog->property("visible").toBool() && m_backend.connected(),
             "Return answered Disconnect to a link's question that had waited in the queue");

    // A click on Disconnect, once armed, is the answer.
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, onDisconnect);
    QVERIFY2(!m_backend.connected(), "confirming did not disconnect");
    // And no second copy of the question comes up behind it.
    QTest::qWait(50);
    QVERIFY(!dialog->property("visible").toBool());
}

// A tt:// link's import question is answered the same way: any page can open
// one, at a moment of its choosing, so neither a held Return nor a click that
// arrives as the question does may import the config it carries.
void TestQmlUi::aLinksImportIsAnsweredByAClick()
{
    QQmlComponent component(&m_engine, QUrl(QStringLiteral("qrc:/Main.qml")));
    QVERIFY2(component.isReady(), component.errorString().toUtf8().constData());
    QScopedPointer<QObject> root(component.create());
    QVERIFY2(!root.isNull(), component.errorString().toUtf8().constData());
    auto *window = qobject_cast<QQuickWindow *>(root.data());
    QVERIFY(window);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    QObject *dialog = root->findChild<QObject *>(QStringLiteral("windowConfirm"));
    QVERIFY(dialog);
    QSignalSpy imported(&m_backend, SIGNAL(configImported(QString)));
    QVERIFY(imported.isValid());

    QVERIFY(QMetaObject::invokeMethod(&m_backend, "deepLinkImportConfirmationRequired",
                                      Q_ARG(QString, QStringLiteral("Add a VPN server from this link?")),
                                      Q_ARG(QString, QStringLiteral("tt://example")),
                                      Q_ARG(QString, QString())));
    QVERIFY2(dialog->property("visible").toBool(), "a link's import was not asked about");
    QCOMPARE(dialog->property("confirmText").toString(), QStringLiteral("Import"));
    auto *button = dialog->findChild<QQuickItem *>(QStringLiteral("confirmButton"));
    QVERIFY(button);
    const QPoint onImport =
            button->mapToScene(QPointF(button->width() / 2, button->height() / 2)).toPoint();

    QVERIFY(!dialog->property("armed").toBool());
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, onImport);
    QCOMPARE(imported.count(), 0);
    QVERIFY(dialog->property("visible").toBool());

    QTRY_VERIFY(dialog->property("armed").toBool());
    QTest::keyClick(window, Qt::Key_Return);
    QTest::keyClick(window, Qt::Key_Enter);
    QVERIFY2(dialog->property("visible").toBool() && imported.isEmpty(),
             "Return answered Import to a question a link put up");

    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, onImport);
    QCOMPARE(imported.count(), 1);
    QVERIFY(!dialog->property("visible").toBool());
}

namespace {

QObject *createMainWindow(QQmlEngine &engine)
{
    QQmlComponent component(&engine, QUrl(QStringLiteral("qrc:/Main.qml")));
    if (!component.isReady())
        qWarning("%s", qPrintable(component.errorString()));
    QObject *root = component.create();
    // Positions are only meaningful once the window has been laid out: until the
    // platform has sized it, the content item is 0 wide and everything anchored to
    // its right edge sits at x = 0.
    if (auto *window = qobject_cast<QQuickWindow *>(root)) {
        if (!QTest::qWaitFor([window] { return window->contentItem()->width() > 0; }, 3000))
            qWarning("the main window was never laid out");
    }
    return root;
}

} // namespace

// The Windows window agent finds the title bar, the three buttons and the nav row
// by objectName with findChild(). Anything it cannot find it silently leaves
// unregistered — and an unregistered maximise button is Snap Layouts never
// appearing, on a platform nobody here can look at. This is the contract, checked
// on the platform that can run it. It is not hypothetical: the buttons were first
// written with a Repeater, whose delegates findChild() cannot reach.
void TestQmlUi::everythingTheWindowsAgentLooksForCanBeFound()
{
    m_desktop.setLayout({}, {QStringLiteral("minimize"), QStringLiteral("maximize"), QStringLiteral("close")});
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    for (const char *name : {"titleBar", "windowMinButton", "windowMaxButton", "windowCloseRect", "navRow"})
        QVERIFY2(root->findChild<QQuickItem *>(QLatin1String(name)), name);
    delete root;
}

// Which buttons exist, and on which side, is the desktop's choice. Pop!_OS has no
// maximise button; a layout set in Tweaks can put everything on the left.
void TestQmlUi::theWindowButtonsFollowTheDesktopLayout()
{
#ifdef Q_OS_MACOS
    QSKIP("macOS keeps AppKit's own window buttons; these are drawn only on Linux and Windows");
#endif
    m_desktop.setLayout({}, {QStringLiteral("minimize"), QStringLiteral("close")});
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    // No maximise where the desktop has none — and nothing left answering to its
    // name either, or the Windows agent would register a button nobody can see.
    QVERIFY2(!root->findChild<QQuickItem *>(QStringLiteral("windowMaxButton")),
             "no maximise button where the desktop has none");
    auto *close = root->findChild<QQuickItem *>(QStringLiteral("windowCloseRect"));
    QVERIFY(close && close->isVisible());
    const qreal width = root->property("width").toReal();
    QVERIFY2(close->mapToScene(QPointF(0, 0)).x() > width / 2, "close on the right");
    delete root;

    m_desktop.setLayout({QStringLiteral("close"), QStringLiteral("minimize")}, {});
    root = createMainWindow(m_engine);
    QVERIFY(root);
    close = root->findChild<QQuickItem *>(QStringLiteral("windowCloseRect"));
    auto *min = root->findChild<QQuickItem *>(QStringLiteral("windowMinButton"));
    QVERIFY(close && min && close->isVisible() && min->isVisible());
    QVERIFY2(close->mapToScene(QPointF(0, 0)).x() < width / 2, "close moved to the left");
    QVERIFY2(close->mapToScene(QPointF(0, 0)).x() < min->mapToScene(QPointF(0, 0)).x(),
             "and in the order the layout gives");
    delete root;

    m_desktop.setLayout({}, {QStringLiteral("minimize"), QStringLiteral("maximize"), QStringLiteral("close")});
}

// The agent decides what is title bar by geometry alone, knowing nothing of what
// is drawn over it, so the item it uses has to be switched off while an overlay
// or a popup covers the band — or the click meant to close the overlay would
// drag the window instead.
void TestQmlUi::theTitleBarStepsAsideForOverlays()
{
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *bar = root->findChild<QQuickItem *>(QStringLiteral("titleBar"));
    QVERIFY(bar);
    QVERIFY(bar->isEnabled());
    root->setProperty("overlay", QStringLiteral("create"));
    QCoreApplication::processEvents();
    QVERIFY2(!bar->isEnabled(), "not a drag handle under an open overlay");
    root->setProperty("overlay", QString());
    QCoreApplication::processEvents();
    QVERIFY(bar->isEnabled());
    delete root;
}

// What a title bar does when clicked is the desktop's setting, dispatched by name.
void TestQmlUi::titleBarClicksDoWhatTheDesktopSays()
{
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    const int before = m_desktop.menuRequests;
    QMetaObject::invokeMethod(root, "titlebarAction", Q_ARG(QVariant, QStringLiteral("menu")));
    QCOMPARE(m_desktop.menuRequests, before + 1);
    // Actions this window cannot perform do nothing at all, rather than something
    // else — a shade request must not, say, maximise.
    QMetaObject::invokeMethod(root, "titlebarAction", Q_ARG(QVariant, QStringLiteral("toggle-shade")));
    QCOMPARE(m_desktop.menuRequests, before + 1);
    delete root;
}

// Driven with real mouse events rather than by calling titlebarAction, because
// what matters is which gesture reaches which action. A move hands the pointer to
// the window manager; started on the press, as it once was, it would swallow the
// second click of every double-click.
void TestQmlUi::aTitleBarPressIsNotYetAMove()
{
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = qobject_cast<QQuickWindow *>(root);
    QVERIFY(window);
    // Mid-band: below the resize grip, above the nav, clear of the buttons.
    const QPoint at(window->width() / 2, 20);
    const int drags = m_backend.windowDrags;
    const int menus = m_desktop.menuRequests;

#ifdef Q_OS_MACOS
    // macOS is the exception, on purpose: the press goes straight to AppKit
    // (macHandleTitlebarPress), which tells a drag from a double-click itself and
    // does what Desktop & Dock says for the latter. So the move is handed over at
    // once, and nothing here acts on a double-click on top of AppKit.
    QTest::mousePress(window, Qt::LeftButton, {}, at);
    QCOMPARE(m_backend.windowDrags, drags + 1);
    QTest::mouseRelease(window, Qt::LeftButton, {}, at);
    m_desktop.setProperty("doubleClickAction", QStringLiteral("menu"));
    QTest::mouseDClick(window, Qt::LeftButton, {}, at);
    QCOMPARE(m_desktop.menuRequests, menus);
    m_desktop.setProperty("doubleClickAction", QStringLiteral("toggle-maximize"));
    delete root;
    return;
#endif

    QTest::mousePress(window, Qt::LeftButton, {}, at);
    QCOMPARE(m_backend.windowDrags, drags);
    QTest::mouseMove(window, at + QPoint(2, 0));
    QCOMPARE(m_backend.windowDrags, drags); // a tremor is not a drag
    QTest::mouseMove(window, at + QPoint(40, 0));
    QCOMPARE(m_backend.windowDrags, drags + 1);
    QTest::mouseMove(window, at + QPoint(80, 0));
    QCOMPARE(m_backend.windowDrags, drags + 1); // one move per press
    QTest::mouseRelease(window, Qt::LeftButton, {}, at + QPoint(80, 0));

    // A double-click does what the desktop says, and moves nothing. "menu" here
    // only because it is the action the mock can count.
    m_desktop.setProperty("doubleClickAction", QStringLiteral("menu"));
    QTest::mouseDClick(window, Qt::LeftButton, {}, at);
    QCOMPARE(m_desktop.menuRequests, menus + 1);
    QCOMPARE(m_backend.windowDrags, drags + 1);
    m_desktop.setProperty("doubleClickAction", QStringLiteral("toggle-maximize"));

    // A right-click is the window menu on the press, as on a real title bar.
    QTest::mousePress(window, Qt::RightButton, {}, at);
    QCOMPARE(m_desktop.menuRequests, menus + 2);
    QTest::mouseRelease(window, Qt::RightButton, {}, at);
    delete root;
}

namespace {

// Says what Qt tells the QML about light and dark, for as long as it lives. The
// offscreen platform's own theme cannot be asked to change its answer — it
// ignores QStyleHints::setColorScheme — so it is stood in for, and put back.
class QtSays : public QPlatformTheme {
public:
    explicit QtSays(Qt::ColorScheme scheme)
        : m_scheme(scheme), m_previous(QGuiApplicationPrivate::platform_theme)
    {
        QGuiApplicationPrivate::platform_theme = this;
        announce();
    }
    ~QtSays() override
    {
        QGuiApplicationPrivate::platform_theme = m_previous;
        announce();
    }
    Qt::ColorScheme colorScheme() const override { return m_scheme; }
    void set(Qt::ColorScheme scheme)
    {
        m_scheme = scheme;
        announce();
    }

private:
    static void announce()
    {
        QWindowSystemInterface::handleThemeChange<QWindowSystemInterface::SynchronousDelivery>();
    }
    Qt::ColorScheme m_scheme;
    QPlatformTheme *m_previous;
};

} // namespace

// On GNOME and Pop!_OS outside Flatpak Qt 6.8 reports Unknown, and a dark desktop
// got a light window. The desktop's own setting fills in then, and only then.
void TestQmlUi::theDesktopDecidesDarkOnlyWhenQtCannot()
{
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);

    // Every pairing of what Qt says with what the desktop says.
    const int unknown = int(Qt::ColorScheme::Unknown);
    const int light = int(Qt::ColorScheme::Light);
    const int dark = int(Qt::ColorScheme::Dark);
    const struct {
        int qt;
        int desktop;
        bool isDark;
    } cases[] = {
        {unknown, unknown, false}, {unknown, light, false}, {unknown, dark, true},
        // Where Qt knows, it is right — including against the desktop.
        {light, unknown, false}, {light, light, false}, {light, dark, false},
        {dark, unknown, true}, {dark, light, true}, {dark, dark, true},
    };
    for (const auto &c : cases) {
        QVariant isDark;
        QVERIFY(QMetaObject::invokeMethod(root, "systemDarkFrom", Q_RETURN_ARG(QVariant, isDark),
                                          Q_ARG(QVariant, c.qt), Q_ARG(QVariant, c.desktop)));
        QVERIFY2(isDark.toBool() == c.isDark,
                 qPrintable(QStringLiteral("Qt %1, desktop %2").arg(c.qt).arg(c.desktop)));
    }

    // And through to the palette, on a platform where Qt does not know — the
    // offscreen one the tests run on reports Unknown, as Qt's GNOME theme does.
    QCOMPARE(QGuiApplication::styleHints()->colorScheme(), Qt::ColorScheme::Unknown);
    auto *theme = root->property("theme").value<QObject *>();
    QVERIFY(theme);
    m_backend.setThemeMode(QStringLiteral("system"));
    m_desktop.setProperty("colorScheme", QVariant::fromValue(Qt::ColorScheme::Dark));
    QVERIFY(theme->property("dark").toBool());
    m_desktop.setProperty("colorScheme", QVariant::fromValue(Qt::ColorScheme::Light));
    QVERIFY(!theme->property("dark").toBool());
    m_desktop.setProperty("colorScheme", QVariant::fromValue(Qt::ColorScheme::Unknown));
    QVERIFY(!theme->property("dark").toBool());
    // Where Qt does know, its answer decides, through the window's own binding —
    // and on Windows and macOS it is the only thing that ever does.
    {
        QtSays qt(Qt::ColorScheme::Dark);
        QCOMPARE(QGuiApplication::styleHints()->colorScheme(), Qt::ColorScheme::Dark);
        m_desktop.setProperty("colorScheme", QVariant::fromValue(Qt::ColorScheme::Light));
        QVERIFY(theme->property("dark").toBool());
        qt.set(Qt::ColorScheme::Light);
        m_desktop.setProperty("colorScheme", QVariant::fromValue(Qt::ColorScheme::Dark));
        QVERIFY(!theme->property("dark").toBool());
    }
    QCOMPARE(QGuiApplication::styleHints()->colorScheme(), Qt::ColorScheme::Unknown);
    QVERIFY(theme->property("dark").toBool()); // Qt knows nothing again: the desktop's dark

    // A choice made in the app is not overruled by the desktop.
    m_desktop.setProperty("colorScheme", QVariant::fromValue(Qt::ColorScheme::Dark));
    m_backend.setThemeMode(QStringLiteral("light"));
    QVERIFY(!theme->property("dark").toBool());

    m_backend.setThemeMode(QStringLiteral("dark"));
    m_desktop.setProperty("colorScheme", QVariant::fromValue(Qt::ColorScheme::Unknown));
    delete root;
}

// The tray menu's «Show FreeTunnel» is the user asking for the window from outside
// it, and goes through the path that handles that — see bringWindowForward().
void TestQmlUi::showFreeTunnelInTheTrayMenuBringsTheWindowForward()
{
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    QObject *show = nullptr;
    const auto candidates = root->findChildren<QObject *>();
    for (QObject *o : candidates) {
        if (o->property("text").toString() == QStringLiteral("Show FreeTunnel")
            && o->metaObject()->indexOfSignal("triggered()") >= 0)
            show = o;
    }
    QVERIFY2(show, "the tray menu has a «Show FreeTunnel» item");
    const int before = m_desktop.bringRequests;
    QVERIFY(QMetaObject::invokeMethod(show, "triggered"));
    QCOMPARE(m_desktop.bringRequests, before + 1);
    delete root;
}

void TestQmlUi::theTrayIconBringsTheWindowForward_data()
{
    QTest::addColumn<int>("reason");
    QTest::addColumn<bool>("brings");
    // Trigger is what every Linux host sends — a left click on KDE, a
    // double-click on GNOME — and a left click on Windows.
    QTest::newRow("click") << int(QPlatformSystemTrayIcon::Trigger) << true;
    QTest::newRow("double-click") << int(QPlatformSystemTrayIcon::DoubleClick) << true;
    QTest::newRow("menu") << int(QPlatformSystemTrayIcon::Context) << false;
    QTest::newRow("middle click") << int(QPlatformSystemTrayIcon::MiddleClick) << false;
}

// The tray icon's own gesture for the same request. Not on macOS, where the icon
// only opens its menu — see the comment on the tray's onActivated. On Linux the
// handler used to wait for a DoubleClick that no StatusNotifierItem host sends.
void TestQmlUi::theTrayIconBringsTheWindowForward()
{
    QFETCH(int, reason);
    QFETCH(bool, brings);
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    QObject *tray = root->findChild<QObject *>(QStringLiteral("systemTray"));
    QVERIFY(tray);
    const int before = m_desktop.bringRequests;
    QVERIFY(QMetaObject::invokeMethod(
            tray, "activated",
            Q_ARG(QPlatformSystemTrayIcon::ActivationReason,
                  static_cast<QPlatformSystemTrayIcon::ActivationReason>(reason))));
#ifdef Q_OS_MACOS
    brings = false;
#endif
    QCOMPARE(m_desktop.bringRequests, before + (brings ? 1 : 0));
    delete root;
}

#ifdef Q_OS_LINUX
namespace {

// What Qt sends over D-Bus for a menu label: the first '&' that is not the last
// character becomes dbusmenu's '_' (QDBusMenuItem::convertMnemonic).
QString dbusLabel(const QString &label)
{
    const qsizetype at = label.indexOf(QLatin1Char('&'));
    if (at < 0 || at == label.size() - 1)
        return label;
    QString wire = label;
    wire[at] = QLatin1Char('_');
    return wire;
}

// What GNOME Shell's AppIndicator extension shows for it (dbusMenu.js):
// label.replace(/_([^_])/, '$1'), the first match only.
QString gnomeShows(const QString &wire)
{
    for (qsizetype i = 0; i + 1 < wire.size(); ++i) {
        if (wire.at(i) == QLatin1Char('_') && wire.at(i + 1) != QLatin1Char('_'))
            return wire.left(i) + wire.mid(i + 1);
    }
    return wire;
}

// What KDE shows for it: dbusmenu-qt's swapMnemonicChar('_' to '&'), and then a
// Qt menu, which hides the mnemonic marker and folds '&&'.
QString kdeShows(const QString &wire)
{
    QString menu;
    bool mnemonic = false;
    for (qsizetype i = 0; i < wire.size(); ++i) {
        const QChar c = wire.at(i);
        if (c == QLatin1Char('_')) {
            if (i + 1 < wire.size() && wire.at(i + 1) == QLatin1Char('_')) {
                menu += c;
                ++i;
            } else if (i + 1 < wire.size() && !mnemonic) {
                mnemonic = true;
                menu += QLatin1Char('&');
            }
        } else if (c == QLatin1Char('&')) {
            menu += QStringLiteral("&&");
        } else {
            menu += c;
        }
    }
    QString shown;
    for (qsizetype i = 0; i < menu.size(); ++i) {
        if (menu.at(i) == QLatin1Char('&') && i + 1 < menu.size())
            ++i;
        shown += menu.at(i);
    }
    return shown;
}

} // namespace
#endif

void TestQmlUi::theTrayMenuShowsConfigNamesAsTyped_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<QString>("linuxShows");
    QTest::newRow("one underscore") << QStringLiteral("my_vpn") << QStringLiteral("my vpn");
    // What 1.2.0 made of "My Home VPN". GNOME dropped the first underscore, and
    // doubling them all showed three where there had been two.
    QTest::newRow("from 1.2.0") << QStringLiteral("My_Home_VPN") << QStringLiteral("My Home VPN");
    QTest::newRow("an ampersand") << QStringLiteral("Tom & Jerry") << QStringLiteral("Tom & Jerry");
    QTest::newRow("two of them") << QStringLiteral("R&D & Ops") << QStringLiteral("R&D & Ops");
    QTest::newRow("punctuation") << QStringLiteral("Germany · Frankfurt") << QStringLiteral("Germany · Frankfurt");
}

// Menus read '&' as the mnemonic marker, and on Linux dbusmenu reads '_' too,
// with the hosts disagreeing on how: GNOME's extension dropped the first
// underscore of a name, and the fix that doubled every underscore showed extra
// ones there. The labels are checked through what each host actually displays.
void TestQmlUi::theTrayMenuShowsConfigNamesAsTyped()
{
    QFETCH(QString, name);
    QFETCH(QString, linuxShows);
    const QStringList saved = m_backend.configs();
    const auto restore = qScopeGuard([this, saved] { m_backend.setConfigs(saved); });
    m_backend.setConfigs({name});
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    QString label;
    const auto all = root->findChildren<QObject *>();
    for (QObject *o : all) {
        if (o->property("checkable").toBool() && o->metaObject()->indexOfSignal("triggered()") >= 0)
            label = o->property("text").toString();
    }
    QVERIFY(!label.isEmpty());
#ifdef Q_OS_LINUX
    const QString wire = dbusLabel(label);
    QCOMPARE(gnomeShows(wire), linuxShows);
    QCOMPARE(kdeShows(wire), linuxShows);
#else
    Q_UNUSED(linuxShows)
    QString expected = name;
    QCOMPARE(label, expected.replace(QLatin1Char('&'), QStringLiteral("&&")));
#endif
    delete root;
}

// People double-click whatever looks like an icon. Each click of the pair was a
// toggle, so a double-click from Off connected and at once cancelled.
void TestQmlUi::doubleClickingTheLogoTogglesOnce()
{
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = qobject_cast<QQuickWindow *>(root);
    QVERIFY(window);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    auto *logo = root->findChild<QQuickItem *>(QStringLiteral("connectionLogo"));
    QVERIFY2(logo && logo->isVisible(), "the logo on the Connection page");
    const QPoint at = logo->mapToScene(QPointF(logo->width() / 2.0, logo->height() / 2.0)).toPoint();

    const int before = m_backend.toggleCount();
    QTest::mouseDClick(window, Qt::LeftButton, {}, at);
    QCOMPARE(m_backend.toggleCount(), before + 1);
    QVERIFY(m_backend.connecting());

    m_backend.setConnecting(false);
    delete root;
}

// Green while connected, as the tray icon is: the same mark, logo-green.svg, over
// the grey one. It was grey in every state, brighter when connected and no more.
void TestQmlUi::theLogoIsGreenWhileConnected()
{
    m_backend.setConnected(false);
    QObject *root = loadPage("pages/HomePage.qml");
    QVERIFY(root);
    auto *green = root->findChild<QQuickItem *>(QStringLiteral("connectedLogo"));
    QVERIFY2(green, "no green mark on Home");
    QCOMPARE(green->property("source").toUrl(), QUrl(QStringLiteral("qrc:/assets/logo-green.svg")));
    QCOMPARE(green->opacity(), 0.0);
    QVERIFY(!green->property("visible").toBool());

    m_backend.setConnected(true);
    QTRY_COMPARE(green->opacity(), 1.0);
    QVERIFY(green->property("visible").toBool());
    // It has loaded: a mark that failed to load would leave the grey one showing.
    QTRY_COMPARE(green->property("status").toInt(), 1); // Image.Ready

    // Disconnect is optimistic: the helper may still report Connected until
    // its first state notification, but Home must already stop showing green.
    m_backend.setDisconnecting(true);
    m_backend.setConnected(true);
    QTRY_COMPARE(green->opacity(), 0.0);
    QVERIFY(!green->property("visible").toBool());
    m_backend.setDisconnecting(false);
    QTRY_COMPARE(green->opacity(), 1.0);

    m_backend.setConnected(false);
    QTRY_COMPARE(green->opacity(), 0.0);
    QVERIFY(!green->property("visible").toBool());
    delete root;
}

// An action started from the tray while the window is hidden or minimised
// reports its failure in a toast nobody can see, and the toast used to be gone
// three seconds later. It now waits for the window to be back.
void TestQmlUi::aToastWaitsForAWindowThatIsAway()
{
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = qobject_cast<QQuickWindow *>(root);
    QVERIFY(window);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    QObject *toast = root->findChild<QObject *>(QStringLiteral("toast"));
    QObject *timer = root->findChild<QObject *>(QStringLiteral("toastTimer"));
    QVERIFY(toast && timer);

    window->hide();
    emit m_backend.errorOccurred(QStringLiteral("The server did not answer"));
    QCOMPARE(toast->property("message").toString(), QStringLiteral("The server did not answer"));
    QVERIFY2(!timer->property("running").toBool(), "nobody can read it yet");

    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    QVERIFY2(timer->property("running").toBool(), "its time starts when the window is back");
    delete root;
}

// ⌘H hides the whole application on macOS. AppKit orders the window out for it
// and Qt is not told, so the window still counted as in view: a toast ran out
// unseen, and a connection started from the menu bar failed without a word. The
// macOS glue reports the hiding as macAppHidden; this is what the window has to
// do with it, which is the same as for a window hidden to the menu bar.
void TestQmlUi::aWindowHiddenWithTheAppIsAway()
{
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = qobject_cast<QQuickWindow *>(root);
    QVERIFY(window);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    QObject *timer = root->findChild<QObject *>(QStringLiteral("toastTimer"));
    QObject *trayToggle = root->findChild<QObject *>(QStringLiteral("trayToggle"));
    QVERIFY(timer && trayToggle);
    const auto restore = qScopeGuard([this] { m_backend.setConnecting(false); });

    root->setProperty("macAppHidden", true);
    QVERIFY(window->isVisible()); // as far as Qt knows, which is the point
    QVERIFY(QMetaObject::invokeMethod(trayToggle, "triggered"));
    QVERIFY2(root->property("errorsGoToTray").toBool(), "a menu-bar action's failure is said");
    emit m_backend.errorOccurred(QStringLiteral("The server did not answer"));
    QVERIFY2(!timer->property("running").toBool(), "nobody can read it yet");

    root->setProperty("macAppHidden", false);
    QVERIFY2(timer->property("running").toBool(), "its time starts when the app is back");
    delete root;
}

// The configs in the tray menu, driven the way the menu drives them: it flips a
// checkable item's tick itself, then reports the click. Choosing the ticked one
// used to clear its tick and do nothing else.
void TestQmlUi::theTickedConfigInTheTrayTurnsTheConnectionOnAndOff()
{
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    const auto item = [root](const QString &text) -> QObject * {
        const auto all = root->findChildren<QObject *>();
        for (QObject *o : all) {
            if (o->property("text").toString() == text && o->property("checkable").toBool())
                return o;
        }
        return nullptr;
    };
    const auto click = [](QObject *menuItem) {
        menuItem->setProperty("checked", !menuItem->property("checked").toBool());
        return QMetaObject::invokeMethod(menuItem, "triggered");
    };
    QObject *active = item(QStringLiteral("Test Config"));
    QObject *other = item(QStringLiteral("Backup"));
    QVERIFY(active && other);
    QCOMPARE(m_backend.property("activeIndex").toInt(), 0);
    QVERIFY(active->property("checked").toBool());

    m_backend.setConnected(true);
    const int toggles = m_backend.toggleCount();
    QVERIFY(click(active));
    QCOMPARE(m_backend.toggleCount(), toggles + 1); // off
    QVERIFY(!m_backend.property("connected").toBool());
    QVERIFY2(active->property("checked").toBool(), "the active config keeps its tick");

    QVERIFY(click(active));
    QCOMPARE(m_backend.toggleCount(), toggles + 2); // and on again

    // Another config is switched to, not toggled, and the tick follows it.
    QVERIFY(click(other));
    QCOMPARE(m_backend.toggleCount(), toggles + 2);
    QCOMPARE(m_backend.property("activeIndex").toInt(), 1);
    QVERIFY(other->property("checked").toBool());
    QVERIFY(!active->property("checked").toBool());

    m_backend.selectConfig(0);
    m_backend.setConnected(false);
    delete root;
}

// Our own close button minimises. Brought back, the window has to be neither
// minimised nor robbed of being maximised, which show() — showNormal() in Qt 6.8 —
// would do. (Whether the window manager then lets it come forward is X11's part,
// and needs a real desktop to see.)
void TestQmlUi::aMinimisedWindowIsBroughtBack()
{
    QWindow window;
    window.resize(200, 200);
    window.show();
    window.setWindowStates(Qt::WindowMinimized);
    QVERIFY(window.windowStates() & Qt::WindowMinimized);
    freetunnel::bringWindowForward(&window);
    QVERIFY(!(window.windowStates() & Qt::WindowMinimized));
    QVERIFY(window.isVisible());

    // And a window minimised from maximised comes back maximised.
    window.setWindowStates(Qt::WindowMaximized | Qt::WindowMinimized);
    freetunnel::bringWindowForward(&window);
    QCOMPARE(window.windowStates(), Qt::WindowStates(Qt::WindowMaximized));
}

namespace {

// Starts recording the way a click on the field does.
void startCapture(QObject *field)
{
    field->setProperty("capturing", true);
    QMetaObject::invokeMethod(field, "forceActiveFocus");
}

} // namespace

// A global hotkey takes its combo from every other application. The field used
// to take any key: Enter pressed to confirm, Tab to move on or a plain letter
// was saved as a system-wide grab, and there was no way to unbind one.
void TestQmlUi::aHotkeyNeedsAModifierAndBackspaceUnbinds()
{
    QObject *root = loadPage("components/HotkeyField.qml");
    QVERIFY(root);
    auto *field = qobject_cast<QQuickItem *>(root);
    QVERIFY(field);
    QQuickWindow window;
    field->setParentItem(window.contentItem());
    field->setWidth(400);
    field->setHeight(42);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QSignalSpy captured(root, SIGNAL(captured(QString)));
    QVERIFY(captured.isValid());

    startCapture(field);
    QCOMPARE(m_backend.hotkeySuspensions, 1); // its own combos cannot fire meanwhile
    QTest::keyClick(&window, Qt::Key_Return);
    QTest::keyClick(&window, Qt::Key_Tab);
    QTest::keyClick(&window, Qt::Key_A);
    QTest::keyClick(&window, Qt::Key_A, Qt::ShiftModifier);
    QCOMPARE(captured.count(), 0);
    QVERIFY2(root->property("capturing").toBool(), "a refused key keeps the field recording");
    QVERIFY2(root->property("needsModifier").toBool(), "and says what it is waiting for");

    QTest::keyClick(&window, Qt::Key_F5);
    QCOMPARE(captured.count(), 1);
    QCOMPARE(captured.constLast().at(0).toString(), QStringLiteral("F5"));
    QVERIFY(!root->property("capturing").toBool());
    QCOMPARE(m_backend.hotkeySuspensions, 0);

    startCapture(field);
    QTest::keyClick(&window, Qt::Key_T, Qt::ControlModifier | Qt::AltModifier);
    QCOMPARE(captured.constLast().at(0).toString(), QStringLiteral("Ctrl+Alt+T"));

    startCapture(field);
    QTest::keyClick(&window, Qt::Key_Backspace);
    QCOMPARE(captured.count(), 3);
    QVERIFY2(captured.constLast().at(0).toString().isEmpty(), "Backspace unbinds");
    QCOMPARE(m_backend.hotkeySuspensions, 0);
    delete root;
}

// A dialog opened over a field still recording a combo, by a click elsewhere or
// a link arriving, left the keyboard with the field: Return meant for the dialog
// was recorded as the hotkey, and the dialog stayed open.
void TestQmlUi::aConfirmDialogTakesTheKeyboardFromAHotkeyField()
{
    QObject *fieldRoot = loadPage("components/HotkeyField.qml");
    QObject *dialogRoot = loadPage("components/ConfirmDialog.qml");
    QVERIFY(fieldRoot && dialogRoot);
    auto *field = qobject_cast<QQuickItem *>(fieldRoot);
    auto *dialog = qobject_cast<QQuickItem *>(dialogRoot);
    QQuickWindow window;
    window.resize(400, 400);
    field->setParentItem(window.contentItem());
    field->setWidth(400);
    field->setHeight(42);
    dialog->setParentItem(window.contentItem());
    dialog->setWidth(400);
    dialog->setHeight(400);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QSignalSpy captured(fieldRoot, SIGNAL(captured(QString)));
    QSignalSpy confirmed(dialogRoot, SIGNAL(confirmed()));

    startCapture(field);
    QVERIFY(field->hasActiveFocus());
    QMetaObject::invokeMethod(dialogRoot, "open");
    QVERIFY2(!fieldRoot->property("capturing").toBool(), "the dialog took the keyboard");
    QCOMPARE(m_backend.hotkeySuspensions, 0);

    QTRY_VERIFY(dialogRoot->property("armed").toBool());
    QTest::keyClick(&window, Qt::Key_Return);
    QCOMPARE(confirmed.count(), 1);
    QCOMPARE(captured.count(), 0);
    QVERIFY2(field->hasActiveFocus(), "and gave it back when it closed");
    delete dialogRoot;
    delete fieldRoot;
}

// QWindow::showMinimized() replaces every state with Minimized, and on X11 Qt then
// has the window manager take maximised off first: the window shrank to normal
// size on its way down, and came back at it.
void TestQmlUi::minimisingKeepsAWindowMaximised()
{
    QWindow window;
    window.resize(200, 200);
    window.show();
    window.setWindowStates(Qt::WindowMaximized);
    freetunnel::minimizeWindow(&window);
    QCOMPARE(window.windowStates(), Qt::WindowMaximized | Qt::WindowMinimized);
    freetunnel::bringWindowForward(&window);
    QCOMPARE(window.windowStates(), Qt::WindowStates(Qt::WindowMaximized));
}

// Hiding to the tray hides, full screen or not. Waiting for macOS to finish
// leaving full screen first, the reason this is not a plain hide(), is AppKit's
// part and can only be seen on a Mac; under offscreen this takes the plain path.
void TestQmlUi::hidingAFullScreenWindowLeavesFullScreenFirst()
{
    QWindow window;
    window.resize(200, 200);
    window.setVisible(true); // not show(), which is showNormal() and would undo the next line
    window.setWindowStates(Qt::WindowFullScreen);
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    freetunnel::hideWindowToTray(&window);
    QTRY_VERIFY(!window.isVisible());

    window.setWindowStates(Qt::WindowNoState);
    window.setVisible(true);
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    freetunnel::hideWindowToTray(&window);
    QVERIFY(!window.isVisible());
}

// Every minimise the window starts itself goes through the desktop, which keeps
// the window maximised: its own button, and a title band whose click the
// desktop has set to minimise.
void TestQmlUi::theWindowsOwnButtonsMinimiseThroughTheDesktop()
{
#ifdef Q_OS_MACOS
    QSKIP("macOS draws its own traffic lights");
#else
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = qobject_cast<QQuickWindow *>(root);
    QVERIFY(window);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    auto *minimise = root->findChild<QQuickItem *>(QStringLiteral("windowMinButton"));
    QVERIFY2(minimise && minimise->isVisible(), "the window's own minimise button");
    const int before = m_desktop.minimizeRequests;
    const QPoint at =
            minimise->mapToScene(QPointF(minimise->width() / 2.0, minimise->height() / 2.0)).toPoint();
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, at);
    QCOMPARE(m_desktop.minimizeRequests, before + 1);
    QMetaObject::invokeMethod(root, "titlebarAction", Q_ARG(QVariant, QStringLiteral("minimize")));
    QCOMPARE(m_desktop.minimizeRequests, before + 2);
    delete root;
#endif
}

// ⌘W and ⌘M reached nothing on macOS: a QGuiApplication has no Window menu to
// carry them. Elsewhere Ctrl+W and Ctrl+M are not the window's.
void TestQmlUi::theMacKeysForCloseAndMinimise()
{
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = qobject_cast<QQuickWindow *>(root);
    QVERIFY(window);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    const int hides = m_desktop.hideRequests;
    const int minimises = m_desktop.minimizeRequests;
    QTest::keyClick(window, Qt::Key_W, Qt::ControlModifier); // ⌘W on macOS
    QTest::keyClick(window, Qt::Key_M, Qt::ControlModifier); // ⌘M on macOS
#ifdef Q_OS_MACOS
    QCOMPARE(m_desktop.hideRequests, hides + 1);
    QCOMPARE(m_desktop.minimizeRequests, minimises + 1);
#else
    QCOMPARE(m_desktop.hideRequests, hides);
    QCOMPARE(m_desktop.minimizeRequests, minimises);
#endif
    delete root;
}

// A connection retrying in the background reports every failed try. Sent as
// notifications, that was one about every half minute through an outage; only
// the failure of something started from the tray, with the window away, is.
void TestQmlUi::onlyATrayActionsFailureIsNotified()
{
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = qobject_cast<QQuickWindow *>(root);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    window->hide();
    const auto restore = qScopeGuard([this] { m_backend.setConnecting(false); });

    QVERIFY(!root->property("errorsGoToTray").toBool());
    emit m_backend.errorOccurred(QStringLiteral("a background retry failed"));
    QVERIFY(!root->property("errorsGoToTray").toBool());

    QObject *connect = nullptr;
    for (QObject *o : root->findChildren<QObject *>()) {
        if (o->property("text").toString() == QStringLiteral("Connect")
            && o->metaObject()->indexOfSignal("triggered()") >= 0)
            connect = o;
    }
    QVERIFY2(connect, "the tray's «Connect»");
    QVERIFY(QMetaObject::invokeMethod(connect, "triggered"));
    QVERIFY2(root->property("errorsGoToTray").toBool(), "its failure is worth saying while away");
    emit m_backend.errorOccurred(QStringLiteral("the server did not answer"));
    QVERIFY2(!root->property("errorsGoToTray").toBool(), "and said once");
    delete root;
}

// Qt makes the tray icon's platform half once, and only if a tray host is on the
// bus right then. When one turns up later, an icon without a tray is made again.
void TestQmlUi::aTrayHostThatAppearsLateGetsAnIcon()
{
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    QPointer<QObject> first = root->findChild<QObject *>(QStringLiteral("systemTray"));
    QVERIFY(first);
    QVERIFY2(!first->property("available").toBool(), "offscreen has no tray, which is the case here");
    emit m_desktop.trayHostAppeared();
    QTRY_VERIFY2(first.isNull(), "the icon made without a tray was not replaced");
    QObject *second = root->findChild<QObject *>(QStringLiteral("systemTray"));
    QVERIFY(second);
    QCOMPARE(root->property("tray").value<QObject *>(), second);
    delete root;
}

namespace {

// A component on its own, sized and on screen, for a test that clicks it.
QQuickItem *showInWindow(QObject *root, QQuickWindow &window, int width, int height)
{
    auto *item = qobject_cast<QQuickItem *>(root);
    if (!item)
        return nullptr;
    window.resize(width, height);
    item->setParentItem(window.contentItem());
    item->setWidth(width);
    item->setHeight(height);
    window.show();
    return QTest::qWaitForWindowExposed(&window) ? item : nullptr;
}

QPoint centreOf(QQuickItem *item)
{
    return item->mapToScene(QPointF(item->width() / 2.0, item->height() / 2.0)).toPoint();
}

// Points at `item` until `done` holds. An item that has just appeared may not be
// laid out where it will be yet, and one move to its centre then points at where
// it is not: re-aimed on each try, the pointer ends up over it.
bool pointAtUntil(QQuickWindow &window, QQuickItem *item, const std::function<bool()> &done)
{
    return QTest::qWaitFor([&] {
        QTest::mouseMove(&window, centreOf(item));
        return done();
    }, 5000);
}

} // namespace

void TestQmlUi::networkSettingsKeepSeparateDrafts()
{
    const auto previous = m_backend.networkRules();
    QTranslator russian;
    QVERIFY(russian.load(QStringLiteral(":/i18n/freetunnel_ru.qm")));
    QCoreApplication::installTranslator(&russian);
    const auto reset = qScopeGuard([&] {
        QCoreApplication::removeTranslator(&russian);
        m_backend.networkNotice.clear();
        m_backend.saveNetworks(previous);
        m_engine.retranslate();
    });
    QQmlComponent component(&m_engine, QUrl(QStringLiteral("qrc:/Main.qml")));
    std::unique_ptr<QObject> root(component.create());
    QVERIFY2(root, qPrintable(component.errorString()));
    auto *window = qobject_cast<QQuickWindow *>(root.get());
    QVERIFY(window);
    window->resize(430, 708);
    QVERIFY(root->setProperty("currentPage", 3));
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    const auto item = [&](const char *name) { return root->findChild<QQuickItem *>(QString::fromLatin1(name)); };
    const auto click = [&](const char *name) {
        auto *target = item(name);
        if (!target || !target->isVisible()) return false;
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, centreOf(target));
        return true;
    };
    const auto capture = [&](const QString &file) {
        const auto dir = qEnvironmentVariable("FT_NETWORK_PREVIEW_DIR");
        if (dir.isEmpty()) return true;
        QTest::qWait(250);
        return QDir().mkpath(dir) && window->grabWindow().save(QDir(dir).filePath(file));
    };
    QVERIFY(click("networkSettings"));
    QTRY_VERIFY(item("network-active"));
    QVERIFY(capture(QStringLiteral("desktop-disabled.png")));
    QVERIFY(click("network-active"));
    QTRY_VERIFY(item("networkCurrent") && item("networkCurrent")->isVisible());
    QTRY_VERIFY(item("networkCard")->height() > 340);
    QTRY_VERIFY(centreOf(item("network-mobile")).y() < centreOf(item("networkCurrent")).y());
    QVERIFY(click("network-mobile"));
    QVERIFY(click("networkCurrent"));
    auto *name = item("networkName");
    auto *mode = item("networkMode");
    QVERIFY(name && mode);
    QVERIFY(click("networkName"));
    name->setProperty("text", QStringLiteral("Home"));
    QTest::keyClick(window, Qt::Key_Return);
    QTRY_VERIFY(name->property("text").toString().isEmpty());
    auto *delay = item("networkDelay");
    QVERIFY(delay);
    const auto bypassLabel = delay->property("label").toString();
    QCOMPARE(delay->property("value").toString(), QStringLiteral("10"));
    if (!qEnvironmentVariableIsEmpty("FT_NETWORK_PREVIEW_DIR")) {
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, centreOf(delay) + QPoint(125, 0));
        QVERIFY(capture(QStringLiteral("desktop-delay.png")));
        QTest::keyClick(window, Qt::Key_Escape);
        QTest::qWait(250);
    }
    QVERIFY(QMetaObject::invokeMethod(delay, "picked", Q_ARG(QString, QStringLiteral("30"))));
    name->setProperty("text", QStringLiteral("Name-*"));
    QVERIFY(QMetaObject::invokeMethod(item("networkDialog"), "submitName"));
    QVERIFY(capture(QStringLiteral("desktop-bypass.png")));
    QVERIFY(QMetaObject::invokeMethod(mode, "picked", Q_ARG(QString, QStringLiteral("through"))));
    QVERIFY(delay->property("label").toString() != bypassLabel);
    QCOMPARE(delay->property("value").toString(), QStringLiteral("0"));
    QVERIFY(QMetaObject::invokeMethod(delay, "picked", Q_ARG(QString, QStringLiteral("5"))));
    QVERIFY(QMetaObject::invokeMethod(mode, "picked", Q_ARG(QString, QStringLiteral("bypass"))));
    QCOMPARE(delay->property("value").toString(), QStringLiteral("30"));
    QVERIFY(QMetaObject::invokeMethod(mode, "picked", Q_ARG(QString, QStringLiteral("through"))));
    QCOMPARE(delay->property("value").toString(), QStringLiteral("5"));
    name->setProperty("text", QStringLiteral("Cafe-?"));
    QVERIFY(QMetaObject::invokeMethod(item("networkDialog"), "submitName"));
    QTRY_VERIFY(centreOf(item("networkCurrent")).y() == centreOf(item("networkSave")).y());
    auto *saveButton = item("networkSave");
    const auto initialColor = saveButton->property("color");
    QVERIFY(pointAtUntil(*window, saveButton, [&] { return saveButton->property("color") != initialColor; }));
    QVERIFY(capture(QStringLiteral("desktop-through.png")));
    if (!qEnvironmentVariableIsEmpty("FT_NETWORK_PREVIEW_DIR")) {
        QCoreApplication::removeTranslator(&russian);
        m_engine.retranslate();
        QCOMPARE(delay->property("label").toString(), QStringLiteral("VPN connection delay on Wi-Fi"));
        QVERIFY(capture(QStringLiteral("desktop-en-through.png")));
        QVERIFY(QMetaObject::invokeMethod(mode, "picked", Q_ARG(QString, QStringLiteral("bypass"))));
        QCOMPARE(delay->property("label").toString(), QStringLiteral("VPN disconnection delay on Wi-Fi"));
        QVERIFY(capture(QStringLiteral("desktop-en-bypass.png")));
        QVERIFY(QMetaObject::invokeMethod(mode, "picked", Q_ARG(QString, QStringLiteral("through"))));
        QCoreApplication::installTranslator(&russian);
        m_engine.retranslate();
    }
    QVERIFY(click("networkSave"));
    QTRY_COMPARE(root->property("overlay").toString(), QString{});
    const auto saved = m_backend.networkRules();
    QVERIFY(saved.value("through").toBool());
    const auto excluded = saved.value("excluded").toMap();
    QCOMPARE(excluded.value("names").toStringList(), QStringList({"Studio", "Home"}));
    QCOMPARE(saved.value("delaySeconds").toInt(), 30);
    QCOMPARE(saved.value("connectDelaySeconds").toInt(), 5);
    QCOMPARE(excluded.value("patterns").toStringList(), QStringList({"Name-*"}));
    QVERIFY(excluded.value("mobile").toBool());
    const auto included = saved.value("included").toMap();
    QVERIFY(included.value("names").toStringList().isEmpty());
    QCOMPARE(included.value("patterns").toStringList(), QStringList({"Cafe-?"}));
    QVERIFY(!included.value("mobile").toBool());
    window->resize(400, 460);
    root->setProperty("overlay", QStringLiteral("networks"));
    QTRY_VERIFY(item("networkBack"));
    QTRY_VERIFY(centreOf(item("networkSave")).y() < window->height());
    QCOMPARE(item("networkDelay")->property("value").toString(), QStringLiteral("5"));
    QVERIFY(capture(QStringLiteral("desktop-small.png")));
    QVERIFY(click("network-active"));
    QTest::keyClick(window, Qt::Key_Escape);
    QTRY_COMPARE(root->property("overlay").toString(), QString{});
    QCOMPARE(m_backend.networkRules(), saved);
    window->resize(430, 708);
    const auto down = m_backend.downSpeed();
    const auto up = m_backend.upSpeed();
    const auto restoreSpeeds = qScopeGuard([&] { m_backend.setSpeeds(down, up); });
    m_backend.setSpeeds(QStringLiteral("0.0"), QStringLiteral("0.0"));
    m_backend.networkNotice = QStringLiteral("unselected");
    emit m_backend.networkStatusChanged();
    QVERIFY(root->setProperty("currentPage", 0));
    QVERIFY(capture(QStringLiteral("desktop-home.png")));
    m_backend.networkNotice = QStringLiteral("delay");
    emit m_backend.networkStatusChanged();
    QVERIFY(capture(QStringLiteral("desktop-countdown.png")));
    const bool connected = m_backend.connected();
    m_backend.setConnected(true);
    m_backend.networkNotice = QStringLiteral("stopDelay");
    emit m_backend.networkStatusChanged();
    QVERIFY(capture(QStringLiteral("desktop-disconnect.png")));
    m_backend.setConnected(connected);
    m_backend.networkNotice = QStringLiteral("manual");
    emit m_backend.networkStatusChanged();
    // Without screenshots the Column may still be laying out the new link.
    // Wait until its animated container actually includes the click target.
    auto *resume = item("networkResume");
    QVERIFY(resume && resume->isVisible());
    auto *column = resume->parentItem();
    QTRY_VERIFY(resume->y() > 0 && column->parentItem()->height() + 1 >= resume->y() + resume->height());
    QVERIFY(capture(QStringLiteral("desktop-manual.png")));
    QVERIFY(click("networkResume"));
    QVERIFY(!m_backend.networkManual());
    QVERIFY(root->setProperty("currentPage", 3));
    const auto language = m_backend.language();
    m_backend.setLanguage(QStringLiteral("ru"));
    QVERIFY(capture(QStringLiteral("desktop-settings.png")));
    m_backend.setLanguage(language);
    const auto oldEnabled = m_backend.splitEnabled();
    const auto oldDomains = m_backend.domains();
    const auto resetSplit = qScopeGuard([&] {
        m_backend.setSplitEnabled(oldEnabled);
        m_backend.setDomains(oldDomains);
    });
    m_backend.setSplitEnabled(true);
    m_backend.setDomains({QStringLiteral("example.org"), QStringLiteral("192.0.2.1")});
    QVERIFY(root->setProperty("currentPage", 2));
    QTRY_VERIFY(item("routeCheck") && item("routeCheck")->x() > 0);
    QVERIFY(capture(QStringLiteral("desktop-split.png")));
    QVERIFY(click("routeCheck"));
    QTRY_VERIFY(item("routeDomain"));
    QVERIFY(item("routeDomain")->setProperty("text", QStringLiteral("example.org")));
    QTRY_VERIFY(item("routeSubmit") && item("routeSubmit")->x() > 0);
    QVERIFY(click("routeSubmit"));
    QTRY_VERIFY(item("routeDecision")->isVisible());
    QVERIFY(capture(QStringLiteral("desktop-route.png")));
    QVERIFY(item("routeDomain")->setProperty("text", QStringLiteral("192.0.2.1")));
    QVERIFY(!item("routeDecision")->isVisible());
    QVERIFY(click("routeSubmit"));
    QTRY_VERIFY(item("routeDecision")->isVisible());
    QVERIFY(capture(QStringLiteral("desktop-ip.png")));
    QVERIFY(click("routeBack"));
    QTRY_COMPARE(root->property("overlay").toString(), QString{});
    window->resize(430, 890);
    QVERIFY(root->setProperty("currentPage", 1));
    QVERIFY(root->setProperty("editIndex", 0));
    QVERIFY(root->setProperty("overlay", QStringLiteral("create")));
    QTRY_VERIFY(item("tlsProfileBox"));
    QVERIFY(capture(QStringLiteral("desktop-editor.png")));
}

void TestQmlUi::customGeoListUsesAModalDialog()
{
    const auto oldLists = m_backend.geoLists;
    const auto oldDomains = m_backend.domains();
    const auto oldApps = m_backend.appRules();
    const auto oldLabels = m_backend.appRuleLabels();
    const bool oldSplit = m_backend.splitEnabled();
    const auto reset = qScopeGuard([&] {
        m_backend.geoLists = oldLists;
        m_backend.setDomains(oldDomains);
        m_backend.setAppRules(oldApps, oldLabels);
        m_backend.setSplitEnabled(oldSplit);
        m_backend.acceptGeoAddition = true;
        m_backend.lastGeoAddition.clear();
    });
    m_backend.setDomains({});
    m_backend.setAppRules({}, {});
    m_backend.setSplitEnabled(true);
    m_backend.geoLists.clear();
    for (const auto &pair : {qMakePair(QStringLiteral("ru-sites"), QStringLiteral("Russian sites")),
                             qMakePair(QStringLiteral("ru-ips"), QStringLiteral("Russian IP addresses"))}) {
        m_backend.geoLists.append(QVariantMap{{"id", pair.first}, {"name", pair.second},
            {"enabled", true}, {"bypass", true}, {"busy", false}, {"entries", 0},
            {"skipped", 0}, {"updated", QString{}}, {"error", QString{}}});
    }
    QQmlComponent component(&m_engine, QUrl(QStringLiteral("qrc:/Main.qml")));
    std::unique_ptr<QObject> root(component.create());
    QVERIFY2(root, qPrintable(component.errorString()));
    auto *window = qobject_cast<QQuickWindow *>(root.get());
    QVERIFY(window);
    window->resize(480, 900);
    QVERIFY(root->setProperty("currentPage", 2));
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    auto *addList = root->findChild<QQuickItem *>(QStringLiteral("geoAddList"));
    QVERIFY(addList);
    QVERIFY(!everyText(root.get()).contains(QStringLiteral("Recommended for Russia")));
    QVERIFY(!root->findChild<QQuickItem *>(QStringLiteral("geoListDialog")));
    const QString preview = qEnvironmentVariable("FT_GEO_PREVIEW_DIR");
    auto capture = [&](const QString &name) {
        if (preview.isEmpty()) return true;
        QDir().mkpath(preview);
        QTest::qWait(150);
        return window->grabWindow().save(QDir(preview).filePath(name));
    };
    QVERIFY(capture(QStringLiteral("geo-defaults.png")));
    QVERIFY(QMetaObject::invokeMethod(addList, "picked", Q_ARG(QString, QStringLiteral("__custom__"))));
    QTRY_COMPARE(root->property("overlay").toString(), QStringLiteral("geo"));
    auto *dialog = root->findChild<QQuickItem *>(QStringLiteral("geoListDialog"));
    QVERIFY(dialog);
    auto *name = dialog->findChild<QQuickItem *>(QStringLiteral("geoNameField"));
    auto *source = dialog->findChild<QQuickItem *>(QStringLiteral("geoSourceField"));
    auto *add = dialog->findChild<QQuickItem *>(QStringLiteral("geoAddButton"));
    QVERIFY(name && source && add);
    QVERIFY(!add->isEnabled());
    name->setProperty("text", QStringLiteral("  My sites  "));
    source->setProperty("text", QStringLiteral("  https://example.org/geosite.dat#custom  "));
    dialog->setProperty("direction", QStringLiteral("bypass"));
    QVERIFY(add->isEnabled());
    QVERIFY(capture(QStringLiteral("geo-add-dialog.png")));
    // A rejected source stays editable; success sends trimmed values and closes the modal.
    m_backend.acceptGeoAddition = false;
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, centreOf(add));
    QCOMPARE(root->property("overlay").toString(), QStringLiteral("geo"));
    QCOMPARE(m_backend.lastGeoAddition, QVariantList({QStringLiteral("My sites"),
        QStringLiteral("https://example.org/geosite.dat#custom"), false, true}));
    m_backend.acceptGeoAddition = true;
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, centreOf(add));
    QTRY_COMPARE(root->property("overlay").toString(), QString{});
    root->setProperty("overlay", QStringLiteral("geo"));
    QTest::keyClick(window, Qt::Key_Escape);
    QTRY_COMPARE(root->property("overlay").toString(), QString{});
    // The form also fits the minimum window; the fields scroll, the buttons stay available.
    window->resize(400, 460);
    root->setProperty("overlay", QStringLiteral("geo"));
    dialog = root->findChild<QQuickItem *>(QStringLiteral("geoListDialog"));
    QVERIFY(dialog);
    auto *cancel = dialog->findChild<QQuickItem *>(QStringLiteral("geoCancelButton"));
    QVERIFY(cancel);
    QTRY_VERIFY(centreOf(cancel).y() < window->height());
    QVERIFY(capture(QStringLiteral("geo-add-dialog-small.png")));
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, centreOf(cancel));
    QTRY_COMPARE(root->property("overlay").toString(), QString{});
}

// The empty list filled the same area as the "Add a config" hint and, being a
// Flickable, took its click; only the small + in the header worked.
void TestQmlUi::theEmptyConfigsPageOffersToAdd()
{
    const QStringList saved = m_backend.configs();
    const auto restore = qScopeGuard([this, saved] { m_backend.setConfigs(saved); });
    m_backend.setConfigs({});
    QObject *root = loadPage("pages/ConfigsPage.qml");
    QVERIFY(root);
    QQuickWindow window;
    QVERIFY(showInWindow(root, window, 400, 400));
    auto *hint = root->findChild<QQuickItem *>(QStringLiteral("addConfigHint"));
    QObject *menu = root->findChild<QObject *>(QStringLiteral("importMenu"));
    QVERIFY(hint && hint->isVisible() && menu);
    // A link, as the same words on Home are, not placeholder grey that ignores the
    // pointer.
    QTest::mouseMove(&window, centreOf(hint));
    QTRY_VERIFY(hint->property("font").value<QFont>().underline());
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, centreOf(hint));
    QVERIFY2(menu->property("open").toBool(), "clicking «Add a config» opens the add menu");
    // And out of the way of its menu, which at the default height cut it in half.
    QVERIFY(!hint->isVisible());
    delete root;
}

// The export menu and the delete confirmation outlive the row they came from,
// and an import prepends to the list. A remembered row number then exported the
// neighbouring config, password included, or deleted it.
void TestQmlUi::configActionsFollowTheConfigNotTheRow()
{
    const QStringList saved = m_backend.configs();
    const auto restore = qScopeGuard([this, saved] { m_backend.setConfigs(saved); });
    m_backend.setConfigs({QStringLiteral("Alpha"), QStringLiteral("Beta")});
    QObject *root = loadPage("pages/ConfigsPage.qml");
    QVERIFY(root);

    root->setProperty("exportPath", m_backend.configPath(1)); // Beta's menu opened
    root->setProperty("deletePath", m_backend.configPath(1)); // and Beta's delete asked
    m_backend.setConfigs({QStringLiteral("Imported"), QStringLiteral("Alpha"), QStringLiteral("Beta")});

    QMetaObject::invokeMethod(root, "exportPicked", Q_ARG(QVariant, QStringLiteral("link")));
    QCOMPARE(m_backend.lastDeepLinkRow, 2);
    QMetaObject::invokeMethod(root, "exportToml", Q_ARG(QVariant, QStringLiteral("file:///tmp/x.toml")));
    QCOMPARE(m_backend.lastExportRow, 2);
    QMetaObject::invokeMethod(root, "deleteConfirmed");
    QCOMPARE(m_backend.configs(),
             (QStringList{QStringLiteral("Imported"), QStringLiteral("Alpha")}));

    // Gone by the time the action runs: nothing happens to anything else.
    m_backend.lastDeepLinkRow = -1;
    QMetaObject::invokeMethod(root, "exportPicked", Q_ARG(QVariant, QStringLiteral("link")));
    QCOMPARE(m_backend.lastDeepLinkRow, -1);
    QCOMPARE(m_shell.lastToast(), QStringLiteral("That configuration is no longer there."));
    delete root;
}

// A link or an export that fails says why through the backend, once: a toast of the
// page's own on top of it replaced the reason (a secret the credential store could
// not be asked for) with a generic line. The page speaks for success alone.
void TestQmlUi::aLinkOrExportThatFailsAddsNoToastOfItsOwn()
{
    const QStringList saved = m_backend.configs();
    const auto restore = qScopeGuard([this, saved] {
        m_backend.setConfigs(saved);
        m_backend.linkFails = false;
        m_backend.exportFails = false;
    });
    m_backend.setConfigs({QStringLiteral("Alpha")});
    QObject *root = loadPage("pages/ConfigsPage.qml");
    QVERIFY(root);
    root->setProperty("exportPath", m_backend.configPath(0));

    m_shell.toasts.clear();
    m_backend.linkFails = true;
    m_backend.exportFails = true;
    QMetaObject::invokeMethod(root, "exportPicked", Q_ARG(QVariant, QStringLiteral("link")));
    QMetaObject::invokeMethod(root, "exportToml", Q_ARG(QVariant, QStringLiteral("file:///tmp/x.toml")));
    QVERIFY2(m_shell.toasts.isEmpty(), qPrintable(m_shell.toasts.join(QLatin1Char('|'))));

    m_backend.linkFails = false;
    m_backend.exportFails = false;
    QMetaObject::invokeMethod(root, "exportPicked", Q_ARG(QVariant, QStringLiteral("link")));
    QCOMPARE(m_shell.toasts.size(), 1);
    QVERIFY(m_shell.toasts.at(0).startsWith(QLatin1String("Deep-link copied")));
    QMetaObject::invokeMethod(root, "exportToml", Q_ARG(QVariant, QStringLiteral("file:///tmp/x.toml")));
    QCOMPARE(m_shell.toasts.size(), 2);
    QVERIFY(m_shell.toasts.at(1).startsWith(QLatin1String("Config exported")));
    delete root;
}

// A name may hold '#' and '%' now. Glued into a URL, '#' began the fragment and
// '%' an escape, so "Work #2" was offered as "Work .toml".
void TestQmlUi::theExportDialogOffersTheWholeName()
{
    QObject *root = loadPage("pages/ConfigsPage.qml");
    QVERIFY(root);
    QObject *dialog = root->findChild<QObject *>(QStringLiteral("configExportDialog"));
    QVERIFY(dialog);
    root->setProperty("exportName", QStringLiteral("Work #2 at 100%fast"));
    QCOMPARE(dialog->property("selectedFile").toUrl().fileName(), QStringLiteral("Work #2 at 100%fast.toml"));
    delete root;
}

// The import prompt names the server, the one line the user can trust, and a
// hostname has no space to break at: WordWrap let it run past both edges.
void TestQmlUi::aLongHostnameWrapsInsideTheConfirm()
{
    QObject *root = loadPage("components/ConfirmDialog.qml");
    QVERIFY(root);
    QQuickWindow window;
    QVERIFY(showInWindow(root, window, 400, 460));
    root->setProperty("text", QStringLiteral("Import this config?\nServer: "
                                             "fra1.de.nodes.premiumvpnprovider.example.net"));
    QMetaObject::invokeMethod(root, "open");
    auto *text = root->findChild<QQuickItem *>(QStringLiteral("confirmText"));
    QVERIFY(text);
    QTRY_VERIFY(text->property("contentWidth").toReal() <= text->width() + 0.5);
    delete root;
}

// Only the backdrop and Cancel dismiss. A click on the message, the card's
// padding or the gap between two buttons fell through to the backdrop.
void TestQmlUi::aClickInsideTheConfirmCardDoesNotCancelIt()
{
    QObject *root = loadPage("components/ConfirmDialog.qml");
    QVERIFY(root);
    QQuickWindow window;
    QVERIFY(showInWindow(root, window, 400, 400));
    root->setProperty("text", QStringLiteral("Delete config “Work”?"));
    QMetaObject::invokeMethod(root, "open");
    auto *card = root->findChild<QQuickItem *>(QStringLiteral("confirmCard"));
    QVERIFY(card);
    const QPoint onTheCard = card->mapToScene(QPointF(card->width() / 2.0, 8)).toPoint();
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, onTheCard);
    QVERIFY2(root->property("visible").toBool(), "a click on the card cancelled the dialog");
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, QPoint(4, 4)); // the backdrop
    QVERIFY(!root->property("visible").toBool());
    delete root;
}

// Buttons cannot wrap the way text does, and three of them ran into the card's
// edges, or past them, when the window was narrow for the language and font:
// Russian at the default width on Linux, and wider fonts elsewhere. Checked at
// the widths where each way of fitting them has to work.
void TestQmlUi::threeButtonsStayInsideTheConfirmCard()
{
    QObject *root = loadPage("components/ConfirmDialog.qml");
    QVERIFY(root);
    QQuickWindow window;
    QVERIFY(showInWindow(root, window, 600, 400));
    root->setProperty("text", QStringLiteral("«Работа» уже есть."));
    root->setProperty("confirmText", QStringLiteral("Заменить"));
    root->setProperty("altText", QStringLiteral("Добавить копию"));
    QMetaObject::invokeMethod(root, "open");
    const QStringList names{QStringLiteral("cancelButton"), QStringLiteral("alternateButton"),
                            QStringLiteral("confirmButton")};
    QList<QQuickItem *> buttons;
    qreal row = 16; // the two gaps between three buttons
    for (const QString &name : names) {
        auto *b = root->findChild<QQuickItem *>(name);
        QVERIFY(b);
        buttons << b;
        row += b->width();
    }
    auto *card = root->findChild<QQuickItem *>(QStringLiteral("confirmCard"));
    QVERIFY(card);
    const auto inside = [&]() {
        for (QQuickItem *b : std::as_const(buttons)) {
            const QPointF at = b->mapToItem(card, QPointF(0, 0));
            if (at.x() < 13 || at.x() + b->width() > card->width() - 13)
                return false;
        }
        return true;
    };
    // The dialog fills its window, so the window is what is narrowed.
    window.resize(int(row + 28 + 40), 400); // room for the row, not for the usual margin
    QTRY_VERIFY2(inside(), "full-size buttons run into the card's edges");
    window.resize(int(row * 0.8), 400); // not enough for them at all
    QTRY_VERIFY2(inside(), "compact buttons run into the card's edges");
    delete root;
}

namespace {

// The widest line of a message, as a QML Text of that pixel size lays it out.
qreal widestLine(const QString &text, int pixelSize, QFont::Weight weight = QFont::Normal)
{
    QFont font = QGuiApplication::font();
    font.setPixelSize(pixelSize);
    font.setWeight(weight);
    const QFontMetricsF metrics(font);
    qreal widest = 0;
    for (const QString &line : text.split(QLatin1Char('\n')))
        widest = std::max(widest, metrics.horizontalAdvance(line));
    return widest;
}

// Text that grows a letter at a time from `start` until it is at least `width`
// wide in that font, whatever the font: the tests that use it need a name of a
// given width more than a given name.
QString textOfWidth(QString start, qreal width, int pixelSize, QFont::Weight weight = QFont::Normal)
{
    static const QString letters = QStringLiteral("abcdefghijklmnopqrstuvwxyz");
    for (int i = 0; widestLine(start, pixelSize, weight) < width; ++i)
        start += letters.at(i % letters.size());
    return start;
}

// Every item under `item`, drawn ones included: a ListView's rows and a
// Repeater's chips are children of their view as items, and findChildren(),
// which follows QObject parents, does not reach them.
QList<QQuickItem *> itemsIn(QQuickItem *item)
{
    QList<QQuickItem *> out;
    const QList<QQuickItem *> children = item->childItems();
    for (QQuickItem *child : children)
        out << child << itemsIn(child);
    return out;
}

// The visible Text under `item` that says `text`, or null.
QQuickItem *textIn(QQuickItem *item, const QString &text)
{
    const QList<QQuickItem *> all = itemsIn(item);
    for (QQuickItem *candidate : all) {
        if (candidate->inherits("QQuickText") && candidate->isVisible()
            && candidate->property("text").toString() == text)
            return candidate;
    }
    return nullptr;
}

QQuickItem *namedIn(QQuickItem *item, const QString &objectName)
{
    const QList<QQuickItem *> all = itemsIn(item);
    for (QQuickItem *candidate : all) {
        if (candidate->objectName() == objectName)
            return candidate;
    }
    return nullptr;
}

QRectF sceneRect(QQuickItem *item)
{
    return item->mapRectToScene(QRectF(0, 0, item->width(), item->height()));
}

QVariant evaluateIn(QObject *root, const QString &expression)
{
    QQmlExpression e(qmlContext(root), root, expression);
    const QVariant value = e.evaluate();
    if (e.hasError())
        qWarning("%s", qPrintable(e.error().toString()));
    return value;
}

// A language whose words for `sources` are much longer than English's, which is
// what a wider font does to them as well.
class LongerWords : public QTranslator {
public:
    LongerWords(QByteArrayList sources, QString suffix)
        : m_sources(std::move(sources)), m_suffix(std::move(suffix)) {}
    bool isEmpty() const override { return false; }
    QString translate(const char *, const char *source, const char *, int) const override
    {
        if (m_sources.contains(QByteArray(source)))
            return QString::fromUtf8(source) + m_suffix;
        return QString();
    }

private:
    QByteArrayList m_sources;
    QString m_suffix;
};

} // namespace

// The card was sized from TextMetrics, which takes a message as one line,
// newlines and all: the two-line import question was sized as both lines end to
// end, and the card spread across the window around a short text.
void TestQmlUi::aShortQuestionGetsANarrowCard()
{
    QObject *root = loadPage("components/ConfirmDialog.qml");
    QVERIFY(root);
    QQuickWindow window;
    QVERIFY(showInWindow(root, window, 400, 400));
    const QString message = QStringLiteral("Import it?\nServer: a.example");
    root->setProperty("text", message);
    root->setProperty("confirmText", QStringLiteral("Import"));
    QMetaObject::invokeMethod(root, "open");
    auto *card = root->findChild<QQuickItem *>(QStringLiteral("confirmCard"));
    auto *cancel = root->findChild<QQuickItem *>(QStringLiteral("cancelButton"));
    auto *confirm = root->findChild<QQuickItem *>(QStringLiteral("confirmButton"));
    QVERIFY(card && cancel && confirm);
    const qreal buttons = cancel->width() + 8 + confirm->width();
    const qreal fits = std::max(buttons, widestLine(message, 14)) + 28;
    QTRY_VERIFY2(card->width() <= fits + 2,
                 qPrintable(QStringLiteral("a %1 px card for %2 px of content").arg(card->width()).arg(fits)));
    delete root;
}

// The toast was sized the same way.
void TestQmlUi::aTwoLineToastIsAsWideAsItsLongestLine()
{
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = qobject_cast<QQuickWindow *>(root);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    auto *toast = root->findChild<QQuickItem *>(QStringLiteral("toast"));
    QVERIFY(toast);
    const QString message = QStringLiteral("Could not import.\nTry again.");
    QMetaObject::invokeMethod(root, "showToast", Q_ARG(QVariant, message));
    const qreal fits = std::max<qreal>(80, widestLine(message, 13) + 24);
    QTRY_VERIFY2(toast->width() <= fits + 2,
                 qPrintable(QStringLiteral("a %1 px toast for %2 px of text").arg(toast->width()).arg(fits)));
    delete root;
}

// A question that wraps was sized from its one-line width, so a card held to
// the window had broad empty sides around text that wrapped well short of them.
void TestQmlUi::aWrappedQuestionHasNoEmptySides()
{
    QObject *root = loadPage("components/ConfirmDialog.qml");
    QVERIFY(root);
    QQuickWindow window;
    QVERIFY(showInWindow(root, window, 400, 400));
    // Two words, each a little over half as wide as the card's text may be, so
    // the question wraps between them and each line leaves room beside it.
    const QString word = textOfWidth(QStringLiteral("Question"), 180, 14);
    const QString message = word + QLatin1Char(' ') + word;
    QVERIFY(widestLine(message, 14) > 400 - 84);
    root->setProperty("text", message);
    root->setProperty("confirmText", QStringLiteral("OK"));
    QMetaObject::invokeMethod(root, "open");
    auto *card = root->findChild<QQuickItem *>(QStringLiteral("confirmCard"));
    auto *cancel = root->findChild<QQuickItem *>(QStringLiteral("cancelButton"));
    auto *confirm = root->findChild<QQuickItem *>(QStringLiteral("confirmButton"));
    QVERIFY(card && cancel && confirm);
    const qreal buttons = cancel->width() + 8 + confirm->width();
    const qreal fits = std::max(buttons, widestLine(word, 14)) + 28;
    QTRY_VERIFY2(card->width() <= fits + 2,
                 qPrintable(QStringLiteral("a %1 px card for %2 px of content").arg(card->width()).arg(fits)));
    delete root;
}

// The toast was sized the same way.
void TestQmlUi::aWrappedToastHasNoEmptySides()
{
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = qobject_cast<QQuickWindow *>(root);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    auto *toast = root->findChild<QQuickItem *>(QStringLiteral("toast"));
    QVERIFY(toast);
    const QString word = textOfWidth(QStringLiteral("Message"), 200, 13);
    const QString message = word + QLatin1Char(' ') + word;
    QVERIFY(widestLine(message, 13) > window->width() - 60);
    QMetaObject::invokeMethod(root, "showToast", Q_ARG(QVariant, message));
    const qreal fits = widestLine(word, 13) + 24;
    QTRY_VERIFY2(toast->width() <= fits + 2,
                 qPrintable(QStringLiteral("a %1 px toast for %2 px of text").arg(toast->width()).arg(fits)));
    delete root;
}

// A name with no spaces in it ran past both edges of the toast; a fourth line
// was cut, and it was usually the one saying what to do; and a long message was
// gone in the same three seconds as "Copied".
void TestQmlUi::aLongToastIsShownWholeAndForLonger()
{
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = qobject_cast<QQuickWindow *>(root);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    auto *text = root->findChild<QQuickItem *>(QStringLiteral("toastText"));
    QObject *timer = root->findChild<QObject *>(QStringLiteral("toastTimer"));
    QVERIFY(text && timer);
    const auto show = [root](const QString &message) {
        QMetaObject::invokeMethod(root, "showToast", Q_ARG(QVariant, message));
    };

    const QString unbroken = textOfWidth(QStringLiteral("frankfurt"), 2.5 * window->width(), 13);
    show(unbroken);
    QVERIFY2(text->property("contentWidth").toReal() <= text->width() + 0.5,
             qPrintable(QStringLiteral("%1 px of text in a %2 px toast")
                                .arg(text->property("contentWidth").toReal()).arg(text->width())));
    QVERIFY(!text->property("truncated").toBool());

    const QString fiveLines = QStringLiteral("Could not connect.\nNo answer.\nIt may be down.\n"
                                             "Check the address.\nThen try again.");
    show(fiveLines);
    QCOMPARE(text->property("lineCount").toInt(), 5);
    QVERIFY(!text->property("truncated").toBool());

    show(QStringLiteral("Copied."));
    const int brief = timer->property("interval").toInt();
    show(fiveLines);
    QVERIFY2(timer->property("interval").toInt() > brief,
             qPrintable(QStringLiteral("%1 ms for five lines, as for one word").arg(brief)));
    delete root;
}

// On Home the toast sat across the middle of the speed tiles and cut their
// labels in half. A short one keeps to the gap between the config selector and
// the tiles; a longer one covers the tiles, whole, rather than the selector.
void TestQmlUi::aToastOnHomeKeepsOffTheSelectorAndTheTiles()
{
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = qobject_cast<QQuickWindow *>(root);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    auto *page = root->findChild<QObject *>(QStringLiteral("pageLoader"))->property("item").value<QQuickItem *>();
    QVERIFY(page);
    auto *label = namedIn(page, QStringLiteral("activeConfigLabel"));
    auto *tiles = namedIn(page, QStringLiteral("speedTiles"));
    auto *toast = root->findChild<QQuickItem *>(QStringLiteral("toast"));
    QVERIFY(label && tiles && toast);
    const QRectF selector = sceneRect(label);
    const QRectF tileRow = sceneRect(tiles);
    const auto describe = [&] {
        const QRectF t = sceneRect(toast);
        return QStringLiteral("toast %1..%2, selector %3..%4, tiles %5..%6")
                .arg(t.top()).arg(t.bottom()).arg(selector.top()).arg(selector.bottom())
                .arg(tileRow.top()).arg(tileRow.bottom());
    };

    QMetaObject::invokeMethod(root, "showToast", Q_ARG(QVariant, QStringLiteral("Config imported.")));
    QVERIFY2(!sceneRect(toast).intersects(selector) && !sceneRect(toast).intersects(tileRow),
             qPrintable(describe()));

    QMetaObject::invokeMethod(root, "showToast",
                              Q_ARG(QVariant, QStringLiteral("Could not connect.\nNo answer.\nTry again.")));
    QVERIFY2(!sceneRect(toast).intersects(selector), qPrintable(describe()));
    QVERIFY2(sceneRect(toast).top() <= tileRow.top() && sceneRect(toast).bottom() >= tileRow.bottom(),
             qPrintable(describe()));
    // And opaque, or the tiles show through it.
    QTRY_COMPARE(toast->opacity(), 1.0);
    delete root;
}

// The last minute of speeds sits over the tiles: as wide as both, as tall as one,
// 8 px above them, and the logo block stays clear of it.
void TestQmlUi::profileActionsAndLastSession()
{
    QTranslator russian;
    QVERIFY(russian.load(QStringLiteral(":/i18n/freetunnel_ru.qm")));
    QCoreApplication::installTranslator(&russian);
    const auto restore = qScopeGuard([&] { QCoreApplication::removeTranslator(&russian); });
    MockBackend backend;
    QQmlEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("backend"), &backend);
    engine.rootContext()->setContextProperty(QStringLiteral("desktop"), &m_desktop);
    backend.setThemeMode("dark");
    backend.setConfigs({QStringLiteral("Helsinki")});
    backend.setSessionDetails("Helsinki", "00:08:42");
    backend.setConnected(false);
    backend.setSplitEnabled(true);
    backend.setProfiles({"Default", QStringLiteral("Работа")});
    backend.selectProfile("Default");
    backend.setDomains({"example.org", "*.example.net"});
    backend.setAppRules({"firefox", "music"}, {"Firefox", QStringLiteral("Музыка")});
    backend.geoLists.clear();
    for (const auto &name : {QStringLiteral("Российские сайты"), QStringLiteral("Российские IP-адреса")}) {
        backend.geoLists.append(QVariantMap{{"id", name}, {"name", name}, {"enabled", true}, {"bypass", true},
            {"busy", false}, {"entries", 0}, {"skipped", 0}, {"updated", QString{}}, {"error", QString{}}});
    }
    std::unique_ptr<QObject> root(createMainWindow(engine));
    auto *window = qobject_cast<QQuickWindow *>(root.get());
    QVERIFY(window);
    window->resize(428, 690);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    const auto dir = qEnvironmentVariable("FT_PROFILE_PREVIEW_DIR");
    auto capture = [&](const QString &name) {
        if (dir.isEmpty()) return true;
        QTest::qWait(280);
        return QDir().mkpath(dir) && window->grabWindow().save(QDir(dir).filePath(name + ".png"));
    };
    root->setProperty("currentPage", 0);
    auto *summary = root->findChild<QQuickItem *>("sessionSummary");
    QVERIFY(summary && !summary->isVisible());
    backend.setLastSession({{"duration", "01:15:25"}, {"down", 475000000}, {"up", 28000000}});
    QTRY_VERIFY(summary->isVisible());
    QVERIFY(summary->property("text").toString().contains("01:15:25"));
    QVERIFY(capture("last-session"));
    backend.setConnected(true);
    QVariantList down, up;
    for (int i = 0; i < 60; ++i) {
        down << 1.e6 * (5 + 2.8 * std::sin(i / 4.0) + 1.0 * std::sin(i * 2.0) + 1.1 * std::sin(i / 1.4));
        up << 1.e6 * (1.3 + .8 * std::sin(i / 3.0) + .3 * std::cos(i));
    }
    backend.setHistory(down, up);
    auto *peaks = root->findChild<QQuickItem *>("sessionPeaks");
    auto *graph = root->findChild<QQuickItem *>("speedGraph");
    QVERIFY(peaks && graph && !summary->isVisible());
    // Resizing and switching to the live graph both schedule layout. The
    // screenshot path must not be what gives the graph time to reach its place.
    QVERIFY(pointAtUntil(*window, graph, [peaks] { return peaks->isVisible(); }));
    QVERIFY(capture("peak-speed"));
    QTest::mouseMove(window, QPoint(10, 10));
    QTRY_VERIFY(!peaks->isVisible());
    backend.setConnected(false);
    root->setProperty("currentPage", 2);
    QQuickItem *actions = nullptr;
    QTRY_VERIFY((actions = root->findChild<QQuickItem *>("profileActions")));
    QTRY_VERIFY(actions->width() > 0);
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, centreOf(actions));
    QTRY_VERIFY(root->property("windowPopupOpen").toBool());
    QVERIFY(capture("profile-actions"));
    auto *popup = qobject_cast<QQuickItem *>(evaluateIn(root.get(), QStringLiteral("selectPopup")).value<QObject *>());
    QVERIFY(popup);
    QTRY_VERIFY(popup->opacity() > 0.99);
    const auto bounds = sceneRect(popup);
    QVERIFY(bounds.right() <= window->width());
    const auto exportRow = QPointF(bounds.center().x(), bounds.bottom() - 24).toPoint();
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, exportRow);
    auto *confirm = root->findChild<QQuickItem *>("windowConfirm");
    QVERIFY(confirm);
    QTRY_VERIFY(confirm->isVisible());
    QVERIFY(capture("profile-export"));
}

void TestQmlUi::homeShowsTheSpeedGraphOverTheTiles()
{
    QVariantList down, up;
    for (int i = 0; i < 60; ++i) {
        down << 600000.0 + 500000.0 * std::sin(i / 6.0);
        up << 150000.0 + 100000.0 * std::sin(i / 4.0 + 1.0);
    }
    m_backend.setHistory(down, up);
    const auto clear = qScopeGuard([this] { m_backend.setHistory({}, {}); });
    QObject *root = loadPage("pages/HomePage.qml");
    QVERIFY(root);
    QQuickWindow window;
    QVERIFY(showInWindow(root, window, 400, 460));
    auto *graph = namedIn(qobject_cast<QQuickItem *>(root), QStringLiteral("speedGraph"));
    auto *tiles = namedIn(qobject_cast<QQuickItem *>(root), QStringLiteral("speedTiles"));
    auto *logo = namedIn(qobject_cast<QQuickItem *>(root), QStringLiteral("connectionLogo"));
    QVERIFY(graph && tiles && logo);
    const QRectF g = sceneRect(graph), t = sceneRect(tiles);
    QCOMPARE(g.width(), t.width());
    QCOMPARE(g.width(), 116.0 + 12.0 + 116.0);
    // The same height as a tile, not a second number.
    QCOMPARE(g.height(), 44.0);
    auto *tile = tiles->childItems().value(0);
    QVERIFY(tile);
    QCOMPARE(g.height(), tile->height());
    QCOMPARE(g.bottom() + 8.0, t.top());
    QCOMPARE(g.left(), t.left());
    QVERIFY2(sceneRect(logo).bottom() <= g.top(), "the logo block overlaps the graph");

    // Drawn, when it is asked for: a screenshot of Home with a minute of data.
    const QString shots = qEnvironmentVariable("FT_HOME_GRAPH_SHOT");
    if (!shots.isEmpty()) {
        QTest::qWait(300);
        QVERIFY(window.grabWindow().save(shots));
    }
    delete root;
}

// The picker was a fixed 250 px: a broad empty band around short names, and a
// long one cut all the same.
void TestQmlUi::theConfigPickerIsAsWideAsItsNames()
{
    const QStringList saved = m_backend.configs();
    const auto restore = qScopeGuard([this, saved] { m_backend.setConfigs(saved); });
    m_backend.setConfigs({QStringLiteral("Home"), QStringLiteral("Work")});
    QObject *root = loadPage("pages/HomePage.qml");
    QVERIFY(root);
    QQuickWindow window;
    QVERIFY(showInWindow(root, window, 400, 460));
    auto *label = root->findChild<QQuickItem *>(QStringLiteral("activeConfigLabel"));
    auto *picker = root->findChild<QQuickItem *>(QStringLiteral("configPicker"));
    QVERIFY(label && picker);
    const auto open = [&] {
        picker->setProperty("open", false);
        QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, centreOf(label));
        return picker->property("open").toBool();
    };
    QVERIFY(open());
    QVERIFY2(picker->width() <= 140.5, qPrintable(QStringLiteral("%1 px for two short names").arg(picker->width())));

    const QString longName = textOfWidth(QStringLiteral("Frankfurt premium"), 260, 14);
    QVERIFY(widestLine(longName, 14) + 30 < 400 - 16);
    m_backend.setConfigs({QStringLiteral("Home"), longName});
    QVERIFY(open());
    QQuickItem *row = nullptr;
    QTRY_VERIFY((row = textIn(picker, longName)) != nullptr);
    QVERIFY2(!row->property("truncated").toBool(),
             qPrintable(QStringLiteral("a %1 px name in a %2 px picker").arg(row->implicitWidth()).arg(picker->width())));
    QVERIFY(sceneRect(picker).left() >= 7.5 && sceneRect(picker).right() <= 400 - 7.5);
    delete root;
}

// The name above the logo was held to 260 px, which cut names the window had
// room for. Cut where it has to be, the arrow keeps to the text.
void TestQmlUi::theActiveConfigNameUsesTheRoomItHas()
{
    const QStringList saved = m_backend.configs();
    const auto restore = qScopeGuard([this, saved] {
        m_backend.setConfigs(saved);
        m_backend.selectConfig(0);
    });
    const QString name = textOfWidth(QStringLiteral("Frankfurt premium"), 275, 15, QFont::Medium);
    m_backend.setConfigs({name});
    m_backend.selectConfig(0);
    QObject *root = loadPage("pages/HomePage.qml");
    QVERIFY(root);
    QQuickWindow window;
    auto *page = showInWindow(root, window, 400, 460);
    QVERIFY(page);
    auto *label = root->findChild<QQuickItem *>(QStringLiteral("activeConfigLabel"));
    auto *arrow = root->findChild<QQuickItem *>(QStringLiteral("activeConfigArrow"));
    QVERIFY(label && arrow);
    QVERIFY2(!label->property("truncated").toBool(),
             qPrintable(QStringLiteral("a %1 px name given %2 px").arg(label->implicitWidth()).arg(label->width())));

    m_backend.setConfigs({textOfWidth(name, 500, 15, QFont::Medium)});
    m_backend.selectConfig(0);
    QVERIFY(label->property("truncated").toBool());
    const qreal textRight = sceneRect(label).left() + label->property("contentWidth").toReal();
    QVERIFY2(sceneRect(arrow).left() - textRight <= 7,
             qPrintable(QStringLiteral("the arrow %1 px after the text").arg(sceneRect(arrow).left() - textRight)));
    // Room is left for the + beside it, and the page's margin. Once laid out: the
    // column centres the selector in its next polish.
    QTRY_VERIFY2(sceneRect(arrow).right() <= 400 - 18 - 6 - 22 + 0.5,
             qPrintable(QStringLiteral("the arrow ends at %1").arg(sceneRect(arrow).right())));
    delete root;
}

// Connected, the row also holds the ping, the badge and three icons, and with a
// 30 px cell and the row's gap for each icon the name was left about 60 px at
// the default width: "Home server" was cut.
void TestQmlUi::theConnectedConfigKeepsRoomForItsName()
{
    const QString name = QStringLiteral("Home server");
    // The font is the app's own, so this is known, not a thing to skip on: the row
    // is laid out for a name about this wide, and a font that draws it wider than
    // that has to be answered by making the row fit it, not by not testing.
    const qreal drawn = widestLine(name, 14, QFont::Medium);
    QVERIFY2(drawn <= 95, qPrintable(QStringLiteral("Inter draws the name %1 px wide").arg(drawn)));
    const QStringList saved = m_backend.configs();
    const auto restore = qScopeGuard([this, saved] {
        m_backend.setConnected(false);
        m_backend.setConfigs(saved);
        m_backend.selectConfig(0);
    });
    m_backend.setConfigs({name, QStringLiteral("Backup")});
    m_backend.selectConfig(0);
    m_backend.setConnected(true);
    QObject *root = loadPage("pages/ConfigsPage.qml");
    QVERIFY(root);
    QQuickWindow window;
    auto *page = showInWindow(root, window, 400, 460);
    QVERIFY(page);
    QQuickItem *text = nullptr;
    QTRY_VERIFY((text = textIn(page, name)) != nullptr);
    QVERIFY(textIn(page, QStringLiteral("connected")));
    QVERIFY2(!text->property("truncated").toBool(),
             qPrintable(QStringLiteral("%1 px for a %2 px name").arg(text->width()).arg(text->implicitWidth())));
    delete root;
}

// The add menu was a fixed 240 px around three short labels.
void TestQmlUi::theImportMenuIsAsWideAsItsItems()
{
    QObject *root = loadPage("pages/ConfigsPage.qml");
    QVERIFY(root);
    QQuickWindow window;
    auto *page = showInWindow(root, window, 400, 460);
    QVERIFY(page);
    auto *menu = root->findChild<QQuickItem *>(QStringLiteral("importMenu"));
    QVERIFY(menu);
    menu->setProperty("open", true);
    QTRY_VERIFY(menu->isVisible());
    qreal widest = 0;
    for (const QString &label : {QStringLiteral("Paste from clipboard"), QStringLiteral("From file…"),
                                 QStringLiteral("Create new…")}) {
        QQuickItem *text = textIn(menu, label);
        QVERIFY2(text, qPrintable(label));
        widest = std::max(widest, text->implicitWidth());
        QVERIFY2(!text->property("truncated").toBool() && sceneRect(text).right() <= sceneRect(menu).right(),
                 qPrintable(label));
    }
    QVERIFY2(menu->width() <= std::max<qreal>(140, std::ceil(widest) + 40) + 0.5,
             qPrintable(QStringLiteral("a %1 px menu for %2 px labels").arg(menu->width()).arg(widest)));

    // Longer than the page can hold: cut, and inside the menu.
    const QString suffix = QStringLiteral(" in a much longer language, too long for any window to hold");
    LongerWords longer({"Paste from clipboard"}, suffix);
    QCoreApplication::installTranslator(&longer);
    m_engine.retranslate();
    const auto untranslate = qScopeGuard([this, &longer] {
        QCoreApplication::removeTranslator(&longer);
        m_engine.retranslate();
    });
    QQuickItem *paste = textIn(menu, QStringLiteral("Paste from clipboard") + suffix);
    QVERIFY(paste);
    QVERIFY(paste->property("truncated").toBool());
    QVERIFY(sceneRect(paste).right() <= sceneRect(menu).right() + 0.5);
    QVERIFY(sceneRect(menu).left() >= -0.5 && sceneRect(menu).right() <= 400.5);
    delete root;
}

// The window's select popup is held to the window, and an option longer than
// that ran off its edge, under the check mark, with nothing to say it went on.
void TestQmlUi::theSelectPopupElidesWhatTheWindowCannotHold()
{
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = qobject_cast<QQuickWindow *>(root);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    auto *popup = qobject_cast<QQuickItem *>(evaluateIn(root, QStringLiteral("selectPopup")).value<QObject *>());
    QVERIFY(popup);

    const QString longOption = textOfWidth(QStringLiteral("Profile"), 600, 14);
    evaluateIn(root, QStringLiteral("showSelect(pageLoader, [{v: 'a', t: '%1'}, {v: 'b', t: 'Short'}], 'a', null)")
                             .arg(longOption));
    QTRY_VERIFY(popup->isVisible());
    QQuickItem *option = nullptr;
    QTRY_VERIFY((option = textIn(popup, longOption)) != nullptr);
    QQuickItem *check = textIn(popup, QStringLiteral("✓"));
    QVERIFY(check);
    QVERIFY(option->property("truncated").toBool());
    QVERIFY2(option->mapToScene(QPointF(option->property("contentWidth").toReal(), 0)).x()
                     <= sceneRect(check).left() + 0.5,
             "the option runs under the check mark");

    // What the window can hold is not cut.
    const QString option2 = QStringLiteral("Everything else");
    evaluateIn(root, QStringLiteral("showSelect(pageLoader, [{v: 'a', t: 'Selective'}, {v: 'b', t: '%1'}], 'a', null)")
                             .arg(option2));
    QTRY_VERIFY((option = textIn(popup, option2)) != nullptr);
    QVERIFY(!option->property("truncated").toBool());
    delete root;
}

// Both are placed and sized when they open, and after a resize they hung away
// from the control they drop from.
// A shader-only layer can load, lay out and accept clicks while drawing nothing
// with QT_QUICK_BACKEND=software. Check pixels in all three actual popup cards.
void TestQmlUi::popupContentsAreRendered_data()
{
    QTest::addColumn<QString>("mode");
    QTest::addColumn<int>("popupKind");
    for (const QString &mode : {QStringLiteral("light"), QStringLiteral("dark")}) {
        for (int kind = 0; kind < 3; ++kind)
            QTest::newRow(qPrintable(mode + QString::number(kind))) << mode << kind;
    }
}

void TestQmlUi::popupContentsAreRendered()
{
    QFETCH(QString, mode);
    QFETCH(int, popupKind);
    const QString savedTheme = m_backend.themeMode();
    const QStringList savedConfigs = m_backend.configs();
    const auto restore = qScopeGuard([this, savedTheme, savedConfigs] {
        m_backend.setThemeMode(savedTheme);
        m_backend.setConfigs(savedConfigs);
    });
    m_backend.setThemeMode(mode);
    m_backend.setConfigs({QStringLiteral("Home"), QStringLiteral("Work")});
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    const auto deleteRoot = qScopeGuard([root] { delete root; });
    auto *window = qobject_cast<QQuickWindow *>(root);
    QVERIFY(window);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    QQuickItem *popup = nullptr;
    if (popupKind == 2) {
        auto *anchor = root->findChild<QQuickItem *>(QStringLiteral("activeConfigLabel"));
        QVERIFY(anchor);
        const QVariantList options{QVariantMap{{QStringLiteral("v"), QStringLiteral("a")},
                                              {QStringLiteral("t"), QStringLiteral("First")}},
                                   QVariantMap{{QStringLiteral("v"), QStringLiteral("b")},
                                              {QStringLiteral("t"), QStringLiteral("Second")}}};
        QVERIFY(QMetaObject::invokeMethod(root, "showSelect",
            Q_ARG(QVariant, QVariant::fromValue(static_cast<QObject *>(anchor))),
            Q_ARG(QVariant, options), Q_ARG(QVariant, QStringLiteral("a")), Q_ARG(QVariant, QVariant())));
        popup = qobject_cast<QQuickItem *>(evaluateIn(root, QStringLiteral("selectPopup")).value<QObject *>());
    } else {
        root->setProperty("currentPage", popupKind);
        const QString name = popupKind == 0 ? QStringLiteral("configPicker") : QStringLiteral("importMenu");
        QTRY_VERIFY((popup = root->findChild<QQuickItem *>(name)) != nullptr);
        if (popupKind == 0) {
            auto *label = root->findChild<QQuickItem *>(QStringLiteral("activeConfigLabel"));
            QVERIFY(label);
            QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, centreOf(label));
        } else {
            popup->setProperty("open", true);
        }
    }
    QVERIFY(popup);
    QTRY_VERIFY(popup->opacity() > 0.99);
    const QString captureDir = qEnvironmentVariable("FT_UI_SCREENSHOT_DIR");
    if (!captureDir.isEmpty()) {
        QVERIFY(QDir().mkpath(captureDir));
        QTest::qWait(160); // Let the popup's slide animation finish as well.
        QVERIFY(window->grabWindow().save(captureDir + QLatin1Char('/') + mode
                                         + QString::number(popupKind) + QStringLiteral(".png")));
    }
    // Distinguish the card from the identical page background beneath it. The
    // sample is inside the top padding, away from the border and menu labels.
    const QColor markerColor(QStringLiteral("#e71bc5"));
    popup->setProperty("color", markerColor);
    const auto cardIsDrawn = [&] {
        const QImage frame = window->grabWindow();
        if (frame.isNull())
            return false;
        const QPoint pixel = (popup->mapToScene(QPointF(popup->width() / 2, 3))
                              * frame.devicePixelRatio()).toPoint();
        return frame.rect().contains(pixel) && frame.pixelColor(pixel) == markerColor;
    };
    QTRY_VERIFY2(cardIsDrawn(), "the popup exists but its background is not rendered");
    if (qEnvironmentVariable("QT_QUICK_BACKEND") == QStringLiteral("software"))
        QCOMPARE(window->rendererInterface()->graphicsApi(), QSGRendererInterface::Software);
}

void TestQmlUi::popupsCloseWhenTheWindowIsResized()
{
    {
        QObject *root = loadPage("pages/HomePage.qml");
        QVERIFY(root);
        QQuickWindow window;
        auto *page = showInWindow(root, window, 400, 460);
        QVERIFY(page);
        auto *label = root->findChild<QQuickItem *>(QStringLiteral("activeConfigLabel"));
        auto *picker = root->findChild<QQuickItem *>(QStringLiteral("configPicker"));
        QVERIFY(label && picker);
        QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, centreOf(label));
        QVERIFY(picker->property("open").toBool());
        page->setWidth(520);
        QVERIFY2(!picker->property("open").toBool(), "the config picker stayed open");
        QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, centreOf(label));
        QVERIFY(picker->property("open").toBool());
        page->setHeight(600);
        QVERIFY2(!picker->property("open").toBool(), "the config picker stayed open");
        delete root;
    }
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = qobject_cast<QQuickWindow *>(root);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    evaluateIn(root, QStringLiteral("showSelect(pageLoader, [{v: 'a', t: 'A'}], 'a', null)"));
    QVERIFY(evaluateIn(root, QStringLiteral("selectPopup.open")).toBool());
    window->resize(520, 600);
    QTRY_VERIFY2(!evaluateIn(root, QStringLiteral("selectPopup.open")).toBool(), "the select popup stayed open");
    delete root;
}

// Save and Cancel were a fixed 88 px, and «Сохранить» all but touched the edges.
void TestQmlUi::theEditorsButtonsFitTheirLabels()
{
    LongerWords longer({"Save", "Cancel"}, QStringLiteral(" and close"));
    QCoreApplication::installTranslator(&longer);
    m_engine.retranslate();
    const auto untranslate = qScopeGuard([this, &longer] {
        QCoreApplication::removeTranslator(&longer);
        m_engine.retranslate();
    });
    QObject *root = loadPage("CreateConfigOverlay.qml");
    QVERIFY(root);
    QQuickWindow window;
    auto *page = showInWindow(root, window, 400, 700);
    QVERIFY(page);
    for (const QString &label : {QStringLiteral("Save and close"), QStringLiteral("Cancel and close")}) {
        QQuickItem *text = textIn(page, label);
        QVERIFY2(text, qPrintable(label));
        QVERIFY2(text->parentItem()->width() >= text->implicitWidth() + 24,
                 qPrintable(QStringLiteral("«%1», %2 px, on a %3 px button")
                                    .arg(label).arg(text->implicitWidth()).arg(text->parentItem()->width())));
    }
    delete root;
}

// A link as wide as its row took a click anywhere along the row, far from its
// words.
void TestQmlUi::linksActOnlyOverTheirWords()
{
    {
        m_backend.logPathOverride = QStringLiteral("/tmp/freetunnel.log");
        const auto restore = qScopeGuard([this] { m_backend.logPathOverride.clear(); });
        QObject *root = loadPage("pages/LogsPage.qml");
        QVERIFY(root);
        QQuickWindow window;
        auto *page = showInWindow(root, window, 400, 460);
        QVERIFY(page);
        auto *link = root->findChild<QQuickItem *>(QStringLiteral("logPathLink"));
        QVERIFY(link);
        QVERIFY2(link->width() <= std::ceil(link->parentItem()->implicitWidth()) + 0.5,
                 qPrintable(QStringLiteral("a %1 px link for a %2 px path")
                                    .arg(link->width()).arg(link->parentItem()->implicitWidth())));
        // Auto-scroll keeps to the right, where it was.
        QQuickItem *autoScroll = textIn(page, QStringLiteral("Auto-scroll"));
        QVERIFY(autoScroll);
        QVERIFY(sceneRect(autoScroll).left() > 200);
        delete root;
    }
    QObject *root = loadPage("AppPickerOverlay.qml");
    QVERIFY(root);
    QQuickWindow window;
    QVERIFY(showInWindow(root, window, 400, 700));
    auto *link = root->findChild<QQuickItem *>(QStringLiteral("chooseFileLink"));
    QVERIFY(link);
    QVERIFY2(link->width() <= std::ceil(link->implicitWidth()) + 0.5,
             qPrintable(QStringLiteral("a %1 px link for %2 px of words").arg(link->width()).arg(link->implicitWidth())));
    delete root;
}

// Chips cut their names at a fixed 190 px, 130 for a profile, with the row to
// spare; they are the only place the name is shown.
void TestQmlUi::chipsAreCutOnlyWhereTheRowEnds()
{
    const QStringList routes = m_backend.excludedRoutes();
    const QStringList profiles = m_backend.profiles();
    const QStringList rules = m_backend.appRules();
    const QStringList labels = m_backend.appRuleLabels();
    const auto restore = qScopeGuard([&] {
        m_backend.setDomains({});
        m_backend.setExcludedRoutes(routes);
        m_backend.setProfiles(profiles);
        m_backend.setAppRules(rules, labels);
    });
    const QString domain = textOfWidth(QStringLiteral("downloads.example."), 230, 13);
    const QString profile = textOfWidth(QStringLiteral("Streaming "), 170, 13);
    const QString app = textOfWidth(QStringLiteral("Firefox "), 230, 13);
    const QString route = textOfWidth(QStringLiteral("2001:db8:"), 230, 13);
    m_backend.setDomains({domain});
    m_backend.setProfiles({QStringLiteral("Default"), profile});
    m_backend.setAppRules({QStringLiteral("/usr/bin/app")}, {app});
    m_backend.setExcludedRoutes({route});

    const auto check = [](QQuickItem *page, const QString &name) {
        QQuickItem *text = textIn(page, name);
        if (!text)
            return QStringLiteral("«%1» is not on the page").arg(name);
        if (text->property("truncated").toBool())
            return QStringLiteral("«%1», %2 px, cut to %3 px").arg(name).arg(text->implicitWidth()).arg(text->width());
        return QString();
    };
    {
        QObject *root = loadPage("pages/SplitPage.qml");
        QVERIFY(root);
        QQuickWindow window;
        auto *page = showInWindow(root, window, 400, 1400);
        QVERIFY(page);
        for (const QString &name : {domain, profile, app}) {
            const QString problem = check(page, name);
            QVERIFY2(problem.isEmpty(), qPrintable(problem));
        }
        // Longer than the row: cut, and the chip inside the page.
        const QString longer = textOfWidth(domain, 600, 13);
        m_backend.setDomains({longer});
        QQuickItem *text = textIn(page, longer);
        QVERIFY(text);
        QVERIFY(text->property("truncated").toBool());
        QVERIFY(sceneRect(text->parentItem()).right() <= 400.5);
        delete root;
    }
    QObject *root = loadPage("pages/SettingsPage.qml");
    QVERIFY(root);
    QQuickWindow window;
    auto *page = showInWindow(root, window, 400, 1400);
    QVERIFY(page);
    const QString problem = check(page, route);
    QVERIFY2(problem.isEmpty(), qPrintable(problem));
    delete root;
}

void TestQmlUi::subscriptionRefreshAsksBeforeDiscardingEditorChanges()
{
    const QStringList previousConfigs = m_backend.configs();
    m_backend.setConfigs({QStringLiteral("Subscribed")});
    const QString path = m_backend.configPath(0);
    m_backend.subscriptionPaths = {path};
    m_backend.refreshedSubscriptions.clear();
    auto restore = qScopeGuard([&] { m_backend.subscriptionPaths.clear(); m_backend.setConfigs(previousConfigs); });
    QScopedPointer<QObject> root(createMainWindow(m_engine));
    QVERIFY(root);
    auto *window = qobject_cast<QQuickWindow *>(root.data());
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    root->setProperty("editIndex", 0);
    root->setProperty("overlay", QStringLiteral("create"));
    QObject *field = nullptr;
    QTRY_VERIFY((field = root->findChild<QObject *>(QStringLiteral("nameField"))) != nullptr);
    field->setProperty("text", QStringLiteral("Unsaved name"));
    QObject *refresh = root->findChild<QObject *>(QStringLiteral("refreshSubscriptionAction"));
    QVERIFY(refresh);
    QObject *form = root->findChild<QObject *>(QStringLiteral("editorForm"));
    QVERIFY(form);
    form->setProperty("contentY", qMax(0.0, form->property("contentHeight").toDouble() - form->property("height").toDouble()));
    QCoreApplication::processEvents();
    QQmlExpression click(QQmlEngine::contextForObject(refresh), refresh, QStringLiteral("clicked(null)"));
    click.evaluate();
    QVERIFY2(!click.hasError(), qPrintable(click.error().toString()));
    QObject *prompt = root->findChild<QObject *>(QStringLiteral("windowConfirm"));
    QVERIFY(prompt->property("visible").toBool());
    QVERIFY(m_backend.refreshedSubscriptions.isEmpty());
    QMetaObject::invokeMethod(prompt, "cancel");
    QCOMPARE(field->property("text").toString(), QStringLiteral("Unsaved name"));
    QVERIFY(m_backend.refreshedSubscriptions.isEmpty());
}

void TestQmlUi::subscriptionConsentIsQueuedAndCancellationDoesNotFetch()
{
    m_backend.fetchedSubscriptions.clear();
    m_backend.canceledSubscriptions.clear();
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = qobject_cast<QQuickWindow *>(root);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    QObject *prompt = root->findChild<QObject *>(QStringLiteral("windowConfirm"));
    QVERIFY(prompt);
    emit m_backend.subscriptionConsentRequired(QStringLiteral("first"), {{QStringLiteral("origin"), QStringLiteral("https://one.example")}});
    emit m_backend.subscriptionConsentRequired(QStringLiteral("second"), {{QStringLiteral("origin"), QStringLiteral("https://two.example")}});
    QVERIFY(prompt->property("text").toString().contains(QStringLiteral("one.example")));
    QVERIFY(m_backend.fetchedSubscriptions.isEmpty());
    QTest::keyClick(window, Qt::Key_Escape);
    QCOMPARE(m_backend.canceledSubscriptions, QStringList{QStringLiteral("first")});
    QTRY_VERIFY(prompt->property("visible").toBool());
    QTRY_VERIFY(prompt->property("text").toString().contains(QStringLiteral("two.example")));
    QMetaObject::invokeMethod(prompt, "close");
    QMetaObject::invokeMethod(prompt, "confirmed");
    QCOMPARE(m_backend.fetchedSubscriptions, QStringList{QStringLiteral("second")});
    delete root;
}

// A link arriving while "Discard unsaved changes?" is up puts the import prompt
// on top of it. The hidden prompt kept Return and Escape, so Return meant for the
// import threw the edits away.
void TestQmlUi::theWindowConfirmOwnsTheKeysOverTheEditorsPrompt()
{
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = qobject_cast<QQuickWindow *>(root);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    root->setProperty("overlay", QStringLiteral("create"));
    QObject *discard = nullptr;
    QTRY_VERIFY((discard = root->findChild<QObject *>(QStringLiteral("discardConfirm"))) != nullptr);
    QObject *prompt = root->findChild<QObject *>(QStringLiteral("windowConfirm"));
    QVERIFY(prompt);
    QMetaObject::invokeMethod(discard, "open");
    QMetaObject::invokeMethod(root, "showConfirm", Q_ARG(QVariant, QStringLiteral("Import it?")),
                              Q_ARG(QVariant, QStringLiteral("Import")), Q_ARG(QVariant, QVariant()));
    QVERIFY(prompt->property("visible").toBool());
    QTRY_VERIFY(prompt->property("armed").toBool() && discard->property("armed").toBool());
    QSignalSpy discarded(discard, SIGNAL(confirmed()));

    QTest::keyClick(window, Qt::Key_Escape);
    QVERIFY2(!prompt->property("visible").toBool(), "Escape answers the prompt on top");
    QVERIFY(discard->property("visible").toBool());
    QMetaObject::invokeMethod(root, "showConfirm", Q_ARG(QVariant, QStringLiteral("Import it?")),
                              Q_ARG(QVariant, QStringLiteral("Import")), Q_ARG(QVariant, QVariant()));
    QTRY_VERIFY(prompt->property("armed").toBool());
    QTest::keyClick(window, Qt::Key_Return);
    QVERIFY(!prompt->property("visible").toBool());
    QCOMPARE(discarded.count(), 0); // the edits are still there to decide on
    // A second Return right after, as from a double press or a held key, does not
    // answer the question that is underneath: it has only just got the keys back.
    QTest::keyClick(window, Qt::Key_Return);
    QCOMPARE(discarded.count(), 0);
    QTRY_VERIFY(discard->property("armed").toBool());

    // Nor does Tab leave it for the form behind.
    auto *name = root->findChild<QObject *>(QStringLiteral("nameField"))->property("input").value<QQuickItem *>();
    QVERIFY(name);
    QTest::keyClick(window, Qt::Key_Tab);
    QVERIFY2(!name->hasActiveFocus(), "Tab went into the form behind the question");
    QVERIFY(qobject_cast<QQuickItem *>(discard)->hasActiveFocus());
    delete root;
}

// Where Qt draws the file dialog itself, the editor's window-wide Escape saw the
// dialog's Escape too, closed the editor and destroyed the dialog mid-key.
void TestQmlUi::escapeStandsDownForTheEditorsFileDialog()
{
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    root->setProperty("overlay", QStringLiteral("create"));
    QObject *dialog = nullptr;
    QTRY_VERIFY((dialog = root->findChild<QObject *>(QStringLiteral("certificateDialog"))) != nullptr);
    QObject *overlay = root->findChild<QObject *>(QStringLiteral("createOverlay"));
    QVERIFY(overlay);
    QObject *escape = nullptr;
    const auto children = overlay->children();
    for (QObject *o : children) {
        if (o->inherits("QQuickShortcut")
            && o->property("sequences").toList().contains(QStringLiteral("Escape")))
            escape = o;
    }
    QVERIFY2(escape, "the editor's Escape shortcut");
    QVERIFY(escape->property("enabled").toBool());
    QMetaObject::invokeMethod(dialog, "open");
    QTRY_VERIFY(dialog->property("visible").toBool());
    QVERIFY2(!escape->property("enabled").toBool(), "the file dialog's Escape is its own");
    QMetaObject::invokeMethod(dialog, "close");
    delete root;
}

// A certificate file the backend will not read (outside the user's folders, a
// link, over 1 MB) comes back as an empty text, and the field took it: a
// certificate pasted there was wiped, with nothing to say so, and Save wrote none.
void TestQmlUi::aRefusedCertificateFileKeepsTheField()
{
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    root->setProperty("overlay", QStringLiteral("create"));
    QObject *dialog = nullptr;
    QTRY_VERIFY((dialog = root->findChild<QObject *>(QStringLiteral("certificateDialog"))) != nullptr);
    QObject *cert = root->findChild<QObject *>(QStringLiteral("certificateField"));
    QVERIFY(cert);
    const QString pasted = QStringLiteral("-----BEGIN CERTIFICATE-----\nPASTED\n-----END CERTIFICATE-----");
    cert->setProperty("text", pasted);

    m_backend.textFileContent.clear();
    const int reads = m_backend.textFileReads;
    QVERIFY(QMetaObject::invokeMethod(dialog, "accepted"));
    QCOMPARE(m_backend.textFileReads, reads + 1); // the pick was taken to the backend
    QCOMPARE(cert->property("text").toString(), pasted);

    // A file that is read still replaces what was there.
    m_backend.textFileContent = QStringLiteral("-----BEGIN CERTIFICATE-----\nLOADED\n-----END CERTIFICATE-----");
    QVERIFY(QMetaObject::invokeMethod(dialog, "accepted"));
    QCOMPARE(cert->property("text").toString(), m_backend.textFileContent);
    m_backend.textFileContent.clear();
    delete root;
}

// ⌘V on Configs imports a link from the clipboard. The page stays loaded under
// the config editor, and the shortcut is the window's, so a paste over the form
// that no field took was an import all the same: "No tt:// link in the
// clipboard", or an import prompt, on top of the half-edited config.
void TestQmlUi::pasteImportsOnlyWhileTheConfigsPageIsInFront()
{
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = qobject_cast<QQuickWindow *>(root);
    QVERIFY(window);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    root->setProperty("currentPage", 1);
    const int before = m_backend.clipboardImports;
    QTest::keyClick(window, Qt::Key_V, Qt::ControlModifier); // ⌘V on macOS
    QCOMPARE(m_backend.clipboardImports, before + 1);

    // The editor, with the keyboard on its card: a click on its empty space.
    root->setProperty("overlay", QStringLiteral("create"));
    QQuickItem *overlay = nullptr;
    QTRY_VERIFY((overlay = root->findChild<QQuickItem *>(QStringLiteral("createOverlay"))) != nullptr);
    QQuickItem *title = textIn(overlay, QStringLiteral("New config"));
    QVERIFY(title);
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, centreOf(title));
    QTest::keyClick(window, Qt::Key_V, Qt::ControlModifier);
    QCOMPARE(m_backend.clipboardImports, before + 1);
    root->setProperty("overlay", QString());

    // Nor while the window is asking something over the page.
    QObject *prompt = root->findChild<QObject *>(QStringLiteral("windowConfirm"));
    QVERIFY(prompt);
    QMetaObject::invokeMethod(root, "showConfirm", Q_ARG(QVariant, QStringLiteral("Delete it?")),
                              Q_ARG(QVariant, QStringLiteral("Delete")), Q_ARG(QVariant, QVariant()));
    QVERIFY(prompt->property("visible").toBool());
    QTest::keyClick(window, Qt::Key_V, Qt::ControlModifier);
    QCOMPARE(m_backend.clipboardImports, before + 1);
    QMetaObject::invokeMethod(prompt, "close");

    QTest::keyClick(window, Qt::Key_V, Qt::ControlModifier);
    QCOMPARE(m_backend.clipboardImports, before + 2);
    delete root;
}

// Tab did nothing in the editor: plain text inputs are not in the tab chain.
void TestQmlUi::tabMovesThroughTheEditorsFields()
{
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = qobject_cast<QQuickWindow *>(root);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    root->setProperty("overlay", QStringLiteral("create"));
    QObject *name = nullptr;
    QTRY_VERIFY((name = root->findChild<QObject *>(QStringLiteral("nameField"))) != nullptr);
    auto *nameInput = name->property("input").value<QQuickItem *>();
    auto *hostInput = root->findChild<QObject *>(QStringLiteral("hostField"))->property("input").value<QQuickItem *>();
    auto *cert = root->findChild<QQuickItem *>(QStringLiteral("certificateField"));
    QVERIFY(nameInput && hostInput && cert);

    nameInput->forceActiveFocus();
    QTest::keyClick(window, Qt::Key_Tab);
    QVERIFY2(hostInput->hasActiveFocus(), "Tab moves from Name to Server host");
    QTest::keyClick(window, Qt::Key_Backtab, Qt::ShiftModifier);
    QVERIFY(nameInput->hasActiveFocus());

    cert->forceActiveFocus();
    QTest::keyClick(window, Qt::Key_Tab);
    QVERIFY2(!cert->hasActiveFocus(), "Tab leaves the certificate field too");
    QVERIFY(!cert->property("text").toString().contains(QLatin1Char('\t')));

    // And the field Tab reaches is brought into view: at the default size the
    // certificate sits below the fold, and typing went in unseen.
    auto *form = root->findChild<QQuickItem *>(QStringLiteral("editorForm"));
    QVERIFY(form);
    nameInput->forceActiveFocus();
    QCOMPARE(form->property("contentY").toReal(), 0.0);
    for (int i = 0; i < 20 && !cert->hasActiveFocus(); ++i)
        QTest::keyClick(window, Qt::Key_Tab);
    QVERIFY(cert->hasActiveFocus());
    const qreal top = cert->mapToItem(form, QPointF(0, 0)).y();
    QVERIFY2(top >= 0 && top < form->height(),
             qPrintable(QStringLiteral("the certificate field is at %1 in a %2 px view").arg(top).arg(form->height())));
    delete root;
}

// An error from Save showed at the bottom, on the editor's own Save and Cancel,
// and took the click meant for them.
void TestQmlUi::aToastStaysOffTheEditorsButtons()
{
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = qobject_cast<QQuickWindow *>(root);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    auto *toast = root->findChild<QQuickItem *>(QStringLiteral("toast"));
    QVERIFY(toast);
    root->setProperty("overlay", QStringLiteral("create"));
    QMetaObject::invokeMethod(root, "showToast", Q_ARG(QVariant, QStringLiteral("Fill in host")));
    QVERIFY2(toast->y() + toast->height() < window->height() / 2.0, "over the editor, the toast is at the top");
    root->setProperty("overlay", QString());
    QVERIFY(toast->y() > window->height() / 2.0);
    delete root;
}

namespace {

// A text's line count and what it shows, as far as a test can see it.
QString shown(QObject *text) { return text ? text->property("text").toString() : QString(); }

// WCAG relative luminance, for a contrast check that means what it says.
double luminance(const QColor &c)
{
    const auto channel = [](double v) {
        return v <= 0.03928 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * channel(c.redF()) + 0.7152 * channel(c.greenF()) + 0.0722 * channel(c.blueF());
}

double contrast(const QColor &a, const QColor &b)
{
    const double la = luminance(a);
    const double lb = luminance(b);
    return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
}

} // namespace

// The view keeps its text while a selection is held, so a live update cannot
// wipe what the user is copying. Clear honoured that too, and left the whole old
// log on screen with "Logs will appear after connecting" drawn over it.
void TestQmlUi::clearEmptiesTheLogEvenWithASelection()
{
    m_backend.appendLog(QStringLiteral("a line to select"));
    QObject *root = loadPage("pages/LogsPage.qml");
    QVERIFY(root);
    QQuickWindow window;
    QVERIFY(showInWindow(root, window, 400, 460));
    auto *view = root->findChild<QQuickItem *>(QStringLiteral("logView"));
    auto *clear = root->findChild<QQuickItem *>(QStringLiteral("clearLogs"));
    QVERIFY(view && clear);
    QVERIFY(!shown(view).isEmpty());
    QMetaObject::invokeMethod(view, "selectAll");
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, centreOf(clear));
    QVERIFY2(shown(view).isEmpty(), "Clear left the old log on screen");
    delete root;
}

// And nothing retried once the selection went, so the view stayed stale for good.
void TestQmlUi::aHeldLogCatchesUpWhenTheSelectionGoes()
{
    m_backend.appendLog(QStringLiteral("before"));
    QObject *root = loadPage("pages/LogsPage.qml");
    QVERIFY(root);
    QQuickWindow window;
    QVERIFY(showInWindow(root, window, 400, 460));
    auto *view = root->findChild<QQuickItem *>(QStringLiteral("logView"));
    QVERIFY(view);
    QMetaObject::invokeMethod(view, "selectAll");
    m_backend.appendLog(QStringLiteral("arrived while selected"));
    QTest::qWait(400); // past the refresh interval
    QVERIFY2(!shown(view).contains(QStringLiteral("arrived while selected")),
             "the selection holds the view");
    QMetaObject::invokeMethod(view, "deselect");
    QTRY_VERIFY(shown(view).contains(QStringLiteral("arrived while selected")));
    m_backend.clearLogs();
    delete root;
}

namespace {

// How many pixel rows of an area have something drawn on them, in a frame
// rendered the way the window renders one. Anything visibly off the background
// counts, so a box drawn for a glyph the font lacks counts as well as a real one.
// Lines of text leave the gaps between them bare: about three rows in five are
// drawn on, and none at all when the log is blank.
int inkedRows(QQuickWindow &window, QQuickItem *area, int *rows)
{
    const QImage frame = window.grabWindow();
    const qreal dpr = frame.devicePixelRatio();
    const QRect r = QRectF(area->mapToScene(QPointF(0, 0)) * dpr, area->size() * dpr).toRect()
                            .intersected(frame.rect());
    // The log's own background, beside the text but inside its box.
    const QColor background = frame.pixelColor(r.left() - int(6 * dpr), r.top() + r.height() / 2);
    const auto off = [&background](const QColor &c) {
        return qAbs(c.red() - background.red()) > 48 || qAbs(c.green() - background.green()) > 48
               || qAbs(c.blue() - background.blue()) > 48;
    };
    int inked = 0;
    for (int y = r.top(); y <= r.bottom(); ++y) {
        for (int x = r.left(); x <= r.right(); ++x) {
            if (off(frame.pixelColor(x, y))) {
                ++inked;
                break;
            }
        }
    }
    *rows = r.height();
    return inked;
}

void appendLogLines(MockBackend &backend, int count, int length, const QString &tag)
{
    for (int i = 0; i < count; ++i) {
        QString line = QStringLiteral("%1 %2 ").arg(tag).arg(i);
        while (line.size() < length)
            line += QStringLiteral("tunnel event ok ");
        backend.appendLog(line.left(length));
    }
}

} // namespace

// The log went blank after FreeTunnel came back from the tray, or after a burst
// of short lines, and stayed blank until it was scrolled or the page reopened.
// Past 10,000 characters Qt's TextEdit builds only the lines in view, and a new
// text that ended above the first of them left it building none (QTBUG-145449).
// Here the log's 500 lines are long ones, drawn at its end, first as the page
// opens and again after a refresh; then 500 short ones replace them, a text a
// third as long. The page's first text and a refresh are both covered that way:
// either one left to Qt's culling blanks the short log.
void TestQmlUi::aShorterLogIsStillDrawn_data()
{
    QTest::addColumn<bool>("inTheTray");
    QTest::newRow("while in view") << false;
    QTest::newRow("while in the tray") << true;
}

void TestQmlUi::aShorterLogIsStillDrawn()
{
    QFETCH(bool, inTheTray);
    m_backend.clearLogs();
    const auto restore = qScopeGuard([this] { m_backend.clearLogs(); });
    appendLogLines(m_backend, 500, 200, QStringLiteral("first"));
    QObject *root = loadPage("pages/LogsPage.qml");
    QVERIFY(root);
    QQuickWindow window;
    QVERIFY(showInWindow(root, window, 400, 460));
    auto *view = root->findChild<QQuickItem *>(QStringLiteral("logView"));
    auto *flick = root->findChild<QQuickItem *>(QStringLiteral("logFlick"));
    QVERIFY(view && flick);
    const auto atTheEnd = [flick] {
        return qAbs(flick->property("contentY").toReal()
                    - (flick->property("contentHeight").toReal() - flick->height()))
               < 1;
    };
    int rows = 0;
    for (const QString &tag : {QStringLiteral("first"), QStringLiteral("second")}) {
        if (tag != QLatin1String("first"))
            appendLogLines(m_backend, 500, 200, tag);
        QTRY_VERIFY(shown(view).contains(tag + QStringLiteral(" 499 ")));
        QTRY_VERIFY(flick->property("contentY").toReal() > 0 && atTheEnd());
        const int inked = inkedRows(window, flick, &rows);
        QVERIFY2(inked > rows / 3, qPrintable(QStringLiteral("the %1 long log: %2 of %3 rows drawn")
                                                      .arg(tag).arg(inked).arg(rows)));
    }
    const int longLength = shown(view).size();

    if (inTheTray)
        window.hide();
    appendLogLines(m_backend, 500, 60, QStringLiteral("short"));
    QTRY_VERIFY(shown(view).contains(QStringLiteral("short 499 ")));
    QVERIFY2(shown(view).size() < longLength / 2, "the new log has to be much the shorter");
    QTRY_VERIFY(atTheEnd());
    if (inTheTray) {
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
    }
    const int inked = inkedRows(window, flick, &rows);
    QVERIFY2(inked > rows / 3, qPrintable(QStringLiteral("the short log: %1 of %2 rows drawn").arg(inked).arg(rows)));
    delete root;
}

// Logging off writes nothing new, and the page promised lines that never came.
void TestQmlUi::theLogsPageSaysWhenLoggingIsOff()
{
    m_backend.clearLogs();
    m_backend.setLoggingEnabled(false);
    const auto restore = qScopeGuard([this] { m_backend.setLoggingEnabled(true); });
    QObject *root = loadPage("pages/LogsPage.qml");
    QVERIFY(root);
    QQuickWindow window;
    QVERIFY(showInWindow(root, window, 400, 460));
    auto *notice = root->findChild<QQuickItem *>(QStringLiteral("loggingOffNotice"));
    auto *placeholder = root->findChild<QQuickItem *>(QStringLiteral("logsPlaceholder"));
    auto *turnOn = root->findChild<QQuickItem *>(QStringLiteral("turnLoggingOn"));
    QVERIFY(notice && placeholder && turnOn);
    QVERIFY(notice->isVisible());
    QVERIFY2(!placeholder->isVisible(), "no promise of logs that will not come");
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, centreOf(turnOn));
    QVERIFY(m_backend.loggingEnabled());
    QVERIFY(!notice->isVisible());
    delete root;
}

// Clicking the status line always started a new check: over "Version X is
// available" it downloaded nothing, and mid-download it started a check that
// then offered the same download again.
void TestQmlUi::theUpdateLineDoesWhatItOffers()
{
    const auto restore = qScopeGuard([this] { m_backend.setUpdate(QString(), QString()); });
    QObject *root = loadPage("pages/SettingsPage.qml");
    QVERIFY(root);
    QQuickWindow window;
    QVERIFY(showInWindow(root, window, 400, 1400));
    auto *line = root->findChild<QQuickItem *>(QStringLiteral("updateStatus"));
    QVERIFY(line);
    // On the words: the line spans the row so that it can wrap, and only the
    // words act.
    const auto click = [&] {
        const QPointF words(line->property("contentWidth").toReal() / 2, line->height() / 2);
        QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, line->mapToScene(words).toPoint());
    };

    // Beside the words, nothing: the line spans the row, and a click far to the
    // right of a short "Check for updates" acted on it.
    QVERIFY(line->property("contentWidth").toReal() < line->width() - 8);
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier,
                      line->mapToScene(QPointF(line->width() - 4, line->height() / 2)).toPoint());
    QCOMPARE(m_backend.updateChecks, 0);

    click();
    QCOMPARE(m_backend.updateChecks, 1);
    m_backend.setUpdate(QStringLiteral("available"), QStringLiteral("Version 9.9.9 is available"));
    click();
    QCOMPARE(m_backend.updateChecks, 1);
    QCOMPARE(m_backend.updateOffersTaken, 1);
    m_backend.setUpdate(QStringLiteral("downloading"), QStringLiteral("Downloading… 45%"));
    click();
    QCOMPARE(m_backend.updateChecks, 1);
    QCOMPARE(m_backend.updateOffersTaken, 1);
    // Downloaded: the installer or its folder has been opened, and neither the
    // line nor an arrow beside it has anything left to offer. The arrow was there,
    // and both opened the release web page.
    m_backend.setUpdate(QStringLiteral("ready"),
                        QStringLiteral("Update downloaded — install it from the disk image that opened"));
    click();
    QCOMPARE(m_backend.updateChecks, 1);
    QCOMPARE(m_backend.updateOffersTaken, 1);
    QVERIFY(!root->findChild<QQuickItem *>(QStringLiteral("updateIcon"))->isVisible());

    // Long reasons wrap rather than lose their end.
    m_backend.setUpdate(QStringLiteral("error"),
                        QStringLiteral("Update downloaded. Finish installing it from the file manager."));
    QTRY_VERIFY(line->property("lineCount").toInt() > 1);
    QVERIFY(!line->property("truncated").toBool());
    delete root;
}

// Restore defaults replaces the whole list with no undo, a few pixels from a
// Clear all that asks first. It asks too now.
void TestQmlUi::restoringDefaultRoutesAsksFirst()
{
    QObject *root = loadPage("pages/SettingsPage.qml");
    QVERIFY(root);
    QQuickWindow window;
    QVERIFY(showInWindow(root, window, 400, 1400));
    auto *restore = root->findChild<QQuickItem *>(QStringLiteral("restoreRoutes"));
    QVERIFY(restore);
    m_shell.lastConfirm.clear();
    const int before = m_backend.routeRestores;
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, centreOf(restore));
    QCOMPARE(m_backend.routeRestores, before);
    QVERIFY2(!m_shell.lastConfirm.isEmpty(), "Restore defaults asks before replacing the list");
    delete root;
}

void TestQmlUi::privacySwitchesWorkIndependently()
{
    QTranslator russian;
    QVERIFY(russian.load(QStringLiteral(":/i18n/freetunnel_ru.qm")));
    QCoreApplication::installTranslator(&russian);
    const auto restore = qScopeGuard([&] {
        QCoreApplication::removeTranslator(&russian);
        m_engine.retranslate();
        m_backend.setDnsThroughVpn(false);
        m_backend.setStunThroughVpn(false);
    });
    m_engine.retranslate();
    std::unique_ptr<QObject> root(loadPage("pages/SettingsPage.qml"));
    QQuickWindow window;
    window.setColor(m_theme.property("bg").value<QColor>());
    auto *page = showInWindow(root.get(), window, 405, 990);
    QVERIFY(page);
    auto *dns = namedIn(page, QStringLiteral("dnsThroughVpnToggle"));
    auto *stun = namedIn(page, QStringLiteral("stunThroughVpnToggle"));
    QVERIFY(dns && stun);
    QVERIFY(!dns->property("checked").toBool() && !stun->property("checked").toBool());
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, centreOf(stun));
    QTRY_VERIFY(m_backend.stunThroughVpn());
    QVERIFY(!m_backend.dnsThroughVpn());
    const QString preview = qEnvironmentVariable("FT_UI_SCREENSHOT_DIR");
    if (!preview.isEmpty()) {
        auto *section = textIn(page, QStringLiteral("Безопасность"));
        auto *next = textIn(page, QStringLiteral("Исключённые маршруты"));
        QVERIFY(section && next);
        QTest::qWait(250);
        const auto image = window.grabWindow();
        const qreal scale = image.devicePixelRatio();
        const int top = int((sceneRect(section).top() - 3) * scale);
        const int bottom = int(sceneRect(next).top() * scale);
        QVERIFY(bottom > top && top >= 0);
        QVERIFY(image.copy(0, top, image.width(), bottom - top)
                        .save(QDir(preview).filePath(QStringLiteral("freetunnel-call-settings-ru.png"))));
    }
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, centreOf(dns));
    QTRY_VERIFY(m_backend.dnsThroughVpn());
    QVERIFY(m_backend.stunThroughVpn());
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, centreOf(stun));
    QTRY_VERIFY(!m_backend.stunThroughVpn());
    QVERIFY(m_backend.dnsThroughVpn());
}

// The switch that lets a VPN config decide which ports get through the kill
// switch. Bound both ways to its setting, standing down with the kill switch off,
// and shown only on Windows, the one platform whose core has such ports.
void TestQmlUi::theKillSwitchPortsSwitchIsBoundToItsSetting()
{
    m_backend.setKillSwitch(true);
    const auto restore = qScopeGuard([this] {
        m_backend.setKillSwitch(false);
        m_backend.setKillSwitchPortsFromConfig(false);
    });
    QObject *root = loadPage("pages/SettingsPage.qml");
    QVERIFY(root);
    QQuickWindow window;
    QVERIFY(showInWindow(root, window, 400, 1400));
    auto *row = root->findChild<QQuickItem *>(QStringLiteral("killSwitchPortsRow"));
    auto *toggle = root->findChild<QQuickItem *>(QStringLiteral("killSwitchPortsToggle"));
    QVERIFY(row && toggle);
#ifdef Q_OS_WIN
    QVERIFY(row->isVisible());
#else
    QVERIFY2(!row->isVisible(), "a switch for ports only the Windows kill switch has");
#endif

    QCOMPARE(toggle->property("checked").toBool(), false);
    m_backend.setKillSwitchPortsFromConfig(true);
    QCOMPARE(toggle->property("checked").toBool(), true);
    m_backend.setKillSwitchPortsFromConfig(false);
    QCOMPARE(toggle->property("checked").toBool(), false);

#ifdef Q_OS_WIN
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, centreOf(toggle));
#else
    // Hidden here, so there is nothing to click; this is what a click emits.
    QVERIFY(QMetaObject::invokeMethod(toggle, "toggled", Q_ARG(bool, true)));
#endif
    QVERIFY2(m_backend.killSwitchPortsFromConfig(), "the switch never reached the setting");

    m_backend.setKillSwitch(false);
    QVERIFY2(!row->isEnabled(), "with the kill switch off there is nothing for it to open");
#ifdef Q_OS_WIN
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, centreOf(toggle));
    QVERIFY(m_backend.killSwitchPortsFromConfig());
#endif
    delete root;
}

// The switch that makes the ✕ hide the window to the tray rather than minimise it
// to the taskbar. Bound both ways to its setting, and shown only on Windows, the
// one platform whose ✕ the switch changes.
void TestQmlUi::theMinimizeToTraySwitchIsBoundToItsSetting()
{
    const auto restore = qScopeGuard([this] { m_backend.setMinimizeToTray(false); });
    QObject *root = loadPage("pages/SettingsPage.qml");
    QVERIFY(root);
    QQuickWindow window;
    QVERIFY(showInWindow(root, window, 400, 1400));
    auto *row = root->findChild<QQuickItem *>(QStringLiteral("minimizeToTrayRow"));
    auto *separator = root->findChild<QQuickItem *>(QStringLiteral("minimizeToTraySep"));
    auto *toggle = root->findChild<QQuickItem *>(QStringLiteral("minimizeToTrayToggle"));
    QVERIFY(row && separator && toggle);
#ifdef Q_OS_WIN
    QVERIFY(row->isVisible() && separator->isVisible());
#else
    QVERIFY2(!row->isVisible() && !separator->isVisible(),
             "a switch and separator for the Windows close path alone");
#endif

    QCOMPARE(toggle->property("checked").toBool(), false);
    m_backend.setMinimizeToTray(true);
    QCOMPARE(toggle->property("checked").toBool(), true);
    m_backend.setMinimizeToTray(false);
    QCOMPARE(toggle->property("checked").toBool(), false);

#ifdef Q_OS_WIN
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, centreOf(toggle));
    QVERIFY2(m_backend.minimizeToTray(), "the switch never reached the setting");
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, centreOf(toggle));
    QVERIFY(!m_backend.minimizeToTray());
#else
    // A hidden control cannot be clicked; leave the setting untouched here.
    QVERIFY(!m_backend.minimizeToTray());
#endif
    delete root;
}

void TestQmlUi::anEmptyThroughVpnProfileShowsTheRuleControlsWithoutABanner()
{
    const auto previousMode = m_backend.vpnMode();
    const auto previousDomains = m_backend.domains();
    const auto previousSplit = m_backend.splitEnabled();
    const auto restore = qScopeGuard([this, previousMode, previousDomains, previousSplit] {
        m_backend.setDomains(previousDomains);
        m_backend.setVpnMode(previousMode);
        m_backend.setSplitEnabled(previousSplit);
    });
    m_backend.setSplitEnabled(true);
    m_backend.setVpnMode(QStringLiteral("selective"));
    m_backend.setDomains({});
    std::unique_ptr<QObject> page(loadPage("pages/SplitPage.qml"));
    QVERIFY(page);
    QVERIFY(everyText(page.get()).contains(QStringLiteral("Rules — via VPN")));
    QVERIFY(!page->findChild<QObject *>(QStringLiteral("throughVpnNotice")));
}

// The built-in profile is stored under the key "Default", and was shown as that
// key in the Russian UI.
void TestQmlUi::theBuiltInProfileIsShownInTheUsersLanguage()
{
    QTranslator russian;
    QVERIFY(russian.load(QStringLiteral(":/i18n/freetunnel_ru.qm")));
    QCoreApplication::installTranslator(&russian);
    const auto restore = qScopeGuard([this, &russian] {
        QCoreApplication::removeTranslator(&russian);
        m_engine.retranslate();
    });
    m_engine.retranslate();
    QObject *root = loadPage("pages/SplitPage.qml");
    QVERIFY(root);
    const QStringList texts = everyText(root);
    QVERIFY2(texts.contains(QStringLiteral("По умолчанию")), qPrintable(texts.join(QLatin1String(" | "))));
    QVERIFY(!texts.contains(QStringLiteral("Default")));
    delete root;
}

// White on the dark theme's light-grey accent read at about 2:1, and the
// editor's Save looked disabled next to Cancel.
void TestQmlUi::textOnTheAccentIsReadableInTheDarkTheme()
{
    QObject *root = loadPage("CreateConfigOverlay.qml");
    QVERIFY(root);
    QObject *save = root->findChild<QObject *>(QStringLiteral("saveLabel"));
    QVERIFY(save);
    const QColor label = save->property("color").value<QColor>();
    const QColor fill = m_theme.property("accent").value<QColor>();
    QVERIFY2(contrast(label, fill) >= 4.5,
             qPrintable(QStringLiteral("contrast %1:1").arg(contrast(label, fill), 0, 'f', 1)));
    delete root;
}

void TestQmlUi::headingLinksStayOnANarrowPage_data()
{
    QTest::addColumn<QString>("page");
    QTest::newRow("Settings") << QStringLiteral("pages/SettingsPage.qml");
    QTest::newRow("Split") << QStringLiteral("pages/SplitPage.qml");
}

// A link beside a section heading that did not fill kept its full width however
// little room there was, and ran off the page: with the fonts the Windows tests
// then got (none, so a box as wide as the font size for every letter), «Restore
// defaults» sat past the right edge of a 400 px window.
void TestQmlUi::headingLinksStayOnANarrowPage()
{
    QFETCH(QString, page);
    LongerWords longLinks({"Restore defaults", "Clear all", "Recommended for Russia", "Choose…"},
                          QStringLiteral(" in a much longer language, too long for any window to hold"));
    QCoreApplication::installTranslator(&longLinks);
    m_engine.retranslate();
    const auto restore = qScopeGuard([this, &longLinks] {
        QCoreApplication::removeTranslator(&longLinks);
        m_engine.retranslate();
    });
    m_backend.setDomains({QStringLiteral("example.com")}); // so both rules links show
    const auto domains = qScopeGuard([this] { m_backend.setDomains({}); });

    QObject *root = loadPage(page.toUtf8().constData());
    QVERIFY(root);
    QQuickWindow window;
    auto *item = showInWindow(root, window, 400, 1400);
    QVERIFY(item);
    QStringList out;
    int links = 0;
    const auto texts = root->findChildren<QQuickItem *>();
    for (QQuickItem *text : texts) {
        if (!text->inherits("QQuickText") || !text->isVisible()
            || !text->property("text").toString().endsWith(QLatin1String("any window to hold")))
            continue;
        ++links;
        const qreal right = text->mapToItem(item, QPointF(text->width(), 0)).x();
        if (right > item->width() + 0.5)
            out << QStringLiteral("%1 (to %2)").arg(text->property("text").toString()).arg(right);
    }
    QVERIFY2(links >= 2, "the links were not found");
    QVERIFY2(out.isEmpty(), qPrintable(QStringLiteral("past the edge: ") + out.join(QStringLiteral(" | "))));
    delete root;
}

void TestQmlUi::russianFitsAtTheDefaultWidth_data()
{
    QTest::addColumn<QString>("page");
    QTest::addColumn<QString>("font");
    const QList<QPair<QString, QString>> pages{
            {QStringLiteral("Settings"), QStringLiteral("pages/SettingsPage.qml")},
            {QStringLiteral("Split"), QStringLiteral("pages/SplitPage.qml")},
            {QStringLiteral("Logs"), QStringLiteral("pages/LogsPage.qml")},
            {QStringLiteral("Configs"), QStringLiteral("pages/ConfigsPage.qml")},
            {QStringLiteral("config editor"), QStringLiteral("CreateConfigOverlay.qml")}};
    for (const QString &font : {QStringLiteral("Inter"), QStringLiteral("DejaVu Sans")}) {
        for (const auto &[name, page] : pages)
            QTest::newRow(qPrintable(name + QStringLiteral(", ") + font)) << page << font;
    }
}

// Russian runs longer than English, and at the default 400 px window labels,
// links and input hints were cut, among them the "then Enter" that is the only
// hint that Enter adds a rule. Measured with Inter, the font the app ships and
// so the one that always runs, and with DejaVu Sans where it is installed: the
// widest of the usual Linux fonts and the one this was found with, which is
// wider than Inter and so the stricter of the two.
void TestQmlUi::russianFitsAtTheDefaultWidth()
{
    QFETCH(QString, page);
    QFETCH(QString, font);
    const bool inter = font == QLatin1String("Inter");
    if (!inter && !QFontDatabase::families().contains(font))
        QSKIP("this font is not installed");
    const QFont savedFont = QGuiApplication::font();
    QTranslator russian;
    QVERIFY(russian.load(QStringLiteral(":/i18n/freetunnel_ru.qm")));
    QCoreApplication::installTranslator(&russian);
    if (inter)
        QVERIFY(freetunnel::useInterFont()); // the app font, whatever an earlier test left
    else
        QGuiApplication::setFont(QFont(font));
    m_engine.retranslate();
    const auto restore = qScopeGuard([this, &russian, savedFont] {
        QCoreApplication::removeTranslator(&russian);
        QGuiApplication::setFont(savedFont);
        m_engine.retranslate();
    });

    QObject *root = loadPage(page.toUtf8().constData());
    QVERIFY(root);
    QQuickWindow window;
    QVERIFY(showInWindow(root, window, 400, 1400));
    QStringList cut;
    const auto texts = root->findChildren<QQuickItem *>();
    for (QQuickItem *item : texts) {
        if (!item->inherits("QQuickText") || !item->isVisible())
            continue;
        // A path elided in the middle is shortened on purpose, whatever the language.
        if (item->property("elide").toInt() == Qt::ElideMiddle)
            continue;
        if (item->property("truncated").toBool())
            cut << item->property("text").toString();
    }
    QVERIFY2(cut.isEmpty(), qPrintable(QStringLiteral("cut: ") + cut.join(QStringLiteral(" | "))));
    delete root;
}

namespace {

// A property's values over a stretch of time, for telling a moving thing from a
// still one.
QList<qreal> sampled(const std::function<qreal()> &valueNow, int forMs, int everyMs = 40)
{
    QList<qreal> out;
    QElapsedTimer clock;
    clock.start();
    while (clock.elapsed() < forMs) {
        QTest::qWait(everyMs);
        out << valueNow();
    }
    return out;
}

bool strays(const QList<qreal> &values, qreal from, qreal by)
{
    return std::any_of(values.cbegin(), values.cend(), [from, by](qreal v) { return std::abs(v - from) >= by; });
}

// The visible item under `item` with this objectName: rows of a list each have
// one, and only the one on screen is the one that counts.
QQuickItem *visibleNamedIn(QQuickItem *item, const QString &objectName)
{
    const QList<QQuickItem *> all = itemsIn(item);
    for (QQuickItem *candidate : all) {
        if (candidate->objectName() == objectName && candidate->isVisible())
            return candidate;
    }
    return nullptr;
}

QQuickWindow *exposed(QObject *root)
{
    auto *window = qobject_cast<QQuickWindow *>(root);
    if (!window)
        return nullptr;
    window->show();
    return QTest::qWaitForWindowExposed(window) ? window : nullptr;
}

// Long enough for any hover animation in the app (120–140 ms) to have finished.
constexpr int kHoverSettles = 300;

} // namespace

// The update arrow is the offer. ↓ downloads, and under the pointer it bends round
// into ↻, the arrow of the work a click starts; with the pointer gone and no click
// it is ↓ again. ↻ on its own offers to try again, and leans the way it goes; ↗
// opens the page of a release with nothing for this platform. The arrow used to
// turn -30° under the pointer, which tipped ↓ onto its side and ↻ against itself.
void TestQmlUi::theUpdateArrowBendsUnderThePointerAndBack()
{
    const auto restore = qScopeGuard([this] {
        m_backend.updateErrorOpensPage = false;
        m_backend.setUpdate(QString(), QString());
    });
    QObject *root = loadPage("pages/SettingsPage.qml");
    QVERIFY(root);
    QQuickWindow window;
    QVERIFY(showInWindow(root, window, 400, 1400));
    auto *icon = root->findChild<QQuickItem *>(QStringLiteral("updateIcon"));
    auto *arrow = root->findChild<QQuickItem *>(QStringLiteral("updateArrow"));
    QVERIFY(icon && arrow);
    const QPoint away(10, 10);

    // Appearing, it is ↓ at once, whether it appears after nothing or after a
    // check: animated from the shape a hidden arrow was left in, it swung in.
    QTest::qWait(50);
    m_backend.setUpdate(QStringLiteral("available"), QStringLiteral("Version 9.9.9 is available"));
    QCOMPARE(icon->property("offer").toString(), QStringLiteral("download"));
    QCOMPARE(arrow->property("bend").toReal(), 0.0);
    m_backend.setUpdate(QStringLiteral("checking"), QStringLiteral("Checking…"));
    QTest::qWait(50);
    m_backend.setUpdate(QStringLiteral("available"), QStringLiteral("Version 9.9.9 is available"));
    QCOMPARE(arrow->property("bend").toReal(), 0.0);
    QVERIFY2(pointAtUntil(window, icon, [arrow] { return arrow->property("bend").toReal() == 1.0; }), "the arrow did not bend under the pointer");
    QTest::mouseMove(&window, away);
    QTRY_COMPARE(arrow->property("bend").toReal(), 0.0);

    m_backend.setUpdate(QStringLiteral("error"), QStringLiteral("Download failed: timed out"));
    QCOMPARE(icon->property("offer").toString(), QStringLiteral("retry"));
    QTRY_COMPARE(arrow->property("bend").toReal(), 1.0);
    QCOMPARE(arrow->property("turn").toReal(), 0.0);
    QVERIFY2(pointAtUntil(window, icon, [arrow] { return arrow->property("turn").toReal() > 10; }),
             "retry did not lean clockwise under the pointer");
    QTest::mouseMove(&window, away);

    m_backend.updateErrorOpensPage = true;
    m_backend.setUpdate(QStringLiteral("error"), QStringLiteral("No installer asset found for this platform"));
    QCOMPARE(icon->property("offer").toString(), QStringLiteral("page"));
    QVERIFY(!arrow->isVisible());
    QVERIFY(textIn(icon, QStringLiteral("↗")));
    delete root;
}

// The arrow's shape itself: straight down at rest, and at full bend most of a
// circle traced clockwise about the point it spins around, its head at the end.
void TestQmlUi::theUpdateArrowBendsFromDownIntoAClockwiseCircle()
{
    QObject *root = loadPage("components/UpdateArrow.qml");
    QVERIFY(root);
    struct Shape {
        QList<QPointF> shaft, head;
        QPointF pivot;
    };
    const auto shapeAt = [root](qreal bend) {
        root->setProperty("bend", bend);
        const QString json = evaluateIn(root, QStringLiteral(
                "JSON.stringify({ strokes: geometry.strokes.map(l => l.map(p => [p.x, p.y])),"
                "                 pivot: [geometry.pivot.x, geometry.pivot.y] })")).toString();
        const QJsonObject g = QJsonDocument::fromJson(json.toUtf8()).object();
        const auto points = [](const QJsonValue &line) {
            QList<QPointF> out;
            for (const QJsonValue &p : line.toArray())
                out << QPointF(p.toArray().at(0).toDouble(), p.toArray().at(1).toDouble());
            return out;
        };
        const QJsonArray strokes = g.value(QStringLiteral("strokes")).toArray();
        const QJsonArray pivot = g.value(QStringLiteral("pivot")).toArray();
        return Shape{points(strokes.at(0)), points(strokes.at(1)),
                     QPointF(pivot.at(0).toDouble(), pivot.at(1).toDouble())};
    };

    // ↓: one upright line going down, the head at its foot with both barbs above.
    Shape down = shapeAt(0);
    QVERIFY(down.shaft.size() > 2 && down.head.size() == 3);
    for (const QPointF &p : std::as_const(down.shaft))
        QVERIFY(qAbs(p.x() - down.shaft.first().x()) < 0.01);
    QVERIFY(down.shaft.last().y() > down.shaft.first().y());
    QCOMPARE(down.head.at(1), down.shaft.last());
    QVERIFY(down.head.at(0).y() < down.head.at(1).y() && down.head.at(2).y() < down.head.at(1).y());

    // ↻: the shaft on one circle about the pivot, winding clockwise on screen (y
    // grows downward, so a clockwise turn is a positive angle) through most of it.
    Shape round = shapeAt(1);
    const qreal radius = QLineF(round.pivot, round.shaft.first()).length();
    QVERIFY(radius > 3);
    qreal turned = 0;
    for (qsizetype i = 0; i + 1 < round.shaft.size(); ++i) {
        const QPointF a = round.shaft.at(i) - round.pivot;
        const QPointF b = round.shaft.at(i + 1) - round.pivot;
        QVERIFY(qAbs(QLineF(round.pivot, round.shaft.at(i)).length() - radius) < 0.01);
        turned += std::atan2(a.x() * b.y() - a.y() * b.x(), a.x() * b.x() + a.y() * b.y());
    }
    QVERIFY2(turned > 4.5, qPrintable(QStringLiteral("turned %1 rad").arg(turned)));
    QCOMPARE(round.head.at(1), round.shaft.last());
    // Neither barb lies along the circle: laid on the tangent, the inner one did.
    for (int barb : {0, 2}) {
        const qreal off = QLineF(round.pivot, round.head.at(barb)).length() - radius;
        QVERIFY2(qAbs(off) >= 2.0, qPrintable(QStringLiteral("barb %1 is %2 px off the circle").arg(barb).arg(off)));
    }
    delete root;
}

// While the update comes down the ↻ turns: a still "…" beside a percentage looked
// the same whether it moved or had stalled. The pointer leaving does not
// straighten it then, since the work is under way, and when the work ends it
// comes round to rest rather than stopping at an angle. A check is not a
// download, and shows hopping dots rather than the arrow.
void TestQmlUi::theUpdateArrowTurnsWhileItWorks()
{
    const auto restore = qScopeGuard([this] { m_backend.setUpdate(QString(), QString()); });
    QObject *root = loadPage("pages/SettingsPage.qml");
    QVERIFY(root);
    QQuickWindow window;
    QVERIFY(showInWindow(root, window, 400, 1400));
    auto *icon = root->findChild<QQuickItem *>(QStringLiteral("updateIcon"));
    auto *arrow = root->findChild<QQuickItem *>(QStringLiteral("updateArrow"));
    auto *dots = root->findChild<QQuickItem *>(QStringLiteral("updateChecking"));
    QVERIFY(icon && arrow && dots);
    const auto angle = [arrow] { return arrow->property("spinAngle").toReal(); };

    m_backend.setUpdate(QStringLiteral("available"), QStringLiteral("Version 9.9.9 is available"));
    QVERIFY2(pointAtUntil(window, icon, [arrow] { return arrow->property("bend").toReal() == 1.0; }), "the arrow did not bend under the pointer");
    m_backend.setUpdate(QStringLiteral("downloading"), QStringLiteral("Downloading… 42%"));
    QCOMPARE(icon->property("offer").toString(), QStringLiteral("downloading"));
    QTest::mouseMove(&window, QPoint(10, 10));
    QVERIFY2(strays(sampled(angle, 900), 0.0, 30), "the arrow stood still while downloading");
    QCOMPARE(arrow->property("bend").toReal(), 1.0);
    QVERIFY(!dots->isVisible());
    m_backend.setUpdate(QStringLiteral("error"), QStringLiteral("Download failed"));
    QTRY_COMPARE(angle(), 0.0);

    m_backend.setUpdate(QStringLiteral("checking"), QStringLiteral("Checking…"));
    QCOMPARE(icon->property("offer").toString(), QStringLiteral("checking"));
    QVERIFY(dots->isVisible());
    QVERIFY(!arrow->isVisible());
    QQuickItem *dot = nullptr;
    const QList<QQuickItem *> inDots = dots->childItems();
    for (QQuickItem *child : inDots) {
        if (child->inherits("QQuickRectangle"))
            dot = child;
    }
    QVERIFY(dot);
    QVERIFY2(strays(sampled([dot] { return dot->y(); }, 1000), 0.0, 2), "the dots stood still while checking");
    delete root;
}

// The connecting pulse on the logo never moved: a Behavior on the property it
// shared with the press restarted on every frame of it and held the logo at size.
void TestQmlUi::theConnectingLogoPulses()
{
    const auto restore = qScopeGuard([this] { m_backend.setConnecting(false); });
    QObject *root = loadPage("pages/HomePage.qml");
    QVERIFY(root);
    QQuickWindow window;
    QVERIFY(showInWindow(root, window, 400, 460));
    auto *area = root->findChild<QQuickItem *>(QStringLiteral("connectionLogo"));
    QVERIFY(area);
    // The logo as drawn: whatever scales it, its box or the image itself.
    QQuickItem *box = area->parentItem();
    QQuickItem *image = nullptr;
    const QList<QQuickItem *> inBox = box->childItems();
    for (QQuickItem *child : inBox) {
        if (child->inherits("QQuickImage"))
            image = child;
    }
    QVERIFY(image);
    const auto drawn = [box, image] { return box->scale() * image->scale(); };

    m_backend.setConnecting(true);
    QVERIFY2(strays(sampled(drawn, 1000), 1.0, 0.01), "the logo held still while connecting");
    m_backend.setConnecting(false);
    QTRY_COMPARE(drawn(), 1.0);
    delete root;
}

// The logo's click area was the whole hero, wider than the logo and down over the
// session line: a click on the timer, or beside the logo, disconnected.
void TestQmlUi::onlyTheLogoConnects()
{
    const auto restore = qScopeGuard([this] { m_backend.setConnected(false); });
    m_backend.setConnected(true);
    QObject *root = loadPage("pages/HomePage.qml");
    QVERIFY(root);
    QQuickWindow window;
    auto *page = showInWindow(root, window, 400, 460);
    QVERIFY(page);
    auto *logo = root->findChild<QQuickItem *>(QStringLiteral("connectionLogo"));
    QQuickItem *timer = nullptr;
    QTRY_VERIFY((timer = textIn(page, m_backend.sessionTime())) != nullptr);
    QVERIFY(logo);
    const int toggles = m_backend.toggleCount();
    const int doubleClick = QGuiApplication::styleHints()->mouseDoubleClickInterval() + 50;

    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, centreOf(timer));
    QCOMPARE(m_backend.toggleCount(), toggles);
    QTest::qWait(doubleClick);
    const QRectF drawn = sceneRect(logo);
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier,
                      QPointF(drawn.left() - 20, drawn.center().y()).toPoint());
    QCOMPARE(m_backend.toggleCount(), toggles);
    QTest::qWait(doubleClick);
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, centreOf(logo));
    QCOMPARE(m_backend.toggleCount(), toggles + 1);
    delete root;
}

// With no configs the logo said "Select a config first", with none to select, and
// Home's + only switched pages: the add menu was a second click away on Configs.
void TestQmlUi::homeLeadsStraightToTheAddMenu()
{
    const QStringList saved = m_backend.configs();
    const auto restore = qScopeGuard([this, saved] {
        m_backend.setConfigs(saved);
        m_shell.setCurrentPage(0);
        m_shell.openAddMenu = false;
    });
    {
        m_backend.setConfigs({});
        QObject *root = loadPage("pages/HomePage.qml");
        QVERIFY(root);
        QQuickWindow window;
        QVERIFY(showInWindow(root, window, 400, 460));
        const int toggles = m_backend.toggleCount();
        QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier,
                          centreOf(root->findChild<QQuickItem *>(QStringLiteral("connectionLogo"))));
        QCOMPARE(m_backend.toggleCount(), toggles);
        QCOMPARE(m_shell.currentPage(), 1);
        QVERIFY(m_shell.openAddMenu);
        // And the "Add a config" under it.
        m_shell.setCurrentPage(0);
        m_shell.openAddMenu = false;
        auto *label = root->findChild<QQuickItem *>(QStringLiteral("activeConfigLabel"));
        QVERIFY(label);
        QCOMPARE(label->property("text").toString(), QStringLiteral("Add a config"));
        QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, centreOf(label));
        QCOMPARE(m_shell.currentPage(), 1);
        QVERIFY(m_shell.openAddMenu);
        delete root;
    }
    m_shell.setCurrentPage(0);
    m_shell.openAddMenu = false;
    m_backend.setConfigs(saved);
    {
        QObject *root = loadPage("pages/HomePage.qml");
        QVERIFY(root);
        QQuickWindow window;
        QVERIFY(showInWindow(root, window, 400, 460));
        auto *plus = root->findChild<QQuickItem *>(QStringLiteral("addConfigButton"));
        QVERIFY(plus);
        QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, centreOf(plus));
        QCOMPARE(m_shell.currentPage(), 1);
        QVERIFY(m_shell.openAddMenu);
        delete root;
    }
    // Configs opens with the menu once, and clears the request.
    QObject *first = loadPage("pages/ConfigsPage.qml");
    QVERIFY(first);
    QVERIFY(first->findChild<QObject *>(QStringLiteral("importMenu"))->property("open").toBool());
    QVERIFY(!m_shell.openAddMenu);
    delete first;
    QObject *again = loadPage("pages/ConfigsPage.qml");
    QVERIFY(again);
    QVERIFY(!again->findChild<QObject *>(QStringLiteral("importMenu"))->property("open").toBool());
    delete again;
}

// A popup's click-away area and a dialog's dim let hover through: what they
// covered lit up under the pointer, though a click there only closed them.
void TestQmlUi::whatAPopupCoversDoesNotLightUp()
{
    {
        QObject *root = loadPage("pages/HomePage.qml");
        QVERIFY(root);
        QQuickWindow window;
        QVERIFY(showInWindow(root, window, 400, 460));
        auto *label = root->findChild<QQuickItem *>(QStringLiteral("activeConfigLabel"));
        auto *plus = root->findChild<QQuickItem *>(QStringLiteral("addConfigButton"));
        QVERIFY(label && plus);
        QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, centreOf(label));
        QVERIFY(root->findChild<QObject *>(QStringLiteral("configPicker"))->property("open").toBool());
        QTest::mouseMove(&window, centreOf(plus));
        QTest::qWait(50);
        QVERIFY2(!plus->property("containsMouse").toBool(), "Home's + lit up under the picker's backdrop");
        delete root;
    }
    {
        QObject *root = loadPage("pages/ConfigsPage.qml");
        QVERIFY(root);
        QQuickWindow window;
        QVERIFY(showInWindow(root, window, 400, 460));
        root->findChild<QObject *>(QStringLiteral("importMenu"))->setProperty("open", true);
        auto *ping = root->findChild<QQuickItem *>(QStringLiteral("pingButton"));
        QVERIFY(ping);
        QTest::mouseMove(&window, centreOf(ping));
        QTest::qWait(50);
        QVERIFY2(!ping->property("containsMouse").toBool(), "the ping button lit up under the add menu's backdrop");
        delete root;
    }
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = exposed(root);
    QVERIFY(window);
    auto *nav = root->findChild<QQuickItem *>(QStringLiteral("navRow"));
    QVERIFY(nav);
    QQuickItem *tile = nullptr;
    const QList<QQuickItem *> tiles = nav->childItems();
    for (QQuickItem *child : tiles) {
        if (child->property("index").toInt() == 2)
            tile = child;
    }
    QVERIFY(tile);
    const auto hoverTile = [&] {
        QTest::mouseMove(window, QPoint(window->width() / 2, window->height() - 10));
        QTest::qWait(kHoverSettles);
        QTest::mouseMove(window, centreOf(tile));
        QTest::qWait(kHoverSettles);
        return tile->scale();
    };
    evaluateIn(root, QStringLiteral("showConfirm('Delete this?', 'Delete', null)"));
    QCOMPARE(hoverTile(), 1.0);
    evaluateIn(root, QStringLiteral("winConfirm.visible = false"));
    evaluateIn(root, QStringLiteral("showSelect(pageLoader, [{v: 'a', t: 'A'}], 'a', null)"));
    QCOMPARE(hoverTile(), 1.0);
    evaluateIn(root, QStringLiteral("selectPopup.open = false"));
    // The config editor's dim, and the app picker's.
    for (const QString &overlay : {QStringLiteral("create"), QStringLiteral("apps")}) {
        root->setProperty("overlay", overlay);
        QCOMPARE(hoverTile(), 1.0);
        root->setProperty("overlay", QString());
    }
    delete root;
}

// The window's select popup vanished the moment it closed, while it fades in and
// the other popups fade out. While it fades, what is under it takes clicks again.
void TestQmlUi::theSelectPopupFadesOutAndLetsGo()
{
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = exposed(root);
    QVERIFY(window);
    auto *layer = root->findChild<QQuickItem *>(QStringLiteral("overlayLayer"));
    auto *nav = root->findChild<QQuickItem *>(QStringLiteral("navRow"));
    QVERIFY(layer && nav);
    QQuickItem *split = nullptr;
    const QList<QQuickItem *> tiles = nav->childItems();
    for (QQuickItem *child : tiles) {
        if (child->property("index").toInt() == 2)
            split = child;
    }
    QVERIFY(split);
    evaluateIn(root, QStringLiteral("showSelect(pageLoader, [{v: 'a', t: 'A'}], 'a', null)"));
    QTRY_VERIFY(evaluateIn(root, QStringLiteral("selectPopup.opacity")).toReal() > 0.99);

    evaluateIn(root, QStringLiteral("selectPopup.open = false"));
    QVERIFY2(layer->isVisible(), "the popup vanished instead of fading");
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, centreOf(split));
    QCOMPARE(root->property("currentPage").toInt(), 2);
    QTRY_VERIFY(!layer->isVisible());
    delete root;
}

// While connecting, the first tray item read "Connecting…" like a status line,
// and choosing it cancelled the connection; while disconnecting it did nothing.
void TestQmlUi::theTrayConnectItemSaysWhatItDoes()
{
    const auto restore = qScopeGuard([this] {
        m_backend.setConnecting(false);
        m_backend.setDisconnecting(false);
    });
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    QObject *item = root->findChild<QObject *>(QStringLiteral("trayToggle"));
    QVERIFY(item);
    m_backend.setConnecting(true);
    QCOMPARE(item->property("text").toString(), QStringLiteral("Cancel connecting"));
    QVERIFY(item->property("enabled").toBool());
    m_backend.setConnecting(false);
    m_backend.setDisconnecting(true);
    QCOMPARE(item->property("text").toString(), QStringLiteral("Disconnecting…"));
    QVERIFY(!item->property("enabled").toBool());
    // The ticked config toggles too, and did nothing then but flick its tick.
    QObject *ticked = nullptr;
    const auto all = root->findChildren<QObject *>();
    for (QObject *o : all) {
        if (o->property("checkable").toBool() && o->property("checked").toBool())
            ticked = o;
    }
    QVERIFY(ticked);
    QVERIFY(!ticked->property("enabled").toBool());
    m_backend.setDisconnecting(false);
    QVERIFY(ticked->property("enabled").toBool());
    delete root;
}

// A change of language says the update line again, and each time it did, the
// window announced the update again.
void TestQmlUi::anUpdateIsAnnouncedOnce()
{
    const auto restore = qScopeGuard([this] { m_backend.setUpdate(QString(), QString()); });
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    QVERIFY(exposed(root));
    auto *toast = root->findChild<QQuickItem *>(QStringLiteral("toast"));
    QVERIFY(toast);
    m_backend.setUpdate(QStringLiteral("available"), QStringLiteral("Version 9.9.9 is available"));
    QTRY_VERIFY(toast->opacity() > 0.5);
    toast->setProperty("opacity", 0.0); // read, and gone
    QTest::qWait(kHoverSettles);
    m_backend.setUpdate(QStringLiteral("available"), QStringLiteral("Доступна версия 9.9.9"));
    QTest::qWait(kHoverSettles);
    QCOMPARE(toast->opacity(), 0.0);
    delete root;
}

// Connecting, or switching to another config, the list showed nothing about it:
// the "connected" badge went away until the tunnel was up.
void TestQmlUi::theConfigListSaysWhenItIsConnecting()
{
    const auto restore = qScopeGuard([this] {
        m_backend.setConnecting(false);
        m_backend.setConnected(false);
    });
    QObject *root = loadPage("pages/ConfigsPage.qml");
    QVERIFY(root);
    QQuickWindow window;
    auto *page = showInWindow(root, window, 400, 460);
    QVERIFY(page);
    m_backend.setConnecting(true);
    QQuickItem *badge = nullptr;
    QTRY_VERIFY((badge = visibleNamedIn(page, QStringLiteral("connectionBadge"))) != nullptr);
    QVERIFY(textIn(badge, QStringLiteral("connecting…")));
    m_backend.setConnecting(false);
    m_backend.setConnected(true);
    QVERIFY(badge->isVisible());
    QVERIFY(textIn(badge, QStringLiteral("connected")));
    delete root;
}

// The theme's colour for text on the accent was called onAccent, which beside a
// property called accent QML takes for the handler of accent's change signal: it
// stayed black, and in the light theme the Save label and the chosen profile were
// black on dark grey. In the light theme, too, hover went from surface to border,
// three levels apart, and chips, hotkey fields and Cancel showed nothing.
void TestQmlUi::theWindowThemeWorksInBothModes()
{
    const QString saved = m_backend.themeMode();
    const auto restore = qScopeGuard([this, saved] { m_backend.setThemeMode(saved); });
    for (const QString &mode : {QStringLiteral("light"), QStringLiteral("dark")}) {
        m_backend.setThemeMode(mode);
        QObject *root = createMainWindow(m_engine);
        QVERIFY(root);
        const auto colour = [root](const char *name) {
            return evaluateIn(root, QStringLiteral("theme.") + QLatin1String(name)).value<QColor>();
        };
        const double onAccent = contrast(colour("accentText"), colour("accent"));
        QVERIFY2(onAccent >= 4.5, qPrintable(QStringLiteral("%1: text on the accent at %2:1").arg(mode).arg(onAccent, 0, 'f', 1)));
        const int hover = std::abs(qGray(colour("surfaceHover").rgb()) - qGray(colour("surface").rgb()));
        QVERIFY2(hover >= 8, qPrintable(QStringLiteral("%1: hover %2 levels from rest").arg(mode).arg(hover)));
        delete root;
    }
}

// The same trap anywhere else: no property may be named like a signal handler.
void TestQmlUi::noPropertyIsNamedLikeASignalHandler()
{
    static const QRegularExpression handlerLike(QStringLiteral("\\bproperty\\s+\\w+\\s+(on[A-Z]\\w*)"));
    QStringList found;
    QDirIterator it(QStringLiteral(":/"), {QStringLiteral("*.qml")}, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QString source = QString::fromUtf8(file.readAll());
        auto matches = handlerLike.globalMatch(source);
        while (matches.hasNext())
            found << path + QLatin1Char(' ') + matches.next().captured(1);
    }
    QVERIFY2(found.isEmpty(), qPrintable(found.join(QStringLiteral(", "))));
}

// Capturing, the field's fill eased into a translucent colour, and a colour
// animation eases RGB and alpha apart: it blinked instead of fading.
void TestQmlUi::theHotkeyFieldFillStaysOpaque()
{
    QObject *root = loadPage("components/HotkeyField.qml");
    QVERIFY(root);
    auto *fill = root->findChild<QQuickItem *>(QStringLiteral("hotkeyFill"));
    QVERIFY(fill);
    root->setProperty("capturing", true);
    QTest::qWait(kHoverSettles);
    QCOMPARE(fill->property("color").value<QColor>().alpha(), 255);
    root->setProperty("capturing", false);
    delete root;
}

// Every text link underlines under the pointer; the two in the footer only
// changed colour.
void TestQmlUi::footerLinksUnderlineLikeTheOthers()
{
    QObject *root = loadPage("pages/SettingsPage.qml");
    QVERIFY(root);
    QQuickWindow window;
    auto *page = showInWindow(root, window, 400, 1400);
    QVERIFY(page);
    int checked = 0;
    for (const QString &label : {QStringLiteral("FreeTunnel ") + m_backend.appVersion(),
                                 QStringLiteral("TrustTunnel core ") + m_backend.coreVersion()}) {
        QQuickItem *link = textIn(page, label);
        QVERIFY2(link, qPrintable(label));
        // The footer is clipped where the page is too narrow for it, as it was with
        // the fonts the Windows tests used to get, and a link past the edge cannot
        // be pointed at.
        if (sceneRect(link).right() > page->width())
            continue;
        QTest::mouseMove(&window, centreOf(link));
        QTRY_VERIFY2(link->property("font").value<QFont>().underline(), qPrintable(label));
        ++checked;
    }
    QVERIFY(checked > 0);
    delete root;
}

// The editor's ← answered only over the glyph itself: 3 px to its left it did
// nothing, where the app picker's identical arrow takes 6 px around.
void TestQmlUi::theEditorsBackArrowTakesANearMiss()
{
    m_shell.setOverlay(QStringLiteral("create"));
    const auto restore = qScopeGuard([this] { m_shell.setOverlay(QString()); });
    QObject *root = loadPage("CreateConfigOverlay.qml");
    QVERIFY(root);
    QQuickWindow window;
    QVERIFY(showInWindow(root, window, 400, 700));
    auto *back = root->findChild<QQuickItem *>(QStringLiteral("editorBack"));
    QVERIFY(back);
    QQuickItem *glyph = back->parentItem();
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier,
                      glyph->mapToScene(QPointF(-4, glyph->height() / 2)).toPoint());
    QCOMPARE(m_shell.overlay(), QString());
    delete root;
}

// The editor of a config whose password or auth key the credential store could not
// be asked for is not shown: a form made without the secret looks complete, and
// saving it writes the config over without it. The window says why, once, and goes
// back to the list. (The toast is the editor's alone: Backend::configFields() does
// not also report it, which test_backend_config checks.)
void TestQmlUi::theEditorClosesWithOneToastWhenASecretCannotBeRead()
{
    const auto restore = qScopeGuard([this] {
        m_backend.configSecretError.clear();
        m_shell.setEditIndex(-1);
        m_shell.setOverlay(QString());
    });
    const QString said = QStringLiteral("Could not read the auth key from the system's credential store.");
    m_backend.configSecretError = said;
    m_shell.toasts.clear();
    m_shell.setEditIndex(0);
    m_shell.setOverlay(QStringLiteral("create"));
    QObject *root = loadPage("CreateConfigOverlay.qml");
    QVERIFY(root);
    QTRY_COMPARE(m_shell.overlay(), QString());
    QCOMPARE(m_shell.editIndex(), -1);
    QCOMPARE(m_shell.toasts, QStringList{said});
    delete root;
}

// A Save with nothing changed wrote the config's file all the same, in the form
// the editor writes: the file's comments were gone and its keys in another order.
// With nothing to save, Save now closes the editor, as Cancel does.
void TestQmlUi::anUnchangedEditClosesWithoutSaving()
{
    const auto restore = qScopeGuard([this] {
        m_shell.setEditIndex(-1);
        m_shell.setOverlay(QString());
    });
    const int saves = m_backend.createConfigCalls;
    // Opens the editor on the first config (or a new one), lets `change` edit it,
    // and presses Save.
    const auto saveAfter = [this](int editIndex, const QString &change) {
        m_shell.setEditIndex(editIndex);
        m_shell.setOverlay(QStringLiteral("create"));
        QObject *root = loadPage("CreateConfigOverlay.qml");
        QVERIFY(root);
        QQuickWindow window;
        QQuickItem *page = showInWindow(root, window, 400, 700);
        QVERIFY(page);
        if (!change.isEmpty())
            evaluateIn(root, change);
        evaluateIn(root, QStringLiteral("formFlick.contentY = Math.max(0, formFlick.contentHeight - formFlick.height)"));
        QQuickItem *save = namedIn(page, QStringLiteral("saveButton"));
        QVERIFY(save);
        QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, centreOf(save));
        delete root;
    };

    saveAfter(0, QString());
    QCOMPARE(m_backend.createConfigCalls, saves);
    QCOMPARE(m_shell.overlay(), QString());
    QCOMPARE(m_shell.editIndex(), -1);

    // Changed, it is saved.
    saveAfter(0, QStringLiteral("fName.text = fName.text + ' 2'"));
    QCOMPARE(m_backend.createConfigCalls, saves + 1);
    QCOMPARE(m_backend.lastCreateConfig.value(QStringLiteral("name")).toString(),
             m_backend.configs().value(0) + QStringLiteral(" 2"));
    // And a new config is always taken to the backend, which says what is missing.
    saveAfter(-1, QString());
    QCOMPARE(m_backend.createConfigCalls, saves + 2);
}

// The client random auth key (TrustTunnel 1.3) is a secret like the password, so
// the field masks it, says where it is kept, and warns that the client random
// beside it is not used while it is set (the core takes the key first). It is
// opened with the config's key and saved with the form.
void TestQmlUi::theEditorHasAMaskedAuthKeyFieldThatSavesWithTheForm()
{
    const auto restore = qScopeGuard([this] {
        m_shell.setEditIndex(-1);
        m_shell.setOverlay(QString());
    });
    m_shell.setEditIndex(0);
    m_shell.setOverlay(QStringLiteral("create"));
    QObject *root = loadPage("CreateConfigOverlay.qml");
    QVERIFY(root);
    QQuickWindow window;
    QQuickItem *page = showInWindow(root, window, 400, 900);
    QVERIFY(page);

    QObject *field = namedIn(page, QStringLiteral("authKeyField"));
    QVERIFY2(field, "the editor has no auth key field");
    QObject *input = field->property("input").value<QObject *>();
    QVERIFY(input);
    QCOMPARE(input->property("text").toString(), QStringLiteral("aabbccdd")); // the config's own
    QCOMPARE(input->property("echoMode").toInt(), 2); // TextInput.Password: masked like the password
    QVERIFY(textIn(page, QStringLiteral("Auth key (hex)")));

    // Where it is kept, until it is set beside a client random.
    const QString kept = QStringLiteral("Kept in the system's credential store, like the password");
    const QString unused = QStringLiteral("Client random is not used while an auth key is set");
    evaluateIn(root, QStringLiteral("fRandom.text = ''"));
    QVERIFY(textIn(page, kept));
    QVERIFY(!textIn(page, unused));
    evaluateIn(root, QStringLiteral("fRandom.text = 'aabb'"));
    QVERIFY(textIn(page, unused));
    QVERIFY(!textIn(page, kept));
    evaluateIn(root, QStringLiteral("fAuthKey.text = ''"));
    QVERIFY(textIn(page, kept));
    QVERIFY(!textIn(page, unused));

    // And the form sends it: changed, so that Save has something to save.
    evaluateIn(root, QStringLiteral("fAuthKey.text = '11223344'"));
    evaluateIn(root, QStringLiteral("formFlick.contentY = Math.max(0, formFlick.contentHeight - formFlick.height)"));
    QQuickItem *save = namedIn(page, QStringLiteral("saveButton"));
    QVERIFY(save);
    const int saves = m_backend.createConfigCalls;
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, centreOf(save));
    QCOMPARE(m_backend.createConfigCalls, saves + 1);
    QCOMPARE(m_backend.lastCreateConfig.value(QStringLiteral("authKey")).toString(), QStringLiteral("11223344"));
    delete root;
}

// The first open of the picker scanned on the UI thread, and on Windows the
// window froze while every Start Menu shortcut was resolved.
void TestQmlUi::applicationSelectionsWaitForApplyAndSurviveFiltering()
{
    const QStringList saved = m_backend.appRules();
    const auto restore = qScopeGuard([this, saved] { m_backend.setAppRules(saved); });
    m_backend.setAppRules({QStringLiteral("custom-program")});
    QObject *root = loadPage("AppPickerOverlay.qml");
    QVERIFY(root);
    QQuickWindow window;
    QVERIFY(showInWindow(root, window, 400, 700));
    const int saves = m_backend.appSelectionSaves;
    evaluateIn(root, QStringLiteral("searchField.text = 'fire'; searchField.accepted()"));
    evaluateIn(root, QStringLiteral("searchField.text = 'some'; searchField.accepted()"));
    QCOMPARE(m_backend.appSelectionSaves, saves);
    QCOMPARE(m_backend.appRules(), QStringList{QStringLiteral("custom-program")});
    evaluateIn(root, QStringLiteral("searchField.text = ''"));
    const QString preview = qEnvironmentVariable("FT_UI_SCREENSHOT_DIR");
    if (!preview.isEmpty()) {
        QVERIFY(QDir().mkpath(preview));
        window.setColor(QColor(QStringLiteral("#181818")));
        QTest::qWait(100);
        QVERIFY(window.grabWindow().save(QDir(preview).filePath(QStringLiteral("application-picker.png"))));
    }
    evaluateIn(root, QStringLiteral("pickerRoot.applySelection()"));
    QCOMPARE(m_backend.appSelectionSaves, saves + 1);
    QCOMPARE(m_backend.appRules(), (QStringList{QStringLiteral("custom-program"), QStringLiteral("/usr/bin/firefox"),
                                              QStringLiteral("/usr/lib/some/very/long/path/to/a/program")}));
    delete root;
    root = loadPage("AppPickerOverlay.qml");
    QVERIFY(root);
    evaluateIn(root, QStringLiteral("pickerRoot.toggle('/usr/bin/firefox'); pickerRoot.shell.overlay = ''"));
    delete root;
    QCOMPARE(m_backend.appSelectionSaves, saves + 1);
    QVERIFY(m_backend.appRules().contains(QStringLiteral("/usr/bin/firefox")));
}

void TestQmlUi::qrDialogFitsAndClearsItsSecretOnClose()
{
    QQmlComponent component(&m_engine, QUrl(QStringLiteral("qrc:/Main.qml")));
    QVERIFY2(component.isReady(), qPrintable(component.errorString()));
    std::unique_ptr<QObject> shell(component.create());
    auto *win = qobject_cast<QQuickWindow *>(shell.get());
    QVERIFY(win);
    QQuickWindow &window = *win;
    window.resize(400, 460);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto *page = window.findChild<QQuickItem *>(QStringLiteral("windowQr"));
    QVERIFY(page);
    QQuickItem opener(window.contentItem());
    opener.forceActiveFocus();
    QVERIFY(QMetaObject::invokeMethod(win, "showQrCode",
            Q_ARG(QVariant, QString(36, QLatin1Char('W'))),
            Q_ARG(QVariant, 105), Q_ARG(QVariant, QString(105 * 105, QLatin1Char('1')))));
    auto *card = page->findChild<QQuickItem *>(QStringLiteral("qrCard"));
    auto *code = page->findChild<QQuickItem *>(QStringLiteral("qrCode"));
    QVERIFY(card && code);
    // AppKit reports the controls after the window appears. Refit an open card.
    win->setProperty("macControlsRect", QRectF(12, 18, 62, 18));
    for (const QSize size : {QSize(400, 460), QSize(640, 740), QSize(400, 480)}) {
        window.resize(size);
        QTRY_COMPARE(page->height(), qreal(window.height()));
        for (int modules : {105, 177}) {
            page->setProperty("size", modules);
            page->setProperty("modules", QString(modules * modules, QLatin1Char('1')));
            QTest::qWait(30);
            QVERIFY(card->y() >= win->property("titlebarSafeTop").toReal());
            QVERIFY(card->y() + card->height() <= page->height() - 12);
            QVERIFY(code->width() > 0 && code->width() <= card->width() - 28);
        }
    }
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, centreOf(code));
    QVERIFY(page->isVisible());
    auto *back = page->findChild<QQuickItem *>(QStringLiteral("qrBack"));
    QVERIFY(back);
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, centreOf(back));
    QTRY_VERIFY(!page->isVisible());
    QCOMPARE(window.activeFocusItem(), &opener);
    QCOMPARE(page->property("size").toInt(), 0);
    QVERIFY(page->property("modules").toString().isEmpty());
    QVERIFY(QMetaObject::invokeMethod(page, "open"));
    QTest::keyClick(&window, Qt::Key_Escape);
    QTRY_VERIFY(!page->isVisible());
    QCOMPARE(window.activeFocusItem(), &opener);
    QVERIFY(QMetaObject::invokeMethod(page, "open"));
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, QPoint(9, 100));
    QTRY_VERIFY(!page->isVisible());
}

void TestQmlUi::thePickerWaitsForTheScanWithoutFreezing()
{
    m_backend.installedAppsReady = false;
    const auto restore = qScopeGuard([this] {
        m_backend.installedAppsReady = true;
        emit m_backend.splitChanged();
    });
    QObject *root = loadPage("AppPickerOverlay.qml");
    QVERIFY(root);
    QQuickWindow window;
    auto *page = showInWindow(root, window, 400, 700);
    QVERIFY(page);
    QVERIFY(textIn(page, QStringLiteral("Looking for installed applications…")));
    evaluateIn(root, QStringLiteral("searchField.text = 'fire'"));

    m_backend.installedAppsReady = true;
    emit m_backend.splitChanged();
    QTRY_VERIFY(textIn(page, QStringLiteral("Firefox")));
    // What was typed while it waited is applied to the list that arrived.
    QVERIFY(!textIn(page, QStringLiteral("Some App")));
    QVERIFY(!textIn(page, QStringLiteral("Looking for installed applications…")));
    delete root;
}

namespace {

// A click at a moment of the test's choosing. QTest spaces its clicks so that two
// never make a double-click; a person's second click comes a moment after the
// first, and that is the case to test. On QTest's own clock, moved on past it.
void clickAt(QWindow *window, QPoint at, int timestamp)
{
    const QPointF global = window->mapToGlobal(QPointF(at));
    QWindowSystemInterface::handleMouseEvent<QWindowSystemInterface::SynchronousDelivery>(
            window, ulong(timestamp), QPointF(at), global, Qt::LeftButton, Qt::LeftButton,
            QEvent::MouseButtonPress);
    QWindowSystemInterface::handleMouseEvent<QWindowSystemInterface::SynchronousDelivery>(
            window, ulong(timestamp + 20), QPointF(at), global, Qt::NoButton, Qt::LeftButton,
            QEvent::MouseButtonRelease);
    QTest::lastMouseTimestamp = timestamp + 20 + QGuiApplication::styleHints()->mouseDoubleClickInterval() + 1;
}

} // namespace

// With no configs, the logo's first click opens the add menu, and the second of a
// double-click landed on it: it closed the menu at once, or ran the row under the
// pointer, which opened a file dialog or the editor, or imported the clipboard.
void TestQmlUi::aDoubleClickThatOpensTheAddMenuLeavesItOpen()
{
    const QStringList saved = m_backend.configs();
    const auto restore = qScopeGuard([this, saved] { m_backend.setConfigs(saved); });
    m_backend.setConfigs({});
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = exposed(root);
    QVERIFY(window);
    auto *loader = root->findChild<QObject *>(QStringLiteral("pageLoader"));
    auto *logo = loader->property("item").value<QQuickItem *>()->findChild<QQuickItem *>(QStringLiteral("connectionLogo"));
    QVERIFY(logo);
    const QPoint at = centreOf(logo);
    const int start = QTest::lastMouseTimestamp + QGuiApplication::styleHints()->mouseDoubleClickInterval() + 1;

    clickAt(window, at, start);
    QTest::qWait(150); // the menu fades in under the pointer
    clickAt(window, at, start + 150);
    QTest::qWait(kHoverSettles);

    QCOMPARE(root->property("currentPage").toInt(), 1);
    auto *page = loader->property("item").value<QQuickItem *>();
    QVERIFY(page->findChild<QObject *>(QStringLiteral("importMenu"))->property("open").toBool());
    QCOMPARE(root->property("overlay").toString(), QString());
    QVERIFY(!page->findChild<QObject *>(QStringLiteral("configImportDialog"))->property("visible").toBool());
    delete root;
}

namespace {

// A click on one of the window's own buttons, by the name the window agent finds
// it by. False if it is not on screen to be clicked, which proves nothing. Its
// callers skip on macOS, so there nothing uses it.
[[maybe_unused]] bool clickWindowButton(QQuickWindow *window, const char *objectName)
{
    auto *button = window->findChild<QQuickItem *>(QLatin1String(objectName));
    if (!button || !button->isVisible())
        return false;
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, centreOf(button));
    return true;
}

} // namespace

// ✕ with a usable tray follows the platform: on Linux/X11 it hides the window to
// the tray at once, with no minimise to ask for and nothing to wait for; Windows
// still minimises, as it always did.
void TestQmlUi::theCloseButtonAndATray()
{
#ifdef Q_OS_MACOS
    QSKIP("macOS draws its own traffic lights");
#else
    const auto restore = qScopeGuard([this] {
        m_desktop.useRealTray();
        m_backend.setMinimizeToTray(false);
        m_backend.resetShutdown();
    });
    m_backend.resetShutdown();
    m_desktop.useTray(true);
#ifdef Q_OS_LINUX
    // Even if a stale persisted value is present, the Windows-only setting does
    // not alter Linux's existing close-to-tray behavior.
    m_backend.setMinimizeToTray(true);
#endif
    m_desktop.setLayout({}, {QStringLiteral("minimize"), QStringLiteral("maximize"), QStringLiteral("close")});
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = exposed(root);
    QVERIFY(window);
    const int minimises = m_desktop.minimizeRequests;
    const int hides = m_desktop.hideRequests;

    QVERIFY2(clickWindowButton(window, "windowCloseButton"), "the window's own close button");
#ifdef Q_OS_LINUX
    QCOMPARE(m_desktop.hideRequests, hides + 1);
    QCOMPARE(m_desktop.minimizeRequests, minimises);
#else
    QCOMPARE(m_desktop.minimizeRequests, minimises + 1);
    QCOMPARE(m_desktop.hideRequests, hides);
#endif
    QVERIFY2(!m_backend.applicationClosingDown(), "with a tray to go to, the window must not quit");
    delete root;
#endif
}

// The "Minimize to tray" switch: on Windows the ✕ hides the window to the tray
// instead of minimising it to the taskbar. Linux already hides on close, so the
// switch changes nothing there and the test stays out of its way.
void TestQmlUi::theCloseButtonHidesToTheTrayWhenAsked()
{
#ifndef Q_OS_WIN
    QSKIP("the switch is Windows-only");
#else
    const auto restore = qScopeGuard([this] {
        m_backend.setMinimizeToTray(false);
        m_desktop.useRealTray();
        m_backend.resetShutdown();
    });
    m_backend.resetShutdown();
    m_backend.setMinimizeToTray(true);
    m_desktop.useTray(true);
    m_desktop.setLayout({}, {QStringLiteral("minimize"), QStringLiteral("maximize"), QStringLiteral("close")});
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = exposed(root);
    QVERIFY(window);
    const int minimises = m_desktop.minimizeRequests;
    const int hides = m_desktop.hideRequests;

    QVERIFY2(clickWindowButton(window, "windowCloseButton"), "the window's own close button");
    QCOMPARE(m_desktop.hideRequests, hides + 1);
    QCOMPARE(m_desktop.minimizeRequests, minimises);
    QVERIFY2(!m_backend.applicationClosingDown(), "with a tray to go to, the window must not quit");

    delete root;
#endif
}

// The setting only changes where a close goes when there is a tray. Without one,
// closing still quits rather than stranding the application in the background.
void TestQmlUi::theCloseButtonQuitsWithoutATrayEvenWhenMinimizeToTrayIsOn()
{
#ifdef Q_OS_WIN
    const auto restore = qScopeGuard([this] {
        m_backend.setMinimizeToTray(false);
        m_desktop.useRealTray();
        m_backend.resetShutdown();
    });
    m_backend.resetShutdown();
    m_backend.setMinimizeToTray(true);
    m_desktop.useTray(false);
    m_desktop.setLayout({}, {QStringLiteral("minimize"), QStringLiteral("maximize"), QStringLiteral("close")});
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = exposed(root);
    QVERIFY(window);
    const int minimises = m_desktop.minimizeRequests;
    const int hides = m_desktop.hideRequests;

    QVERIFY(clickWindowButton(window, "windowCloseButton"));
    QVERIFY2(m_backend.applicationClosingDown(), "without a tray the close must still quit");
    QCOMPARE(m_desktop.hideRequests, hides);
    QCOMPARE(m_desktop.minimizeRequests, minimises);
    delete root;
#else
    QSKIP("the setting is Windows-only");
#endif
}

// Enabling the close-to-tray preference must leave the explicit minimise button
// as a minimise.
void TestQmlUi::theMinimiseButtonStaysAMinimiseWhenMinimizeToTrayIsOn()
{
#ifndef Q_OS_WIN
    QSKIP("the setting is Windows-only");
#else
    const auto restore = qScopeGuard([this] {
        m_backend.setMinimizeToTray(false);
        m_desktop.useRealTray();
        m_backend.resetShutdown();
    });
    m_backend.resetShutdown();
    m_backend.setMinimizeToTray(true);
    m_desktop.useTray(true);
    m_desktop.setLayout({}, {QStringLiteral("minimize"), QStringLiteral("maximize"), QStringLiteral("close")});
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = exposed(root);
    QVERIFY(window);
    const int minimises = m_desktop.minimizeRequests;
    const int hides = m_desktop.hideRequests;

    QVERIFY(clickWindowButton(window, "windowMinButton"));
    QCOMPARE(m_desktop.minimizeRequests, minimises + 1);
    QCOMPARE(m_desktop.hideRequests, hides);
    QVERIFY(!m_backend.applicationClosingDown());
    delete root;
#endif
}

// Qt's tray.available is that a StatusNotifierWatcher is on the bus. A bar can own
// one and show no icons, and a window hidden to that has nothing to bring it back.
// On Linux the title-bar close minimizes when the tray has no host.
void TestQmlUi::aTrayWithNoHostIsNotAPlaceToHideTheWindow()
{
#ifdef Q_OS_LINUX
    const auto restore = qScopeGuard([this] { m_desktop.useRealTray(); m_backend.resetShutdown(); });
    m_backend.resetShutdown();
    m_desktop.useTray(true, false);
    m_desktop.setLayout({}, {QStringLiteral("minimize"), QStringLiteral("maximize"), QStringLiteral("close")});
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = exposed(root);
    QVERIFY(window);
    const int hides = m_desktop.hideRequests;
    const int minimises = m_desktop.minimizeRequests;

    QVERIFY(clickWindowButton(window, "windowCloseButton"));
    QCOMPARE(m_desktop.hideRequests, hides);
    QCOMPARE(m_desktop.minimizeRequests, minimises + 1);
    QVERIFY(!m_backend.applicationClosingDown());
    delete root;
#else
    QSKIP("the tray host check is part of the Linux title-bar close path");
#endif
}

// The minimise button was asked to minimise, not to hide: on a window manager that
// cannot, the window stays where it is, as every application's does there. What it
// must never do is what the ✕ does.
void TestQmlUi::theMinimiseButtonNeverHidesOrQuits()
{
#ifdef Q_OS_MACOS
    QSKIP("macOS draws its own traffic lights");
#else
    const auto restore = qScopeGuard([this] { m_desktop.useRealTray(); m_backend.resetShutdown(); });
    m_backend.resetShutdown();
    m_desktop.useTray(true);
    m_desktop.setLayout({}, {QStringLiteral("minimize"), QStringLiteral("maximize"), QStringLiteral("close")});
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = exposed(root);
    QVERIFY(window);
    const int minimises = m_desktop.minimizeRequests;
    const int hides = m_desktop.hideRequests;

    QVERIFY(clickWindowButton(window, "windowMinButton"));
    QCOMPARE(m_desktop.minimizeRequests, minimises + 1);
    emit m_desktop.minimizeSettled(window, false);
    QCOMPARE(m_desktop.hideRequests, hides);
    QVERIFY(!m_backend.applicationClosingDown());

    // Nor does a title bar whose click the desktop has set to minimise.
    QMetaObject::invokeMethod(root, "titlebarAction", Q_ARG(QVariant, QStringLiteral("minimize")));
    emit m_desktop.minimizeSettled(window, false);
    QCOMPARE(m_desktop.hideRequests, hides);
    QVERIFY(!m_backend.applicationClosingDown());
    delete root;
#endif
}

// Dock Quit and Alt+F4 reach the window through the native close event.
void TestQmlUi::aWindowManagersCloseQuitsWithATray()
{
    const auto restore = qScopeGuard([this] { m_desktop.useRealTray(); m_backend.resetShutdown(); });
    m_backend.resetShutdown();
    m_desktop.useTray(true);
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = exposed(root);
    QVERIFY(window);
    const int minimises = m_desktop.minimizeRequests;
    const int hides = m_desktop.hideRequests;

    QVERIFY(window->close());
    QCOMPARE(m_desktop.minimizeRequests, minimises);
    QCOMPARE(m_desktop.hideRequests, hides);
    QVERIFY(m_backend.applicationClosingDown());
    QVERIFY(!window->isVisible());
    delete root;
}

// A native close also quits with no tray.
void TestQmlUi::aWindowManagersCloseQuitsWhenThereIsNoTray()
{
    const auto restore = qScopeGuard([this] { m_desktop.useRealTray(); m_backend.resetShutdown(); });
    m_backend.resetShutdown();
    m_desktop.useTray(false);
    QObject *root = createMainWindow(m_engine);
    QVERIFY(root);
    auto *window = exposed(root);
    QVERIFY(window);
    const int minimises = m_desktop.minimizeRequests;

    window->close();
    QVERIFY(m_backend.applicationClosingDown());
    QCOMPARE(m_desktop.minimizeRequests, minimises);
    delete root;
}

// A window that refuses to close while the application is already quitting would
// only be in the way.
void TestQmlUi::aClosingApplicationIsNotRefused()
{
    const auto restore = qScopeGuard([this] {
        m_desktop.useRealTray();
        m_backend.resetShutdown();
    });
    m_backend.resetShutdown();
    m_desktop.useTray(true);

    // Quitting from the tray, with the window manager's close arriving after it.
    {
        QObject *root = createMainWindow(m_engine);
        QVERIFY(root);
        auto *window = exposed(root);
        QVERIFY(window);
        const int minimises = m_desktop.minimizeRequests;
        m_backend.quitApplication();
        QVERIFY(m_backend.applicationClosingDown());
        window->close();
        QCOMPARE(m_desktop.minimizeRequests, minimises);
        delete root;
    }
    // And one that arrives when the application is already exiting for a reason the
    // window was never told of.
    {
        QObject *root = createMainWindow(m_engine);
        QVERIFY(root);
        auto *window = exposed(root);
        QVERIFY(window);
        const int minimises = m_desktop.minimizeRequests;
        m_backend.resetShutdown();
        m_backend.setExitingSilently(true);
        window->close();
        QCOMPARE(m_desktop.minimizeRequests, minimises);
        delete root;
    }
}

namespace {

constexpr int kQuickCheckMs = 20;

freetunnel::IconifiedProbe probeAnswering(std::optional<bool> answer, int &asked)
{
    return [answer, &asked](QWindow *) {
        ++asked;
        return answer;
    };
}

bool shownWindow(QWindow &window)
{
    window.resize(200, 200);
    window.show();
    return QTest::qWaitForWindowExposed(&window);
}

} // namespace

// Qt records Minimized whatever the window manager does with the request, and with
// it recorded sends nothing the next time: the window that would not minimise
// would never be asked to again.
void TestQmlUi::aMinimiseTheWindowManagerIgnoredIsTakenBack()
{
    QWindow window;
    QVERIFY(shownWindow(window));
    window.setWindowStates(Qt::WindowMaximized);
    int asked = 0;
    QList<bool> answers;
    const auto done = [&answers](bool honoured) { answers << honoured; };

    freetunnel::minimizeWindowChecked(&window, probeAnswering(false, asked), kQuickCheckMs, done);
    QCOMPARE(window.windowStates(), Qt::WindowMaximized | Qt::WindowMinimized);
    QCOMPARE(asked, 0); // the window manager is given its time first
    QTRY_COMPARE(answers.size(), 1);
    QVERIFY(!answers.constFirst());
    QCOMPARE(asked, 1);
    QCOMPARE(window.windowStates(), Qt::WindowStates(Qt::WindowMaximized)); // only Minimized goes
    QTest::qWait(4 * kQuickCheckMs);
    QCOMPARE(answers.size(), 1);

    // So the next minimise is a minimise again.
    freetunnel::minimizeWindowChecked(&window, probeAnswering(false, asked), kQuickCheckMs, done);
    QVERIFY(window.windowStates() & Qt::WindowMinimized);
    QTRY_COMPARE(answers.size(), 2);
    QVERIFY(!(window.windowStates() & Qt::WindowMinimized));
}

// A window manager that minimised, and one that cannot be asked, are taken at their
// word: nothing is undone.
void TestQmlUi::aMinimiseTheWindowManagerHonouredIsLeftAlone()
{
    for (const std::optional<bool> answer : {std::optional<bool>(true), std::optional<bool>()}) {
        QWindow window;
        QVERIFY(shownWindow(window));
        int asked = 0;
        QList<bool> answers;
        freetunnel::minimizeWindowChecked(&window, probeAnswering(answer, asked), kQuickCheckMs,
                                          [&answers](bool honoured) { answers << honoured; });
        QTRY_COMPARE(answers.size(), 1);
        QVERIFY(answers.constFirst());
        QCOMPARE(asked, 1);
        QCOMPARE(window.windowStates(), Qt::WindowStates(Qt::WindowMinimized));
    }
}

// Back from the tray, or closed, between the request and the look.
void TestQmlUi::aWindowRestoredOrDestroyedBeforeTheCheckIsNotTouched()
{
    int asked = 0;
    QList<bool> answers;
    const auto done = [&answers](bool honoured) { answers << honoured; };
    {
        QWindow window;
        QVERIFY(shownWindow(window));
        freetunnel::minimizeWindowChecked(&window, probeAnswering(false, asked), kQuickCheckMs, done);
        window.setWindowStates(window.windowStates() & ~Qt::WindowMinimized);
        QTRY_COMPARE(answers.size(), 1);
        QVERIFY2(answers.constFirst(), "nothing is stuck, so nothing to put right");
        QCOMPARE(asked, 0);
        QCOMPARE(window.windowStates(), Qt::WindowStates(Qt::WindowNoState));
    }
    answers.clear();
    auto *gone = new QWindow;
    freetunnel::minimizeWindowChecked(gone, probeAnswering(false, asked), kQuickCheckMs, done);
    delete gone;
    QTest::qWait(5 * kQuickCheckMs);
    QCOMPARE(asked, 0);
    QVERIFY(answers.isEmpty());
    // And no window at all.
    freetunnel::minimizeWindowChecked(nullptr, probeAnswering(false, asked), kQuickCheckMs, done);
    QTest::qWait(5 * kQuickCheckMs);
    QCOMPARE(asked, 0);
    QVERIFY(answers.isEmpty());
}

// The QML hears it as a signal, once per minimise, with the window it was about.
// Offscreen is not a display server that can be asked, which is the same as an
// answer of nothing to put right.
void TestQmlUi::theDesktopSaysWhatCameOfAMinimise()
{
    freetunnel::DesktopChrome chrome;
    QWindow window;
    QVERIFY(shownWindow(window));
    QSignalSpy settled(&chrome, &freetunnel::DesktopChrome::minimizeSettled);

    chrome.minimize(&window);
    QVERIFY(window.windowStates() & Qt::WindowMinimized);
    QTRY_COMPARE(settled.count(), 1);
    QCOMPARE(settled.constFirst().at(0).value<QObject *>(), &window);
    QVERIFY(settled.constFirst().at(1).toBool());
    QTest::qWait(2 * freetunnel::kMinimizeCheckMs);
    QCOMPARE(settled.count(), 1);

    // Not a window: nothing to minimise and nothing to say about it.
    QObject notAWindow;
    chrome.minimize(&notAWindow);
    chrome.minimize(nullptr);
    QTest::qWait(2 * freetunnel::kMinimizeCheckMs);
    QCOMPARE(settled.count(), 1);
}

// The probe the desktop asks is the one it was given, and its answer is acted on:
// a window manager that drops a minimise (Hyprland, sway) comes to a window that is
// on screen and no longer marked minimised, and a signal that says so. (The real
// probe is the X server's, which offscreen has none to ask; it is the default on
// Linux, and what it reads from a window is tested in test_desktopchrome.)
void TestQmlUi::theDesktopAsksTheWindowManagerWhetherItMinimised()
{
    QWindow window;
    QVERIFY(shownWindow(window));
    struct Outcome {
        int settledCount = 0;
        bool honoured = false;
        bool minimizedAtOnce = false;
        int askedAtOnce = 0;
        bool minimizedAfter = false;
    };
    int asked = 0;
    const auto minimiseWith = [&](std::optional<bool> answer) {
        window.setWindowStates(Qt::WindowNoState);
        asked = 0;
        freetunnel::DesktopChrome chrome;
        chrome.setIconifiedProbe(probeAnswering(answer, asked));
        QSignalSpy spy(&chrome, &freetunnel::DesktopChrome::minimizeSettled);
        Outcome out;
        chrome.minimize(&window);
        out.minimizedAtOnce = window.windowStates() & Qt::WindowMinimized;
        out.askedAtOnce = asked;
        spy.wait(2000);
        out.settledCount = int(spy.count());
        out.honoured = out.settledCount == 1 && spy.constFirst().at(1).toBool();
        out.minimizedAfter = window.windowStates() & Qt::WindowMinimized;
        return out;
    };

    // It did not: the window is on screen, taken out of the state Qt put it in, and
    // the desktop says so.
    Outcome out = minimiseWith(false);
    QVERIFY2(out.minimizedAtOnce, "the minimise is asked for first");
    QCOMPARE(out.askedAtOnce, 0);
    QCOMPARE(out.settledCount, 1);
    QVERIFY2(!out.honoured, "a window manager that did nothing did not minimise");
    QCOMPARE(asked, 1);
    QVERIFY2(!out.minimizedAfter, "and Qt's record of it is taken back");

    // It did.
    out = minimiseWith(true);
    QCOMPARE(out.settledCount, 1);
    QVERIFY(out.honoured);
    QVERIFY(out.minimizedAfter);

    // It could not be asked.
    out = minimiseWith(std::nullopt);
    QCOMPARE(out.settledCount, 1);
    QVERIFY(out.honoured);
    QVERIFY(out.minimizedAfter);

    // And with nothing to ask at all, as off Linux, the answer comes at once.
    window.setWindowStates(Qt::WindowNoState);
    freetunnel::DesktopChrome chrome;
    chrome.setIconifiedProbe({});
    QSignalSpy spy(&chrome, &freetunnel::DesktopChrome::minimizeSettled);
    chrome.minimize(&window);
    QCOMPARE(spy.count(), 1);
    QVERIFY(spy.constFirst().at(1).toBool());
    QVERIFY(window.windowStates() & Qt::WindowMinimized);
}

namespace {

constexpr int kBringCheckMs = 40;
constexpr int kBringPollMs = 5;
constexpr int kBringWaitMs = 400;

// What a window manager does with a request to bring a window forward, made up:
// it gives the window the focus or it does not, and once the window has been
// unmapped it withdraws it after so many asks, or never, or cannot be asked.
// Everything it was asked, and everything it was told, is kept for the test to read.
struct MadeUpWindowManager {
    bool givesFocus = false;
    int withdrawsOnAsk = 1; // the ask that answers yes; 0: never
    bool canBeAsked = true;

    int activeAsked = 0;
    int withdrawnAsked = 0;
    bool askedWhileMapped = false; // asked whether a window is withdrawn that was on screen
    QList<bool> remaps; // what each request said when it was settled

    freetunnel::ActiveProbe active()
    {
        return [this](QWindow *) {
            ++activeAsked;
            return givesFocus;
        };
    }

    freetunnel::WithdrawnProbe withdrawn()
    {
        return [this](QWindow *window) -> std::optional<bool> {
            ++withdrawnAsked;
            askedWhileMapped = askedWhileMapped || window->isVisible();
            if (!canBeAsked)
                return std::nullopt;
            return withdrawsOnAsk > 0 && withdrawnAsked >= withdrawsOnAsk;
        };
    }

    std::function<void(bool)> settle()
    {
        return [this](bool remapped) { remaps << remapped; };
    }

    void bring(QWindow *window, int waitMs = kBringWaitMs, int checkMs = kBringCheckMs)
    {
        freetunnel::bringWindowForwardChecked(window, active(), withdrawn(), checkMs, settle(),
                                              kBringPollMs, waitMs);
    }
};

int hidesIn(const QSignalSpy &visibility)
{
    int hides = 0;
    for (const QList<QVariant> &change : visibility)
        hides += change.constFirst().toBool() ? 0 : 1;
    return hides;
}

} // namespace

// Hyprland answers a request to activate a window that is on screen and not in
// focus with a flag on the window and nothing else; one that does what was asked
// is not to be touched. The window manager here is made up, so that what is asked
// of it and what is done to the window can both be read.
void TestQmlUi::aBringForwardThatTookEffectIsLeftAlone()
{
    QWindow window;
    QVERIFY(shownWindow(window));
    QSignalSpy visibility(&window, &QWindow::visibleChanged);
    MadeUpWindowManager wm;
    wm.givesFocus = true;

    wm.bring(&window);
    QCOMPARE(wm.activeAsked, 1); // initial state is recorded before the request
    QTRY_COMPARE(wm.remaps.size(), 1);
    QVERIFY(!wm.remaps.constFirst());
    QCOMPARE(wm.activeAsked, 1);
    QCOMPARE(wm.withdrawnAsked, 0);
    QCOMPARE(visibility.count(), 0); // not hidden, not shown, not touched
    QVERIFY(window.isVisible());

    // With no probe of its own the window is asked itself, and a window that was
    // just shown is the active one.
    wm.remaps.clear();
    QTRY_VERIFY(window.isActive());
    freetunnel::bringWindowForwardChecked(&window, {}, wm.withdrawn(), kBringCheckMs, wm.settle(),
                                          kBringPollMs, kBringWaitMs);
    QTRY_COMPARE(wm.remaps.size(), 1);
    QVERIFY(!wm.remaps.constFirst());
    QCOMPARE(wm.withdrawnAsked, 0);
    QCOMPARE(visibility.count(), 0);
}

// What Hyprland does give the focus to is a window that has just been mapped. So a
// window that is on screen and still not in focus after the wait is unmapped, waited
// for until the window manager has withdrawn it (ICCCM 4.1.4), and mapped again:
// once, and then it is left to the window manager.
void TestQmlUi::aBringForwardTheWindowManagerIgnoredMapsTheWindowAgain()
{
    QWindow window;
    QVERIFY(shownWindow(window));
    QSignalSpy visibility(&window, &QWindow::visibleChanged);
    MadeUpWindowManager wm;
    wm.withdrawsOnAsk = 3;

    wm.bring(&window);
    QCOMPARE(visibility.count(), 0);
    QTRY_COMPARE(wm.remaps.size(), 1);
    QVERIFY2(wm.remaps.constFirst(), "the window was taken off the screen and put back");
    QCOMPARE(wm.activeAsked, 2); // one initial state check, one result check
    QCOMPARE(wm.withdrawnAsked, 3); // not mapped again before the third ask said it was gone
    QVERIFY2(!wm.askedWhileMapped, "and asked about while it was unmapped, not before");
    QCOMPARE(visibility.count(), 2);
    QCOMPARE(hidesIn(visibility), 1);
    QVERIFY(window.isVisible());

    // A window manager that ignores that too is not asked again: no loop.
    QTest::qWait(6 * kBringCheckMs);
    QCOMPARE(wm.remaps.size(), 1);
    QCOMPARE(visibility.count(), 2);
    QCOMPARE(wm.activeAsked, 2);
}

// The tray's Show must not undo the window being maximised: that is what show()
// would do, and why bringing it forward uses setVisible().
void TestQmlUi::mappingTheWindowAgainKeepsItMaximised()
{
    QWindow window;
    QVERIFY(shownWindow(window));
    window.setWindowStates(Qt::WindowMaximized);
    QSignalSpy visibility(&window, &QWindow::visibleChanged);
    MadeUpWindowManager wm;

    wm.bring(&window);
    QTRY_COMPARE(wm.remaps.size(), 1);
    QVERIFY(wm.remaps.constFirst());
    QCOMPARE(hidesIn(visibility), 1);
    QVERIFY(window.isVisible());
    QCOMPARE(window.windowStates(), Qt::WindowStates(Qt::WindowMaximized));
}

// A window manager that never says the window is gone is not waited for for ever.
void TestQmlUi::aWindowThatIsNeverWithdrawnIsMappedAtTheWaitCap()
{
    constexpr int waitMs = 150;
    QElapsedTimer hiddenFor;
    qint64 hiddenMs = -1;
    QWindow window;
    QVERIFY(shownWindow(window));
    QSignalSpy visibility(&window, &QWindow::visibleChanged);
    MadeUpWindowManager wm;
    wm.withdrawsOnAsk = 0;

    // Record the actual visibility transitions. qWait() may resume after the
    // entire cap on a busy runner, so sampling the hidden state after a sleep
    // incorrectly fails even when the window waited for the full deadline.
    QObject::connect(&window, &QWindow::visibleChanged, &window, [&](bool visible) {
        if (!visible)
            hiddenFor.start();
        else if (hiddenFor.isValid())
            hiddenMs = hiddenFor.elapsed();
    });
    wm.bring(&window, waitMs);
    QTRY_COMPARE(wm.remaps.size(), 1);
    QVERIFY2(hiddenMs >= waitMs, "must remain hidden until the wait cap");
    QVERIFY(wm.remaps.constFirst());
    QVERIFY(window.isVisible());
    QVERIFY2(wm.withdrawnAsked >= 2, "must retry the withdrawal probe");
    QVERIFY(!wm.askedWhileMapped);
    QCOMPARE(hidesIn(visibility), 1);
}

// Nothing to ask is not a reason to wait: the window is mapped again at the first
// look, with a probe that says it cannot tell and with none at all.
void TestQmlUi::aWindowManagerThatCannotBeAskedIsNotWaitedFor()
{
    constexpr int waitMs = 3000;
    QWindow window;
    QVERIFY(shownWindow(window));
    QSignalSpy visibility(&window, &QWindow::visibleChanged);
    MadeUpWindowManager wm;
    wm.canBeAsked = false;

    QElapsedTimer clock;
    clock.start();
    wm.bring(&window, waitMs);
    QTRY_COMPARE(wm.remaps.size(), 1);
    QVERIFY(clock.elapsed() < waitMs / 2);
    QVERIFY(wm.remaps.constFirst());
    QCOMPARE(wm.withdrawnAsked, 1);
    QCOMPARE(visibility.count(), 2);
    QVERIFY(window.isVisible());

    wm.remaps.clear();
    freetunnel::bringWindowForwardChecked(&window, wm.active(), {}, kBringCheckMs, wm.settle(),
                                          kBringPollMs, waitMs);
    QTRY_COMPARE(wm.remaps.size(), 1);
    QVERIFY(wm.remaps.constFirst());
    QCOMPARE(visibility.count(), 4);
    QCOMPARE(wm.withdrawnAsked, 1);
    QVERIFY(window.isVisible());
}

// A window that was hidden (to the tray) is mapped by the request itself, which a
// window manager gives the focus to. Mapping it a second time would only ask the
// same of it again.
void TestQmlUi::aHiddenWindowIsOnlyMapped()
{
    QWindow window;
    window.resize(200, 200);
    MadeUpWindowManager wm;
    QSignalSpy visibility(&window, &QWindow::visibleChanged);

    wm.bring(&window);
    QVERIFY(window.isVisible());
    QCOMPARE(wm.remaps, QList<bool>{false}); // settled at once: no check was armed
    QTest::qWait(4 * kBringCheckMs);
    QCOMPARE(wm.activeAsked, 0); // hidden windows need no activation check
    QCOMPARE(wm.withdrawnAsked, 0);
    QCOMPARE(visibility.count(), 1);
    QCOMPARE(hidesIn(visibility), 0);
    QCOMPARE(wm.remaps.size(), 1);
}

// The close button hides the window to the tray, and may do so inside the wait.
void TestQmlUi::aWindowHiddenDuringTheCheckStaysHidden()
{
    QWindow window;
    QVERIFY(shownWindow(window));
    MadeUpWindowManager wm;

    wm.bring(&window);
    window.hide();
    QSignalSpy visibility(&window, &QWindow::visibleChanged);
    QTRY_COMPARE(wm.remaps.size(), 1);
    QVERIFY(!wm.remaps.constFirst());
    QTest::qWait(3 * kBringCheckMs);
    QVERIFY(!window.isVisible());
    QCOMPARE(visibility.count(), 0);
    QCOMPARE(wm.activeAsked, 1);
    QCOMPARE(wm.withdrawnAsked, 0);
}

// The window manager can have done what was asked and the user moved on before the
// look: that is not a request that came to nothing, and the window they are
// working in must not be taken off the screen from under them.
void TestQmlUi::aWindowThatWasActiveAndMovedOnIsNotMappedAgain()
{
    QWindow window;
    QVERIFY(shownWindow(window));
    QWindow other;
    QVERIFY(shownWindow(other));
    other.requestActivate();
    QTRY_VERIFY(other.isActive());
    QTRY_VERIFY(!window.isActive());
    MadeUpWindowManager wm; // says the window is not active when asked
    QSignalSpy visibility(&window, &QWindow::visibleChanged);

    wm.bring(&window);
    QTRY_VERIFY(window.isActive()); // the request itself is what gives it the focus here
    other.requestActivate();
    QTRY_VERIFY(!window.isActive());
    QTRY_COMPARE(wm.remaps.size(), 1);
    QVERIFY(!wm.remaps.constFirst());
    QCOMPARE(wm.activeAsked, 1);
    QCOMPARE(wm.withdrawnAsked, 0);
    QCOMPARE(visibility.count(), 0);
    QVERIFY(window.isVisible());
}

// The window can already be active when Show is clicked, and the user can move
// on before the delayed check. That initial active state counts as the request
// having succeeded even if the activation request causes no activeChanged(true).
void TestQmlUi::aWindowActiveWhenRequestedAndMovedOnIsNotMappedAgain()
{
    QWindow window;
    QVERIFY(shownWindow(window));
    QTRY_VERIFY(window.isActive());
    QWindow other;
    QVERIFY(shownWindow(other));
    other.requestActivate();
    QTRY_VERIFY(other.isActive());
    QTRY_VERIFY(!window.isActive());

    // Focus the target, then start the request while it is already active. The
    // other window takes focus before the check fires.
    window.requestActivate();
    QTRY_VERIFY(window.isActive());
    MadeUpWindowManager wm; // activation is reported as unsuccessful at the check
    QSignalSpy visibility(&window, &QWindow::visibleChanged);
    freetunnel::bringWindowForwardChecked(&window, {}, wm.withdrawn(), kBringCheckMs,
                                          wm.settle(), kBringPollMs, kBringWaitMs);
    other.requestActivate();
    QTRY_VERIFY(other.isActive());
    QTRY_VERIFY(!window.isActive());
    QTRY_COMPARE(wm.remaps.size(), 1);
    QVERIFY(!wm.remaps.constFirst());
    QCOMPARE(wm.activeAsked, 0);
    QCOMPARE(wm.withdrawnAsked, 0);
    QCOMPARE(visibility.count(), 0);
    QVERIFY(window.isVisible());
}

// The tray menu clicked twice, or the tray and a second launch together: the checks
// of the first request are the second's to make, and the window is mapped again at
// most once between them.
void TestQmlUi::twoBringForwardsDuringOneCheckMapTheWindowAgainOnce()
{
    constexpr int checkMs = 3 * kBringCheckMs;
    QWindow window;
    QVERIFY(shownWindow(window));
    QSignalSpy visibility(&window, &QWindow::visibleChanged);
    MadeUpWindowManager wm;
    wm.withdrawsOnAsk = 1;

    wm.bring(&window, kBringWaitMs, checkMs);
    // Timed from here, so that it comes before the first check even on a busy machine.
    QTimer::singleShot(checkMs / 2, &window, [&] { wm.bring(&window, kBringWaitMs, checkMs); });
    QTRY_COMPARE(wm.remaps.size(), 2);
    QCOMPARE(wm.remaps, (QList<bool>{false, true})); // the first was overtaken
    QCOMPARE(hidesIn(visibility), 1);
    QCOMPARE(wm.activeAsked, 3); // two starts, then the newer request's result
    QTest::qWait(2 * checkMs);
    QCOMPARE(hidesIn(visibility), 1);
    QCOMPARE(wm.remaps.size(), 2);
    QVERIFY(window.isVisible());
}

// A request that comes while a window is being waited for maps it itself, being
// for a window that is not on screen, and the wait is not carried on.
void TestQmlUi::aBringForwardDuringTheWaitEndsTheWait()
{
    QWindow window;
    QVERIFY(shownWindow(window));
    QSignalSpy visibility(&window, &QWindow::visibleChanged);
    MadeUpWindowManager wm;
    wm.withdrawsOnAsk = 0; // it would be waited for until the cap

    wm.bring(&window);
    QTRY_VERIFY(!window.isVisible());
    const int askedBefore = wm.withdrawnAsked;
    MadeUpWindowManager later; // the request that overtakes it
    later.bring(&window);
    QVERIFY(window.isVisible());
    QCOMPARE(later.remaps, QList<bool>{false});
    QTRY_COMPARE(wm.remaps.size(), 1);
    QVERIFY2(!wm.remaps.constFirst(), "ended by the newer request, not carried out");
    QVERIFY(wm.withdrawnAsked <= askedBefore + 1);
    QTest::qWait(3 * kBringPollMs);
    QCOMPARE(wm.remaps.size(), 1);
    QCOMPARE(hidesIn(visibility), 1);
    QCOMPARE(visibility.count(), 2); // the one hide, and the newer request's map
}

// The application asks without anyone to tell, and every way a request can end has
// to be able to end with nobody listening.
void TestQmlUi::aBringForwardNeedsNoOneToTellWhatCameOfIt()
{
    QWindow window;
    QVERIFY(shownWindow(window));
    QSignalSpy visibility(&window, &QWindow::visibleChanged);
    MadeUpWindowManager wm;

    // Ignored: off the screen and back.
    freetunnel::bringWindowForwardChecked(&window, wm.active(), wm.withdrawn(), kBringCheckMs);
    QTRY_COMPARE(visibility.count(), 2);
    QVERIFY(window.isVisible());

    // Honoured: left alone.
    wm.givesFocus = true;
    freetunnel::bringWindowForwardChecked(&window, wm.active(), wm.withdrawn(), kBringCheckMs);
    QTRY_COMPARE(wm.activeAsked, 3); // includes the initial state of the request
    QCOMPARE(visibility.count(), 2);

    // Overtaken: the older request ends with nobody to tell, the newer one acts.
    wm.givesFocus = false;
    freetunnel::bringWindowForwardChecked(&window, wm.active(), wm.withdrawn(), kBringCheckMs);
    freetunnel::bringWindowForwardChecked(&window, wm.active(), wm.withdrawn(), kBringCheckMs);
    QTRY_COMPARE(visibility.count(), 4);
    QTest::qWait(3 * kBringCheckMs);
    QCOMPARE(visibility.count(), 4);

    // Hidden since: left hidden.
    freetunnel::bringWindowForwardChecked(&window, wm.active(), wm.withdrawn(), kBringCheckMs);
    window.hide();
    QCOMPARE(visibility.count(), 5);
    QTest::qWait(3 * kBringCheckMs);
    QVERIFY(!window.isVisible());

    // And one that was hidden is shown.
    freetunnel::bringWindowForwardChecked(&window, wm.active(), wm.withdrawn(), kBringCheckMs);
    QVERIFY(window.isVisible());
    QCOMPARE(visibility.count(), 6);
}

// Gone while it is looked at or waited for: nothing is touched, and nothing is said.
void TestQmlUi::aWindowDestroyedDuringTheCheckOrTheWaitIsLeftAlone()
{
    MadeUpWindowManager wm;
    {
        auto *gone = new QWindow;
        QVERIFY(shownWindow(*gone));
        wm.bring(gone);
        delete gone;
        QTest::qWait(4 * kBringCheckMs);
    }
    QCOMPARE(wm.activeAsked, 1); // initial state was sampled before it was destroyed
    {
        wm.withdrawsOnAsk = 0;
        auto *gone = new QWindow;
        QVERIFY(shownWindow(*gone));
        wm.bring(gone, 200);
        QTRY_VERIFY(!gone->isVisible()); // in the wait
        delete gone;
        const int asked = wm.withdrawnAsked;
        QTest::qWait(300);
        QCOMPARE(wm.withdrawnAsked, asked);
    }
    QVERIFY(wm.remaps.isEmpty());

    // And no window at all.
    wm.bring(nullptr);
    QTest::qWait(3 * kBringCheckMs);
    QVERIFY(wm.remaps.isEmpty());
}

// What the QML asks of the tray icon: its own word for whether it has a tray. No
// icon, or one without the property, has none. (Whether a host is behind it is
// asked of the session bus, which a test does not touch.)
void TestQmlUi::theDesktopKnowsWhetherThereIsATray()
{
    freetunnel::DesktopChrome chrome;
    QObject icon;
    QVERIFY(!chrome.hasTray(nullptr));
    QVERIFY(!chrome.hasTray(&icon));
    icon.setProperty("available", true);
    QVERIFY(chrome.hasTray(&icon));
    icon.setProperty("available", false);
    QVERIFY(!chrome.hasTray(&icon));
    QVERIFY(!chrome.trayCanHoldWindow(&icon));
    QVERIFY(!chrome.trayCanHoldWindow(nullptr));
}

// Whether a window hidden for the tray can be got back from it is the host's
// answer, asked each time: a tray icon says `available` for as long as it lives,
// and the bar that made it so can be gone. Only a host that cannot be asked
// leaves it to the icon.
void TestQmlUi::theDesktopAsksWhetherTheTrayHasAHost()
{
    freetunnel::DesktopChrome chrome;
    QObject icon;
    icon.setProperty("available", true);
    int asked = 0;
    std::optional<bool> host = true;
    chrome.setTrayHostProbe([&]() {
        ++asked;
        return host;
    });

    QVERIFY(chrome.trayCanHoldWindow(&icon));
    QCOMPARE(asked, 1);
    host = false; // the bar left, and the icon still says it has a tray
    QVERIFY(chrome.hasTray(&icon));
    QVERIFY2(!chrome.trayCanHoldWindow(&icon), "no host: nowhere to hide the window");
    QCOMPARE(asked, 2);
    host = std::nullopt; // could not be asked: Qt's word stands
    QVERIFY(chrome.trayCanHoldWindow(&icon));
    host = true;
    QVERIFY(chrome.trayCanHoldWindow(&icon));

    // No tray, no question.
    icon.setProperty("available", false);
    asked = 0;
    QVERIFY(!chrome.trayCanHoldWindow(&icon));
    QCOMPARE(asked, 0);

    // With no probe at all, as off Linux, a tray is a tray.
    chrome.setTrayHostProbe({});
    icon.setProperty("available", true);
    QVERIFY(chrome.trayCanHoldWindow(&icon));
}

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    // Nor the machine's platform theme, which Qt loads even under offscreen: the
    // palette tests need Qt to know nothing of light and dark unless a test says so.
    qunsetenv("QT_QPA_PLATFORMTHEME");
    // Isolate from the real app's on-disk state: never read or clobber the
    // user's configs.json / settings under the production app/org names.
    QStandardPaths::setTestModeEnabled(true);
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("QmlUiTest"));
    app.setOrganizationName(QStringLiteral("FreeTunnelTest"));
    TestQmlUi tc;
    return QTest::qExec(&tc, argc, argv);
}

#include "test_qml_ui.moc"
