# What CredentialStore needs on Linux: QtDBus always, and libsecret if it is there.
get_filename_component(FREETUNNEL_REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

function(freetunnel_network_monitor target)
    find_package(Qt6 COMPONENTS Concurrent REQUIRED)
    target_link_libraries(${target} PUBLIC Qt6::Concurrent)
    if(APPLE)
        target_sources(${target} PRIVATE ${FREETUNNEL_REPO_ROOT}/src/core/NetworkMac.mm)
        target_link_libraries(${target} PRIVATE "-framework CoreWLAN" "-framework CoreLocation" "-framework SystemConfiguration")
    elseif(WIN32)
        target_sources(${target} PRIVATE ${FREETUNNEL_REPO_ROOT}/src/core/NetworkWindows.cpp)
        target_link_libraries(${target} PRIVATE wlanapi)
    else()
        target_sources(${target} PRIVATE ${FREETUNNEL_REPO_ROOT}/src/core/NetworkLinux.cpp)
        target_link_libraries(${target} PRIVATE Qt6::DBus)
    endif()
endfunction()

macro(freetunnel_link_linux_secrets target)
    if(UNIX AND NOT APPLE)
        # Asking the session bus whether a Secret Service is on it is how the store
        # learns whether libsecret has anything to talk to (secretServiceOnSessionBus).
        find_package(Qt6 COMPONENTS DBus REQUIRED)
        target_link_libraries(${target} PRIVATE Qt6::DBus)
        find_package(PkgConfig QUIET)
        if(PkgConfig_FOUND)
            # IMPORTED_TARGET rather than the bare variables, for two reasons that
            # both bit us. It carries the library SEARCH PATH, which
            # ${LIBSECRET_LIBRARIES} alone does not — linking by bare name only
            # worked because libsecret happened to sit in the default path. And an
            # imported target's include directories count as SYSTEM, so warnings
            # and clang-tidy findings from glib's own headers stop being attributed
            # to us: with -Werror and clang-tidy set to fail on findings, glib was
            # failing our build for its own code.
            pkg_check_modules(LIBSECRET QUIET IMPORTED_TARGET libsecret-1)
        endif()
        if(LIBSECRET_FOUND)
            target_compile_definitions(${target} PRIVATE FT_HAVE_LIBSECRET)
            # secret_password_search_sync() is from libsecret 0.19, and is what
            # tells an item that is locked from one that is not there
            # (CredentialStoreLibsecret.cpp). The version pkg-config reports is
            # the sure way to know the header declares it; the code also asks the
            # header's own SECRET_CHECK_VERSION, and either is enough.
            if(LIBSECRET_VERSION VERSION_GREATER_EQUAL 0.19)
                target_compile_definitions(${target} PRIVATE FT_LIBSECRET_HAS_SEARCH)
            endif()
            target_sources(${target} PRIVATE
                ${FREETUNNEL_REPO_ROOT}/src/core/CredentialStoreLibsecret.cpp)
            target_link_libraries(${target} PRIVATE PkgConfig::LIBSECRET)
        endif()
    endif()
endmacro()
