cmake_minimum_required(VERSION 3.16)
project(FreeTunnel VERSION 1.3.4 LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 COMPONENTS Gui Qml Quick Network Svg REQUIRED)
set(TRUSTTUNNEL_REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." CACHE PATH "Path to TrustTunnelClient repository root")

# Indirect-branch tracking / shadow stack markers (CET). Harmless on CPUs without
# CET, and required for the loader to enable it on those that do. The linker marks
# an image CET-enabled only when EVERY input object carries the property, so this
# has to be a directory-wide flag rather than one target's option — and therefore
# has to be set BEFORE any target is created, because add_compile_options() only
# applies to targets declared after it. That includes QHotkey's, which
# FetchContent creates just below; this used to come after it, and QHotkey's
# objects were built without the flag.
#
# This directory is as far as it reaches. The VPN core is compiled by the
# upstream project that includes this one, and its conan dependencies by conan,
# each with flags of their own: unless their objects carry the property as well,
# the executable is not CET-marked, whatever is set here. The Linux release
# build prints what the binary ended up with.
if(UNIX AND NOT APPLE AND NOT MSVC)
    include(CheckCXXCompilerFlag)
    check_cxx_compiler_flag("-fcf-protection=full" FT_HAS_CF_PROTECTION)
    if(FT_HAS_CF_PROTECTION)
        add_compile_options(-fcf-protection=full)
    endif()
endif()

# QHotkey: cross-platform global (system-wide) hotkeys. Fetched at configure
# time; builds a small static lib linked into the app.
include(FetchContent)
set(QHOTKEY_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
# QHotkey 1.5.0 declares cmake_minimum_required(VERSION 3.1), which modern CMake
# rejects; relax the floor so its subproject configures.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
FetchContent_Declare(
    QHotkey
    GIT_REPOSITORY https://github.com/Skycoder42/QHotkey.git
    # Pinned to the immutable commit behind tag 1.5.0 (git ls-remote
    # https://github.com/Skycoder42/QHotkey 1.5.0): this code is compiled into
    # shipped builds, and a tag can be repointed by whoever owns the repo.
    GIT_TAG 34330d6ff5d2ca111c376f6d7da66be9d1817430 # 1.5.0
)
FetchContent_MakeAvailable(QHotkey)

# QWindowKit, Windows only: the frameless window's shadow, corners and Snap
# Layouts (src/app/WindowsChrome.cpp). Pin, options and the reasons for both are
# in cmake/QWindowKit.cmake, which the tests include too.
if (WIN32)
    include(${CMAKE_CURRENT_LIST_DIR}/cmake/QWindowKit.cmake)
endif ()

# No FreeTunnel commit is compiled in. There was one, FREETUNNEL_GIT_VERSION,
# that nothing read, and in CI it was not even FreeTunnel's: the client is
# copied into the upstream tree without its .git, so `git rev-parse HEAD` here
# answered with the core's commit.
set(FREETUNNEL_CORE_REF "unknown")
find_package(Git QUIET)
if (GIT_FOUND)
    # The TrustTunnel core lives in the parent (upstream) checkout. A tag on the
    # pinned commit itself names it (v1.3.0-rc.2 while the pin is a release
    # candidate, v1.3.0 once it is the release). Failing that, the nearest
    # *stable* release tag (skip beta/rc/alpha pre-releases), falling back to a
    # short commit when no stable tag is reachable. The nearest stable tag alone
    # is wrong for a release candidate: it sits on a branch that does not
    # descend from the last stable tags, and answers with an older version.
    execute_process(
        COMMAND "${GIT_EXECUTABLE}" -C "${TRUSTTUNNEL_REPO_ROOT}" describe --tags --exact-match
        OUTPUT_VARIABLE FREETUNNEL_CORE_REF
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
    )
    if (NOT FREETUNNEL_CORE_REF)
        execute_process(
            COMMAND "${GIT_EXECUTABLE}" -C "${TRUSTTUNNEL_REPO_ROOT}" describe --tags --always
                    --exclude "*beta*" --exclude "*rc*" --exclude "*alpha*" --exclude "*-dev*"
            OUTPUT_VARIABLE FREETUNNEL_CORE_REF
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET
        )
    endif()
endif()
if (NOT FREETUNNEL_CORE_REF)
    set(FREETUNNEL_CORE_REF "unknown")
endif()

# Data the Android app uses as well (data/): turned into include files here, put
# on the include path of the targets below.
include(${CMAKE_CURRENT_LIST_DIR}/cmake/SharedData.cmake)

set(APP_ICON_RC)
if (WIN32)
    set(APP_ICON_PATH "${CMAKE_CURRENT_LIST_DIR}/assets/logo.ico")
    set(APP_ICON_RC "${CMAKE_CURRENT_BINARY_DIR}/appicon.rc")
    configure_file(win/appicon.rc.in "${APP_ICON_RC}" @ONLY)
endif ()

add_executable(FreeTunnel WIN32 MACOSX_BUNDLE
    main.cpp
    src/app/AppStartup.cpp
    src/app/AppGuiMain.cpp
    src/app/AppFont.cpp
    include/app/AppFont.h
    include/app/SpeedHistory.h
    include/app/AppStartup.h
    src/app/PlatformAutoStart.cpp
    include/app/PlatformAutoStart.h
    src/app/Backend.cpp
    src/app/BackendConnect.cpp
    src/app/BackendHotkeys.cpp
    src/app/BackendUpdates.cpp
    src/app/BackendSettings.cpp
    src/app/BackendLogs.cpp
    include/app/WholeTextRendering.h
    src/app/BackendConfig.cpp
    src/app/BackendConfigCreate.cpp
    src/app/BackendConfigImport.cpp
    src/app/BackendConfigShared.cpp
    src/app/BackendConfigShared.h
    src/app/BackendSplit.cpp
    src/app/BackendProfiles.cpp
    src/app/BackendGeo.cpp
    src/core/GeoRules.cpp
    src/core/GeoListCache.cpp
    src/core/GeoListUpdater.cpp
    include/core/GeoListUpdater.h
    src/core/GeoListController.cpp
    include/core/GeoListController.h
    src/app/BackendSubscriptions.cpp
    src/app/SubscriptionController.cpp
    src/app/SubscriptionController.h
    src/app/DesktopChrome.cpp
    include/app/DesktopChrome.h
    src/app/LogModel.cpp
    include/app/LogModel.h
    include/app/Backend.h
    src/core/AppSettings.cpp
    include/core/AppSettings.h
    src/core/AppRules.cpp
    src/core/AppShortcut.cpp
    src/core/InstalledApps.cpp
    src/core/BypassRules.cpp
    include/core/BypassRules.h
    src/core/ConfigStore.cpp
    include/core/ConfigStore.h
    src/core/QrMatrix.cpp
    include/core/QrMatrix.h
    vendor/qrcodegen/qrcodegen.cpp
    vendor/qrcodegen/qrcodegen.hpp
    src/core/DeepLink.cpp
    include/core/DeepLink.h
    src/core/ConfigImport.cpp
    include/core/ConfigImport.h
    src/core/Subscription.cpp
    include/core/Subscription.h
    src/core/SubscriptionFetcher.cpp
    include/core/SubscriptionFetcher.h
    src/core/SubscriptionStore.cpp
    include/core/SubscriptionStore.h
    src/core/AppImagePath.cpp
    src/core/ConfigPaths.cpp
    include/core/ConfigPaths.h
    src/core/ControlCommand.cpp
    include/core/ControlCommand.h
    src/core/InstanceControl.cpp
    include/core/InstanceControl.h
    src/core/ConfigToml.cpp
    src/core/ConfigTomlSyntax.cpp
    src/core/ConfigTomlValues.cpp
    include/core/ConfigToml.h
    src/core/NetBind.cpp
    src/core/TunRouting.cpp
    src/core/ProcessLookup.cpp
    src/core/ProcessLookupSockets.cpp
    src/core/ProcessLookupWalk.cpp
    include/core/NetBind.h
    src/core/AppUiUtils.cpp
    include/core/AppUiUtils.h
    src/core/UpdateChecker.cpp
    src/core/UpdateStaging.cpp
    include/core/UpdateChecker.h
    src/core/VersionCompare.cpp
    include/core/VersionCompare.h
    src/core/CredentialStore.cpp
    include/core/CredentialStore.h
    src/core/ReleaseVerify.cpp
    include/core/ReleaseVerify.h
    src/vpn/qt_trusttunnel_client.cpp
    src/vpn/qt_trusttunnel_corelog.cpp
    src/vpn/qt_trusttunnel_fdwatch.cpp
    src/vpn/qt_trusttunnel_uplink.cpp
    src/vpn/qt_trusttunnel_connect.cpp
    src/vpn/qt_trusttunnel_switch.cpp
    src/vpn/qt_trusttunnel_callbacks.cpp
    src/vpn/qt_trusttunnel_events.cpp
    src/vpn/qt_trusttunnel_events.h
    src/vpn/qt_trusttunnel_platform.cpp
    src/vpn/qt_trusttunnel_platform.h
    include/vpn/qt_trusttunnel_client.h
    include/vpn/trusttunnel_tls_profiles.h
    src/vpn/vpn_helper_client.cpp
    src/vpn/vpn_helper_elevation.cpp
    include/vpn/vpn_helper_client.h
    src/vpn/vpn_helper_launch.cpp
    include/vpn/vpn_helper_launch.h
    src/vpn/vpn_helper_server.cpp
    include/vpn/vpn_helper_server.h
    assets/app.qrc
    assets/fonts/fonts.qrc
    qml.qrc
    i18n/i18n.qrc
    ${APP_ICON_RC}
)

target_compile_definitions(FreeTunnel PRIVATE
    FREETUNNEL_VERSION="${PROJECT_VERSION}"
    FREETUNNEL_CORE_REF="${FREETUNNEL_CORE_REF}"
)

if(UNIX)
    target_sources(FreeTunnel PRIVATE src/vpn/installed_helper.cpp
        src/vpn/installed_helper_policy.cpp src/vpn/installed_helper_launcher.cpp)
    target_compile_definitions(FreeTunnel PRIVATE FT_INSTALLED_HELPER)
endif()

# --- Build hardening -------------------------------------------------------
# Defense-in-depth for a process that parses untrusted network/IPC/TLV input in
# C++. Scoped to the FreeTunnel target only (PRIVATE) so the VPN core, built as a
# parent project, is unaffected. Flags are probed before use so an unusual
# toolchain (e.g. Apple clang lacking -fstack-clash-protection) just skips them.
include(CheckCXXCompilerFlag)
function(ft_add_cxx_flag_if_supported tgt flag)
    string(MAKE_C_IDENTIFIER "FT_HAS${flag}" _var)
    check_cxx_compiler_flag("${flag}" ${_var})
    if(${_var})
        target_compile_options(${tgt} PRIVATE ${flag})
    endif()
endfunction()

if(MSVC)
    target_compile_options(FreeTunnel PRIVATE /W4 /guard:cf /sdl)
    target_link_options(FreeTunnel PRIVATE /guard:cf /DYNAMICBASE /NXCOMPAT /HIGHENTROPYVA)
else()
    target_compile_options(FreeTunnel PRIVATE -Wall -Wextra)
    foreach(_f -fstack-protector-strong -Wformat -Wformat-security)
        ft_add_cxx_flag_if_supported(FreeTunnel ${_f})
    endforeach()
    # Apple clang accepts -fstack-clash-protection but no-ops it (warns per file),
    # so probe it only where it actually does something.
    if(UNIX AND NOT APPLE)
        ft_add_cxx_flag_if_supported(FreeTunnel -fstack-clash-protection)
        # Indirect-branch tracking / shadow stack markers (CET). Harmless on CPUs
        # without CET, and required for the loader to enable it on those that do.
        # The linker only marks the image as CET-enabled when EVERY input object
        # carries the property, so this has to reach the whole compile, not just
        # this target's own sources.
        # Set at the top of this file, before any target exists — see the note there.
        # add_compile_options() only reaches targets created after it runs, and
        # FreeTunnel is created long before this block, so putting it here reached
        # nothing at all: the flag was probed, reported as supported, and dropped.
    endif()
    # _FORTIFY_SOURCE only does anything in an optimizing build, and redefining it
    # (some distros pre-define it) warns — so undefine first, optimized configs only.
    # Level 3 adds the dynamic-size object checks level 2 can't do; fall back to
    # 2 on toolchains that don't know it (probe compiles with -Werror).
    set(_ft_fortify 2)
    check_cxx_compiler_flag("-Werror -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=3" FT_HAS_FORTIFY3)
    if(FT_HAS_FORTIFY3 AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
        # Any compiler takes =3; it is glibc that decides, and before 2.33 (or with
        # a compiler it does not trust with it) it quietly makes it 2. The Linux
        # release is built on glibc 2.31, so ask glibc what it did, and have the log
        # say the level that is really in the binary.
        include(CheckCXXSourceCompiles)
        set(CMAKE_REQUIRED_FLAGS "-O2 -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=3")
        check_cxx_source_compiles("#include <cstring>
#if !defined(__USE_FORTIFY_LEVEL) || __USE_FORTIFY_LEVEL < 3
#error _FORTIFY_SOURCE=3 is not in effect with this C library
#endif
int main() { return 0; }" FT_GLIBC_FORTIFY3)
        unset(CMAKE_REQUIRED_FLAGS)
        if(NOT FT_GLIBC_FORTIFY3)
            set(FT_HAS_FORTIFY3 OFF)
        endif()
    endif()
    if(FT_HAS_FORTIFY3)
        set(_ft_fortify 3)
    endif()
    message(STATUS "FreeTunnel: _FORTIFY_SOURCE=${_ft_fortify} in optimized builds")
    target_compile_options(FreeTunnel PRIVATE
        $<$<NOT:$<CONFIG:Debug>>:-U_FORTIFY_SOURCE>
        $<$<NOT:$<CONFIG:Debug>>:-D_FORTIFY_SOURCE=${_ft_fortify}>)
    if(UNIX AND NOT APPLE)
        # Full RELRO + non-executable stack on Linux.
        target_link_options(FreeTunnel PRIVATE LINKER:-z,relro LINKER:-z,now LINKER:-z,noexecstack)
    endif()
endif()
# Position-independent executable (explicit; default on macOS, enforced on Linux).
set_target_properties(FreeTunnel PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_include_directories(FreeTunnel PRIVATE
    include
    include/app
    include/core
    include/vpn
)

# The client must be built from inside the TrustTunnelClient tree, where the
# `vpnlibs_trusttunnel` target is defined (see .github/workflows/build.yml).
if (NOT TARGET vpnlibs_trusttunnel)
    message(FATAL_ERROR
        "vpnlibs_trusttunnel target not found.\n"
        "Build FreeTunnel from inside the TrustTunnel/TrustTunnelClient tree "
        "(this directory injected as a subdirectory of the core's root CMake), "
        "so the VPN core library is available to link against.")
endif()
target_link_libraries(FreeTunnel PRIVATE Qt6::Gui Qt6::Qml Qt6::Quick Qt6::Network Qt6::Svg QHotkey::QHotkey vpnlibs_trusttunnel)
include(${CMAKE_CURRENT_LIST_DIR}/cmake/FreetunnelDeps.cmake)
freetunnel_network_monitor(FreeTunnel)
freetunnel_link_linux_secrets(FreeTunnel)
target_include_directories(FreeTunnel PRIVATE
    ${TRUSTTUNNEL_REPO_ROOT}/trusttunnel/include
    ${TRUSTTUNNEL_REPO_ROOT}/common/include
    ${TRUSTTUNNEL_REPO_ROOT}/core/include
    ${TRUSTTUNNEL_REPO_ROOT}/net/include
    ${TRUSTTUNNEL_REPO_ROOT}/tcpip/include
)

set_target_properties(FreeTunnel PROPERTIES
    OUTPUT_NAME "FreeTunnel"
    MACOSX_BUNDLE_BUNDLE_NAME "FreeTunnel"
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.freetunnel.app"
    MACOSX_BUNDLE_ICON_FILE "logo"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    # Custom Info.plist adds CFBundleURLTypes so macOS routes freetunnel:// and
    # tt:// links to the app (delivered as QFileOpenEvent).
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_LIST_DIR}/macos/Info.plist.in"
)

if (WIN32)
    # The GUI runs as the normal user (asInvoker, the default). Only the helper
    # process is elevated: through the helper service the installer registers
    # (src/vpn/vpn_helper_service_win.cpp; advapi32 for the service API), or,
    # without one, on demand via ShellExecuteEx "runas", which needs shell32 for
    # ShellExecuteExW.
    # iphlpapi: GetExtendedTcpTable/GetExtendedUdpTable, which is how per-app
    # split tunnelling finds the process behind a connection on Windows.
    # ole32/uuid: IShellLink, which is how a dropped .lnk is followed to its target.
    target_link_libraries(FreeTunnel PRIVATE shell32 advapi32 iphlpapi ole32 uuid)
    target_sources(FreeTunnel PRIVATE src/app/WindowsChrome.cpp include/app/WindowsChrome.h
                                      src/vpn/vpn_helper_service_win.cpp)
    target_link_libraries(FreeTunnel PRIVATE QWindowKit::Quick)
    target_compile_definitions(FreeTunnel PRIVATE FT_HAVE_QWINDOWKIT)
endif()

# Linux: the desktop's title-bar settings come over the settings portal (QtDBus),
# and a right-click on our title bar asks the window manager for its window menu
# with an X11 client message (xcb). See src/app/DesktopChrome.cpp.
if (UNIX AND NOT APPLE)
    find_package(Qt6 COMPONENTS DBus REQUIRED)
    target_sources(FreeTunnel PRIVATE src/app/DesktopChromeLinux.cpp src/app/DesktopChromeLinux.h)
    target_link_libraries(FreeTunnel PRIVATE Qt6::DBus xcb)
endif ()

# OpenSSL for in-app Ed25519 verification (UpdateChecker). On Linux the VPN
# core links Conan BoringSSL statically; FindOpenSSL would pick distro libcrypto
# and break HTTP/3 builds (ECH/HPKE live in BoringSSL libssl.a, not in a distro's
# OpenSSL). macOS/Windows use the system/Homebrew/MSVC package explicitly.
if (UNIX AND NOT APPLE)
    if (NOT DISABLE_HTTP3)
        # Conan's boringssl package exposes the OpenSSL::SSL/Crypto targets; the
        # find_package used to happen transitively via quiche, which upstream
        # dropped, so ask for it ourselves (resolved from the conan generators
        # dir, not the distro OpenSSL).
        if (NOT TARGET OpenSSL::SSL)
            find_package(OpenSSL REQUIRED)
        endif ()
        # Upstream lists libcrypto before libssl; ECH needs libssl→libcrypto refs.
        target_link_options(FreeTunnel PRIVATE "LINKER:--start-group")
        target_link_libraries(FreeTunnel PRIVATE OpenSSL::SSL OpenSSL::Crypto)
        target_link_options(FreeTunnel PRIVATE "LINKER:--end-group")
        # Linked, so required: ReleaseVerify.cpp refuses to compile without the
        # headers rather than quietly building an updater that verifies nothing.
        # The release container has no distro OpenSSL, so these come only from
        # the conan targets above.
        target_compile_definitions(FreeTunnel PRIVATE FT_REQUIRE_OPENSSL)
    endif ()
    if (NOT OpenSSL_FOUND AND NOT TARGET OpenSSL::Crypto)
        # The HTTP/3-off path is the documented local dev build (CONTRIBUTING),
        # not something we ship, so it stays buildable without OpenSSL — but
        # say so, because the only other symptom is an updater that rejects
        # every release as unsigned.
        message(WARNING
            "Building without OpenSSL: in-app update signature verification will "
            "be inert (verifyEd25519Signature() always returns false). Fine for a "
            "local build, never for one you distribute.")
    endif ()
else ()
    # REQUIRED, not QUIET. macOS and Windows are release platforms — together
    # most of the downloads — and this used to be optional, which meant a build
    # machine without OpenSSL produced a perfectly healthy-looking binary whose
    # updater silently rejected every update forever. Nothing caught it: the
    # tests that exercise signature verification are compiled out by the same
    # __has_include that disables the feature, so they disappear precisely when
    # they would have fired. Fail the configure instead.
    find_package(OpenSSL REQUIRED)
    target_link_libraries(FreeTunnel PRIVATE OpenSSL::Crypto)
    # And the headers with it (see the Linux branch).
    target_compile_definitions(FreeTunnel PRIVATE FT_REQUIRE_OPENSSL)
endif ()

if (APPLE)
    # Place macOS icon into the bundle Resources dir
    set_source_files_properties(assets/logo.icns PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")
    target_sources(FreeTunnel PRIVATE assets/logo.icns)
    # Unified title bar (transparent bar + full-size content) needs a tiny bit of
    # Objective-C++ talking to AppKit.
    target_sources(FreeTunnel PRIVATE src/app/MacWindow.mm include/app/MacWindow.h
                                      src/app/DesktopChromeMac.mm src/app/DesktopChromeMac.h)
    target_link_libraries(FreeTunnel PRIVATE "-framework AppKit" "-framework Security")
endif()

# Data in Contents/MacOS is treated as nested code by codesign. Keep it
# in Resources so the bundle signature also survives a portable tar archive.
if(APPLE)
    set(asset_dir "$<TARGET_BUNDLE_CONTENT_DIR:FreeTunnel>/Resources/assets")
else()
    set(asset_dir "$<TARGET_FILE_DIR:FreeTunnel>/assets")
endif()
add_custom_command(TARGET FreeTunnel POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${asset_dir}"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_LIST_DIR}/assets/logo.png
        "${asset_dir}/logo.png"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TRUSTTUNNEL_REPO_ROOT}/LICENSE
        "${asset_dir}/LICENSE"
)

# Lightweight, core-independent unit tests (off by default; the standalone
# tests/CMakeLists.txt is what CI builds directly).
option(BUILD_FREETUNNEL_TESTS "Build FreeTunnel unit tests" OFF)
if (BUILD_FREETUNNEL_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
