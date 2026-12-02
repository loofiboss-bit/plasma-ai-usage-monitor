cmake_minimum_required(VERSION 3.16)

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION")

file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" PROJECT_VERSION_VALUE
     LIMIT_COUNT 1 REGEX "^[0-9]+\\.[0-9]+\\.[0-9]+$")
if(NOT PROJECT_VERSION_VALUE)
    message(FATAL_ERROR "VERSION must contain one MAJOR.MINOR.PATCH value")
endif()
project(plasma-ai-usage-monitor VERSION "${PROJECT_VERSION_VALUE}")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(ECM REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

# Must set before KDEInstallDirs so it uses KF6 paths (knotifications6, etc.)
set(QT_MAJOR_VERSION 6)

include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)

find_package(Qt6 REQUIRED COMPONENTS Core Qml Quick Network Sql Concurrent)
if(COMMAND qt_policy)
    qt_policy(SET QTP0001 NEW)
endif()
find_package(OpenSSL REQUIRED)
set(protobuf_MODULE_COMPATIBLE ON)
find_package(Protobuf CONFIG QUIET)
if(NOT Protobuf_FOUND)
    find_package(Protobuf REQUIRED)
endif()
find_package(Plasma REQUIRED)
find_package(KF6Wallet REQUIRED)
find_package(KF6Notifications REQUIRED)
find_package(KF6I18n REQUIRED)

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test QuickTest)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    add_test(
        NAME demo_contract
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_demo_contract.py"
    )
    add_test(
        NAME release_policy
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_release_policy.py"
    )
    add_test(
        NAME release_media
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_release_media.py"
    )
    add_test(
        NAME release_media_source_archive
        COMMAND "${CMAKE_COMMAND}" -E env
                AI_USAGE_MONITOR_MEDIA_FORCE_FILESYSTEM=1
                "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_release_media.py"
    )
    set_tests_properties(release_media release_media_source_archive
        PROPERTIES LABELS "release-candidate")
    add_test(NAME protobuf_discovery
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_protobuf_discovery.py")
    add_test(NAME subscription_evidence
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_subscription_catalog.py")
    add_test(
        NAME kcm_contracts
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_kcm_contracts.py"
    )
    add_test(
        NAME budget_catalog_contract
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_budget_catalog_contract.py" --structural-only
    )
    add_test(
        NAME wiki_docs
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/generate_wiki_docs.py" --check
    )
    add_test(
        NAME exact_tag_promotion
        COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_verify_exact_tag.sh"
    )
    add_test(
        NAME version_policy
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_version_policy.py"
    )
    add_test(
        NAME release_media_evidence
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_release_media_evidence.py"
    )
    add_test(
        NAME daily_ui_accessibility
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_daily_ui_accessibility.py"
    )
    add_test(
        NAME qml_localization
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_qml_localization.py"
    )
endif()

# Install the plasmoid package
plasma_install_package(package com.github.loofi.aiusagemonitor)

# Install KNotification event definitions
install(FILES plasma_applet_com.github.loofi.aiusagemonitor.notifyrc
        DESTINATION ${KDE_INSTALL_KNOTIFYRCDIR})

# Install the metadata icon into the icon theme so Plasma's widget explorer can
# resolve KPlugin.Icon without falling back to a generic document icon.
install(FILES assets/logo.svg
        RENAME com.github.loofi.aiusagemonitor.svg
        DESTINATION ${KDE_INSTALL_ICONDIR}/hicolor/scalable/apps)

# Install AppStream metainfo for Discover / AppStream catalogs
install(FILES com.github.loofi.aiusagemonitor.metainfo.xml
        DESTINATION ${KDE_INSTALL_METAINFODIR})

# Build the C++ QML plugin
add_subdirectory(plugin)
