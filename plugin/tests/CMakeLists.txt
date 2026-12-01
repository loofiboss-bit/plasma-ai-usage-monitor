set(TEST_USAGE_DB_SRC
    ${CMAKE_SOURCE_DIR}/plugin/analystquery.cpp
    ${CMAKE_SOURCE_DIR}/plugin/forecastcontract.cpp
    ${CMAKE_SOURCE_DIR}/plugin/usagedatabase.cpp
    ${CMAKE_SOURCE_DIR}/plugin/budgetpolicyschema.cpp
)

set(TEST_BUDGET_POLICY_SRC
    ${CMAKE_SOURCE_DIR}/plugin/billingcycleresolver.cpp
    ${CMAKE_SOURCE_DIR}/plugin/budgetpolicyschema.cpp
    ${CMAKE_SOURCE_DIR}/plugin/budgetpolicyrepository.cpp
    ${CMAKE_SOURCE_DIR}/plugin/budgetpolicymodel.cpp
    ${CMAKE_SOURCE_DIR}/plugin/currencyminorunits.cpp
)

set(TEST_CATALOG_SRC
    ${CMAKE_SOURCE_DIR}/plugin/costengine.cpp
    ${CMAKE_SOURCE_DIR}/plugin/catalogloader.cpp
    ${CMAKE_SOURCE_DIR}/plugin/providerpricingcatalog.cpp
    ${CMAKE_SOURCE_DIR}/plugin/subscriptionplancatalog.cpp
)

set(TEST_PROVIDER_SRC
    ${TEST_CATALOG_SRC}
    ${CMAKE_SOURCE_DIR}/plugin/providerbackend.cpp
    ${CMAKE_SOURCE_DIR}/plugin/openaicompatibleprovider.cpp
    ${CMAKE_SOURCE_DIR}/plugin/openaiprovider.cpp
    ${CMAKE_SOURCE_DIR}/plugin/scopebreakdownquery.cpp
    ${CMAKE_SOURCE_DIR}/plugin/currencyminorunits.cpp
    ${CMAKE_SOURCE_DIR}/plugin/azureopenaiprovider.cpp
    ${CMAKE_SOURCE_DIR}/plugin/anthropicadminparser.cpp
    ${CMAKE_SOURCE_DIR}/plugin/anthropicprovider.cpp
    ${CMAKE_SOURCE_DIR}/plugin/cohereprovider.cpp
    ${CMAKE_SOURCE_DIR}/plugin/deepseekprovider.cpp
    ${CMAKE_SOURCE_DIR}/plugin/googleprovider.cpp
    ${CMAKE_SOURCE_DIR}/plugin/googleveoprovider.cpp
    ${CMAKE_SOURCE_DIR}/plugin/groqprovider.cpp
    ${CMAKE_SOURCE_DIR}/plugin/mistralprovider.cpp
    ${CMAKE_SOURCE_DIR}/plugin/ollamacloudprovider.cpp
    ${CMAKE_SOURCE_DIR}/plugin/openrouterprovider.cpp
    ${CMAKE_SOURCE_DIR}/plugin/togetherprovider.cpp
    ${CMAKE_SOURCE_DIR}/plugin/xaiprovider.cpp
)

set(TEST_SUBSCRIPTION_SRC
    ${TEST_CATALOG_SRC}
    ${CMAKE_SOURCE_DIR}/plugin/subscriptiontoolbackend.cpp
    ${CMAKE_SOURCE_DIR}/plugin/localactivitymonitorbase.cpp
    ${CMAKE_SOURCE_DIR}/plugin/claudecodemonitor.cpp
    ${CMAKE_SOURCE_DIR}/plugin/codexclimonitor.cpp
    ${CMAKE_SOURCE_DIR}/plugin/copilotmonitor.cpp
    ${CMAKE_SOURCE_DIR}/plugin/cursormonitor.cpp
    ${CMAKE_SOURCE_DIR}/plugin/windsurfmonitor.cpp
    ${CMAKE_SOURCE_DIR}/plugin/jetbrainsaimonitor.cpp
)

set(TEST_PROVIDER_BACKEND_ONLY_SRC
    ${TEST_CATALOG_SRC}
    ${CMAKE_SOURCE_DIR}/plugin/providerbackend.cpp
)

set(TEST_SUBTOOL_ONLY_SRC
    ${TEST_CATALOG_SRC}
    ${CMAKE_SOURCE_DIR}/plugin/subscriptiontoolbackend.cpp
    ${CMAKE_SOURCE_DIR}/plugin/localactivitymonitorbase.cpp
)

set(TEST_INTEGRATION_SRC
    ${CMAKE_SOURCE_DIR}/plugin/localmetricsserver.cpp
    ${CMAKE_SOURCE_DIR}/plugin/webhooknotifier.cpp
    ${CMAKE_SOURCE_DIR}/plugin/analystquery.cpp
    ${CMAKE_SOURCE_DIR}/plugin/forecastcontract.cpp
    ${CMAKE_SOURCE_DIR}/plugin/usagedatabase.cpp
    ${CMAKE_SOURCE_DIR}/plugin/budgetpolicyschema.cpp
    ${CMAKE_SOURCE_DIR}/plugin/awssigv4signer.cpp
)

set(TEST_UPDATECHECKER_SRC
    ${CMAKE_SOURCE_DIR}/plugin/updatechecker.cpp
)

# --- Forecast Contract v1 ---
add_executable(test_forecastcontract
    test_forecastcontract.cpp
    ${CMAKE_SOURCE_DIR}/plugin/forecastcontract.cpp
)

target_include_directories(test_forecastcontract
    PRIVATE ${CMAKE_SOURCE_DIR}/plugin
)

target_link_libraries(test_forecastcontract
    PRIVATE Qt6::Core Qt6::Test
)

add_test(NAME forecastcontract COMMAND test_forecastcontract)

add_executable(test_budgetpacingquery
    test_budgetpacingquery.cpp
    ${CMAKE_SOURCE_DIR}/plugin/forecastcontract.cpp
    ${CMAKE_SOURCE_DIR}/plugin/billingcycleresolver.cpp
    ${CMAKE_SOURCE_DIR}/plugin/currencyminorunits.cpp
    ${CMAKE_SOURCE_DIR}/plugin/budgetpacingquery.cpp
    ${CMAKE_SOURCE_DIR}/plugin/budgetobservationquery.cpp
)
target_include_directories(test_budgetpacingquery PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(test_budgetpacingquery PRIVATE Qt6::Core Qt6::Test Qt6::Sql)
add_test(NAME budgetpacingquery COMMAND test_budgetpacingquery)

add_executable(test_budgetpolicyrepository
    test_budgetpolicyrepository.cpp
    ${TEST_BUDGET_POLICY_SRC}
)
target_include_directories(test_budgetpolicyrepository PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(test_budgetpolicyrepository PRIVATE Qt6::Core Qt6::Test Qt6::Sql)
add_test(NAME budgetpolicyrepository COMMAND test_budgetpolicyrepository)

# --- Deterministic asynchronous runway engine ---
add_executable(test_runwayquery
    test_runwayquery.cpp
    ${CMAKE_SOURCE_DIR}/plugin/forecastcontract.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quotarunwayquery.cpp
    ${CMAKE_SOURCE_DIR}/plugin/runwayquery.cpp
    ${CMAKE_SOURCE_DIR}/plugin/guardrailmodel.cpp
    ${CMAKE_SOURCE_DIR}/plugin/billingcycleresolver.cpp
    ${CMAKE_SOURCE_DIR}/plugin/currencyminorunits.cpp
    ${CMAKE_SOURCE_DIR}/plugin/budgetpacingquery.cpp
    ${CMAKE_SOURCE_DIR}/plugin/budgetobservationquery.cpp
)

target_include_directories(test_runwayquery
    PRIVATE ${CMAKE_SOURCE_DIR}/plugin
)

target_link_libraries(test_runwayquery
    PRIVATE Qt6::Core Qt6::Test Qt6::Sql Qt6::Concurrent KF6::I18n
)

add_test(NAME runwayquery COMMAND test_runwayquery)
set_tests_properties(runwayquery PROPERTIES TIMEOUT 30)

# --- Provider-supported scope breakdowns ---
add_executable(test_scopebreakdownquery
    test_scopebreakdownquery.cpp
    ${CMAKE_SOURCE_DIR}/plugin/scopebreakdownquery.cpp
    ${CMAKE_SOURCE_DIR}/plugin/currencyminorunits.cpp
)

target_include_directories(test_scopebreakdownquery
    PRIVATE ${CMAKE_SOURCE_DIR}/plugin
)

target_link_libraries(test_scopebreakdownquery
    PRIVATE Qt6::Core Qt6::Test
)

add_test(NAME scopebreakdownquery COMMAND test_scopebreakdownquery)

add_executable(test_localsessionparser
    test_localsessionparser.cpp
    ${CMAKE_SOURCE_DIR}/plugin/localsessionparser.cpp
)
target_include_directories(test_localsessionparser PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(test_localsessionparser PRIVATE Qt6::Core Qt6::Test)
add_test(NAME localsessionparser COMMAND test_localsessionparser)

add_executable(test_localsessionschema
    test_localsessionschema.cpp
    ${CMAKE_SOURCE_DIR}/plugin/budgetpolicyschema.cpp
)
target_include_directories(test_localsessionschema PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(test_localsessionschema PRIVATE Qt6::Core Qt6::Test Qt6::Sql)
add_test(NAME localsessionschema COMMAND test_localsessionschema)

add_executable(test_localsessionmodel
    test_localsessionmodel.cpp
    ${CMAKE_SOURCE_DIR}/plugin/localsessionmodel.cpp
    ${CMAKE_SOURCE_DIR}/plugin/sessionquery.cpp
    ${CMAKE_SOURCE_DIR}/plugin/localsessionparser.cpp
    ${CMAKE_SOURCE_DIR}/plugin/budgetpolicyschema.cpp
)
target_include_directories(test_localsessionmodel PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(test_localsessionmodel PRIVATE Qt6::Core Qt6::Test Qt6::Sql Qt6::Concurrent)
add_test(NAME localsessionmodel COMMAND test_localsessionmodel)

# --- UsageDatabase series test ---
add_executable(test_usagedatabase_series
    test_usagedatabase_series.cpp
    ${TEST_USAGE_DB_SRC}
)

target_include_directories(test_usagedatabase_series
    PRIVATE ${CMAKE_SOURCE_DIR}/plugin
)

target_link_libraries(test_usagedatabase_series
    PRIVATE Qt6::Core Qt6::Test Qt6::Sql Qt6::Concurrent
)

add_test(NAME usagedatabase_series COMMAND test_usagedatabase_series)

# --- Unified retained history contract test ---
add_executable(test_history_contract
    test_history_contract.cpp
    ${TEST_USAGE_DB_SRC}
)

target_include_directories(test_history_contract
    PRIVATE ${CMAKE_SOURCE_DIR}/plugin
)

target_link_libraries(test_history_contract
    PRIVATE Qt6::Core Qt6::Test Qt6::Sql Qt6::Concurrent
)

add_test(NAME history_contract COMMAND test_history_contract)
set_tests_properties(history_contract PROPERTIES TIMEOUT 30)

# --- History mapping regression test ---
add_executable(test_history_mapping_regression
    test_history_mapping_regression.cpp
    ${TEST_USAGE_DB_SRC}
)

target_include_directories(test_history_mapping_regression
    PRIVATE ${CMAKE_SOURCE_DIR}/plugin
)

target_link_libraries(test_history_mapping_regression
    PRIVATE Qt6::Core Qt6::Test Qt6::Sql Qt6::Concurrent
)

add_test(NAME history_mapping_regression COMMAND test_history_mapping_regression)

# --- Providers mocked HTTP test (from remote) ---
add_executable(test_providers_mocked_http
    test_providers_mocked_http.cpp
    ${TEST_PROVIDER_SRC}
)

target_include_directories(test_providers_mocked_http
    PRIVATE ${CMAKE_SOURCE_DIR}/plugin
)

target_link_libraries(test_providers_mocked_http
    PRIVATE Qt6::Core Qt6::Test Qt6::Network KF6::I18n
)

add_test(NAME providers_mocked_http COMMAND test_providers_mocked_http)

add_executable(test_anthropicadminparser
    test_anthropicadminparser.cpp
    ${CMAKE_SOURCE_DIR}/plugin/anthropicadminparser.cpp
)
target_include_directories(test_anthropicadminparser
    PRIVATE ${CMAKE_SOURCE_DIR}/plugin
)
target_link_libraries(test_anthropicadminparser
    PRIVATE Qt6::Core Qt6::Test KF6::I18n
)
add_test(NAME anthropicadminparser COMMAND test_anthropicadminparser)

# --- Subscription tools test (from remote) ---
add_executable(test_subscription_tools
    test_subscription_tools.cpp
    ${TEST_SUBSCRIPTION_SRC}
)

target_include_directories(test_subscription_tools
    PRIVATE ${CMAKE_SOURCE_DIR}/plugin
)

target_link_libraries(test_subscription_tools
    PRIVATE Qt6::Core Qt6::Test Qt6::Network Qt6::Concurrent KF6::I18n
)

add_test(NAME subscription_tools COMMAND test_subscription_tools)

add_executable(test_codexlocalauth
    test_codexlocalauth.cpp
    ${TEST_CATALOG_SRC}
    ${CMAKE_SOURCE_DIR}/plugin/subscriptiontoolbackend.cpp
    ${CMAKE_SOURCE_DIR}/plugin/localactivitymonitorbase.cpp
    ${CMAKE_SOURCE_DIR}/plugin/codexclimonitor.cpp
)
target_include_directories(test_codexlocalauth PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(test_codexlocalauth
    PRIVATE Qt6::Core Qt6::Test Qt6::Network Qt6::Concurrent KF6::I18n
)
add_test(NAME codexlocalauth COMMAND test_codexlocalauth)

add_executable(test_antigravitymonitor
    test_antigravitymonitor.cpp
    ${TEST_CATALOG_SRC}
    ${CMAKE_SOURCE_DIR}/plugin/subscriptiontoolbackend.cpp
    ${CMAKE_SOURCE_DIR}/plugin/antigravitymonitor.cpp
)
target_include_directories(test_antigravitymonitor PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(test_antigravitymonitor
    PRIVATE Qt6::Core Qt6::Test Qt6::Network Qt6::Concurrent KF6::I18n antigravityprotocol
)
add_test(NAME antigravitymonitor COMMAND test_antigravitymonitor)

# --- ProviderBackend unit test ---
add_executable(test_providerbackend
    test_providerbackend.cpp
    ${TEST_PROVIDER_BACKEND_ONLY_SRC}
)

target_include_directories(test_providerbackend
    PRIVATE ${CMAKE_SOURCE_DIR}/plugin
)

target_link_libraries(test_providerbackend
    PRIVATE Qt6::Core Qt6::Test Qt6::Network
)

add_test(NAME providerbackend COMMAND test_providerbackend)

add_executable(test_secretsmanager
    test_secretsmanager.cpp
    ${CMAKE_SOURCE_DIR}/plugin/secretsmanager.cpp
)
target_include_directories(test_secretsmanager PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(test_secretsmanager PRIVATE Qt6::Core Qt6::Test KF6::Wallet)
add_test(NAME secretsmanager COMMAND test_secretsmanager)

add_executable(test_secretchangeset_qml
    test_secretchangeset_qml.cpp
)
target_link_libraries(test_secretchangeset_qml PRIVATE Qt6::QuickTest)
add_test(
    NAME secretchangeset_qml
    COMMAND test_secretchangeset_qml
            -input "${CMAKE_CURRENT_SOURCE_DIR}/qml"
            -platform offscreen
)

add_executable(test_dependencybootstrap_qml
    test_dependencybootstrap_qml.cpp
)
target_link_libraries(test_dependencybootstrap_qml PRIVATE Qt6::QuickTest)
add_test(
    NAME dependencybootstrap_qml
    COMMAND test_dependencybootstrap_qml
            -input "${CMAKE_CURRENT_SOURCE_DIR}/qml/bootstrap"
            -platform offscreen
)

add_executable(test_guidedsetup_qml
    test_guidedsetup_qml.cpp
)
target_link_libraries(test_guidedsetup_qml PRIVATE Qt6::QuickTest)
add_test(
    NAME guidedsetup_qml
    COMMAND test_guidedsetup_qml
            -input "${CMAKE_CURRENT_SOURCE_DIR}/qml/onboarding"
            -platform offscreen
)

add_executable(test_providersettings_qml
    test_providersettings_qml.cpp
)

add_executable(test_budgetui_qml
    test_budgetui_qml.cpp
)
target_link_libraries(test_budgetui_qml PRIVATE Qt6::QuickTest)
foreach(scale IN ITEMS 1 1.25 1.4 1.5 2)
    string(REPLACE "." "_" scale_label "${scale}")
    set(test_name "budgetui_scale_${scale_label}_qml")
    add_test(
        NAME "${test_name}"
        COMMAND test_budgetui_qml
                -input "${CMAKE_CURRENT_SOURCE_DIR}/qml/budgetui"
                -platform offscreen
    )
    set_tests_properties("${test_name}" PROPERTIES
        ENVIRONMENT
            "QT_SCALE_FACTOR=${scale};QML_IMPORT_PATH=${CMAKE_BINARY_DIR}/plugin;QML2_IMPORT_PATH=${CMAKE_BINARY_DIR}/plugin"
    )
endforeach()

foreach(theme IN ITEMS light dark high_contrast)
    if(theme STREQUAL "light")
        set(color_scheme "/usr/share/color-schemes/BreezeLight.colors")
    elseif(theme STREQUAL "dark")
        set(color_scheme "/usr/share/color-schemes/BreezeDark.colors")
    else()
        set(color_scheme "${CMAKE_SOURCE_DIR}/scripts/fixtures/accessibility/HighContrast.colors")
    endif()
    set(test_name "budgetui_theme_${theme}_qml")
    add_test(
        NAME "${test_name}"
        COMMAND test_budgetui_qml
                -input "${CMAKE_CURRENT_SOURCE_DIR}/qml/budgetui"
                -platform offscreen
    )
    set_tests_properties("${test_name}" PROPERTIES
        ENVIRONMENT
            "KDE_COLOR_SCHEME_PATH=${color_scheme};QML_IMPORT_PATH=${CMAKE_BINARY_DIR}/plugin;QML2_IMPORT_PATH=${CMAKE_BINARY_DIR}/plugin"
    )
endforeach()
target_link_libraries(test_providersettings_qml PRIVATE Qt6::QuickTest)
add_test(
    NAME providersettings_qml
    COMMAND test_providersettings_qml
            -input "${CMAKE_CURRENT_SOURCE_DIR}/qml/settings"
            -platform offscreen
)

add_executable(test_overview_qml
    test_overview_qml.cpp
)
target_link_libraries(test_overview_qml PRIVATE Qt6::QuickTest)
add_test(
    NAME overview_qml
    COMMAND test_overview_qml
            -input "${CMAKE_CURRENT_SOURCE_DIR}/qml/overview"
            -platform offscreen
)

add_executable(test_dailytruth_qml
    test_dailytruth_qml.cpp
)
target_link_libraries(test_dailytruth_qml PRIVATE Qt6::QuickTest)
add_test(
    NAME dailytruth_qml
    COMMAND test_dailytruth_qml
            -input "${CMAKE_CURRENT_SOURCE_DIR}/qml/dailytruth"
            -platform offscreen
)

add_executable(test_dailycontrol_qml
    test_dailycontrol_qml.cpp
)
target_link_libraries(test_dailycontrol_qml PRIVATE Qt6::QuickTest)
add_test(
    NAME dailycontrol_qml
    COMMAND test_dailycontrol_qml
            -input "${CMAKE_CURRENT_SOURCE_DIR}/qml/dailycontrol"
            -platform offscreen
)

add_executable(test_runway_qml
    test_runway_qml.cpp
)
target_link_libraries(test_runway_qml PRIVATE Qt6::QuickTest)
add_test(
    NAME runway_qml
    COMMAND test_runway_qml
            -input "${CMAKE_CURRENT_SOURCE_DIR}/qml/runway"
            -platform offscreen
)

add_executable(test_notifications_qml
    test_notifications_qml.cpp
)
target_link_libraries(test_notifications_qml PRIVATE Qt6::QuickTest)
add_test(
    NAME notifications_qml
    COMMAND test_notifications_qml
            -input "${CMAKE_CURRENT_SOURCE_DIR}/qml/notifications"
            -platform offscreen
)

add_executable(test_history_qml
    test_history_qml.cpp
)
target_link_libraries(test_history_qml PRIVATE Qt6::QuickTest)
add_test(
    NAME history_qml
    COMMAND test_history_qml
            -input "${CMAKE_CURRENT_SOURCE_DIR}/qml/history"
            -platform offscreen
)

add_executable(test_phase6_qml
    test_phase6_qml.cpp
)
target_link_libraries(test_phase6_qml PRIVATE Qt6::QuickTest)
add_test(
    NAME phase6_qml
    COMMAND test_phase6_qml
            -input "${CMAKE_CURRENT_SOURCE_DIR}/qml/phase6"
            -platform offscreen
)

add_executable(test_phase7_qml
    test_phase7_qml.cpp
)

add_executable(test_codexscheduling_qml
    test_codexscheduling_qml.cpp
)
target_link_libraries(test_codexscheduling_qml PRIVATE Qt6::QuickTest)
add_test(
    NAME codexscheduling_qml
    COMMAND test_codexscheduling_qml
            -input "${CMAKE_CURRENT_SOURCE_DIR}/qml/codexscheduling"
            -platform offscreen
)
target_link_libraries(test_phase7_qml PRIVATE Qt6::QuickTest)
add_test(
    NAME phase7_qml
    COMMAND test_phase7_qml
            -input "${CMAKE_CURRENT_SOURCE_DIR}/qml/phase7"
            -platform offscreen
)

set(QML_TEST_NAMES
    secretchangeset_qml
    dependencybootstrap_qml
    guidedsetup_qml
    providersettings_qml
    overview_qml
    dailytruth_qml
    dailycontrol_qml
    runway_qml
    notifications_qml
    history_qml
    phase6_qml
    phase7_qml
    codexscheduling_qml
)
set_tests_properties(${QML_TEST_NAMES} PROPERTIES
    ENVIRONMENT
        "QML_IMPORT_PATH=${CMAKE_BINARY_DIR}/plugin;QML2_IMPORT_PATH=${CMAKE_BINARY_DIR}/plugin;LC_ALL=C.UTF-8"
)

set(QML_TEST_TARGETS
    test_secretchangeset_qml
    test_dependencybootstrap_qml
    test_guidedsetup_qml
    test_providersettings_qml
    test_budgetui_qml
    test_overview_qml
    test_dailytruth_qml
    test_dailycontrol_qml
    test_runway_qml
    test_notifications_qml
    test_history_qml
    test_phase6_qml
    test_phase7_qml
    test_codexscheduling_qml
)
foreach(qml_test_target IN LISTS QML_TEST_TARGETS)
    add_dependencies(${qml_test_target} aiusagemonitorplugin)
    target_sources(${qml_test_target} PRIVATE qmltestsetup.h)
    target_link_libraries(${qml_test_target} PRIVATE Qt6::Qml KF6::I18nQml)
endforeach()

add_executable(test_refreshscheduler
    test_refreshscheduler.cpp
    ${CMAKE_SOURCE_DIR}/plugin/refreshschedulermodel.cpp
)
target_include_directories(test_refreshscheduler PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(test_refreshscheduler PRIVATE Qt6::Core Qt6::Test Qt6::Network)
add_test(NAME refreshscheduler COMMAND test_refreshscheduler)

# --- SubscriptionToolBackend unit test ---
add_executable(test_subscriptiontoolbackend
    test_subscriptiontoolbackend.cpp
    ${TEST_SUBTOOL_ONLY_SRC}
)

target_include_directories(test_subscriptiontoolbackend
    PRIVATE ${CMAKE_SOURCE_DIR}/plugin
)

target_link_libraries(test_subscriptiontoolbackend
    PRIVATE Qt6::Core Qt6::Test Qt6::Network Qt6::Concurrent
)

add_test(NAME subscriptiontoolbackend COMMAND test_subscriptiontoolbackend)

# --- Catalog loader tests ---
add_executable(test_catalogs
    test_catalogs.cpp
    ${TEST_CATALOG_SRC}
)

target_include_directories(test_catalogs
    PRIVATE ${CMAKE_SOURCE_DIR}/plugin
)

target_link_libraries(test_catalogs
    PRIVATE Qt6::Core Qt6::Test
)

add_test(NAME catalogs COMMAND test_catalogs)

# --- Signed catalog feed and atomic activation ---
add_executable(test_catalogupdater
    test_catalogupdater.cpp
    ${CMAKE_SOURCE_DIR}/plugin/catalogupdater.cpp
)
target_include_directories(test_catalogupdater PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_compile_definitions(test_catalogupdater PRIVATE
    CATALOG_UPDATER_TEST_PUBLIC_KEY_HEX="d75a980182b10ab7d54bfed3c964073a0ee172f3daa62325af021a68f707511a"
)
target_link_libraries(test_catalogupdater PRIVATE Qt6::Core Qt6::Test Qt6::Network OpenSSL::Crypto)
add_test(NAME catalogupdater COMMAND test_catalogupdater)

add_executable(test_providermanager
    test_providermanager.cpp
    ${TEST_CATALOG_SRC}
    ${CMAKE_SOURCE_DIR}/plugin/providerbackend.cpp
    ${CMAKE_SOURCE_DIR}/plugin/descriptorprovider.cpp
    ${CMAKE_SOURCE_DIR}/plugin/providermanager.cpp
)
target_include_directories(test_providermanager PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(test_providermanager PRIVATE Qt6::Core Qt6::Test Qt6::Network KF6::I18n)
add_test(NAME providermanager COMMAND test_providermanager)

add_executable(test_sourcereadinessmodel
    test_sourcereadinessmodel.cpp
    ${TEST_CATALOG_SRC}
    ${CMAKE_SOURCE_DIR}/plugin/providerbackend.cpp
    ${CMAKE_SOURCE_DIR}/plugin/subscriptiontoolbackend.cpp
    ${CMAKE_SOURCE_DIR}/plugin/sourcereadinessmodel.cpp
)
target_include_directories(test_sourcereadinessmodel PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(test_sourcereadinessmodel PRIVATE Qt6::Core Qt6::Test Qt6::Network KF6::I18n)
add_test(NAME sourcereadinessmodel COMMAND test_sourcereadinessmodel)

add_executable(test_dailystatemodel
    test_dailystatemodel.cpp
    ${TEST_CATALOG_SRC}
    ${CMAKE_SOURCE_DIR}/plugin/providerbackend.cpp
    ${CMAKE_SOURCE_DIR}/plugin/subscriptiontoolbackend.cpp
    ${CMAKE_SOURCE_DIR}/plugin/sourcereadinessmodel.cpp
    ${CMAKE_SOURCE_DIR}/plugin/dailystatemodel.cpp
    ${CMAKE_SOURCE_DIR}/plugin/sourcedetailmodel.cpp
    ${CMAKE_SOURCE_DIR}/plugin/scopebreakdownquery.cpp
    ${CMAKE_SOURCE_DIR}/plugin/currencyminorunits.cpp
    ${CMAKE_SOURCE_DIR}/plugin/analystquery.cpp
    ${CMAKE_SOURCE_DIR}/plugin/forecastcontract.cpp
    ${CMAKE_SOURCE_DIR}/plugin/usagedatabase.cpp
    ${CMAKE_SOURCE_DIR}/plugin/budgetpolicyschema.cpp
)
target_include_directories(test_dailystatemodel PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(test_dailystatemodel PRIVATE
    Qt6::Core Qt6::Test Qt6::Network Qt6::Sql Qt6::Concurrent KF6::I18n
)
add_test(NAME dailystatemodel COMMAND test_dailystatemodel)

add_executable(test_appinfo
    test_appinfo.cpp
    ${CMAKE_SOURCE_DIR}/plugin/appinfo.cpp
)
target_include_directories(test_appinfo PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_compile_definitions(test_appinfo PRIVATE AIUSAGE_MONITOR_VERSION="${PROJECT_VERSION}")
target_link_libraries(test_appinfo PRIVATE Qt6::Core Qt6::Test Qt6::Sql KF6::I18n ${CMAKE_DL_LIBS})
add_test(NAME appinfo COMMAND test_appinfo)

add_executable(test_descriptorprovider_contract
    test_descriptorprovider_contract.cpp
    ${TEST_CATALOG_SRC}
    ${CMAKE_SOURCE_DIR}/plugin/providerbackend.cpp
    ${CMAKE_SOURCE_DIR}/plugin/descriptorprovider.cpp
)
target_include_directories(test_descriptorprovider_contract PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(test_descriptorprovider_contract PRIVATE Qt6::Core Qt6::Test Qt6::Network KF6::I18n)
add_test(NAME descriptorprovider_contract COMMAND test_descriptorprovider_contract)
set_tests_properties(descriptorprovider_contract PROPERTIES TIMEOUT 15)

# --- Local integrations / signer tests ---
add_executable(test_local_integrations
    test_local_integrations.cpp
    ${TEST_INTEGRATION_SRC}
)

target_include_directories(test_local_integrations
    PRIVATE ${CMAKE_SOURCE_DIR}/plugin
)

target_link_libraries(test_local_integrations
    PRIVATE Qt6::Core Qt6::Test Qt6::Network Qt6::Sql Qt6::Concurrent
)

add_test(NAME local_integrations COMMAND test_local_integrations)

# --- UpdateChecker unit test ---
add_executable(test_updatechecker
    test_updatechecker.cpp
    ${TEST_UPDATECHECKER_SRC}
)

target_include_directories(test_updatechecker
    PRIVATE ${CMAKE_SOURCE_DIR}/plugin
)

target_link_libraries(test_updatechecker
    PRIVATE Qt6::Core Qt6::Test Qt6::Network
)

add_test(NAME updatechecker COMMAND test_updatechecker)

# --- UsageDatabase extended test ---
add_executable(test_usagedatabase_extended
    test_usagedatabase_extended.cpp
    ${TEST_USAGE_DB_SRC}
)

target_include_directories(test_usagedatabase_extended
    PRIVATE ${CMAKE_SOURCE_DIR}/plugin
)

target_link_libraries(test_usagedatabase_extended
    PRIVATE Qt6::Core Qt6::Test Qt6::Sql Qt6::Concurrent
)

add_test(NAME usagedatabase_extended COMMAND test_usagedatabase_extended)

# --- UsageDatabase analyst test ---
add_executable(test_usagedatabase_analyst
    test_usagedatabase_analyst.cpp
    ${TEST_USAGE_DB_SRC}
)

target_include_directories(test_usagedatabase_analyst
    PRIVATE ${CMAKE_SOURCE_DIR}/plugin
)

target_link_libraries(test_usagedatabase_analyst
    PRIVATE Qt6::Core Qt6::Test Qt6::Sql Qt6::Concurrent
)

add_test(NAME usagedatabase_analyst COMMAND test_usagedatabase_analyst)

# --- Phase 7 release performance and async lifecycle gate ---
add_executable(test_phase7_performance
    test_phase7_performance.cpp
    ${TEST_USAGE_DB_SRC}
)

target_include_directories(test_phase7_performance
    PRIVATE ${CMAKE_SOURCE_DIR}/plugin
)

target_link_libraries(test_phase7_performance
    PRIVATE Qt6::Core Qt6::Test Qt6::Sql Qt6::Concurrent
)

add_test(NAME phase7_performance COMMAND test_phase7_performance)
set_tests_properties(phase7_performance PROPERTIES TIMEOUT 60)

# --- Script-based tests ---
add_test(NAME version_consistency COMMAND ${CMAKE_SOURCE_DIR}/scripts/check_version_consistency.sh)
add_test(NAME no_hardcoded_versions COMMAND ${CMAKE_SOURCE_DIR}/scripts/check_no_hardcoded_versions.sh)
add_test(NAME provider_catalog COMMAND python3 ${CMAKE_SOURCE_DIR}/scripts/check_provider_catalog.py --structural-only)
add_test(NAME config_defaults_catalog COMMAND python3 ${CMAKE_SOURCE_DIR}/scripts/check_config_defaults_exist_in_catalog.py)
add_test(NAME provider_ui_catalog_models COMMAND python3 ${CMAKE_SOURCE_DIR}/scripts/check_provider_ui_catalog_models.py)
add_test(NAME budget_ui_contract COMMAND python3 ${CMAKE_SOURCE_DIR}/scripts/check_budget_ui_contract.py)
add_test(NAME budget_alerts_contract COMMAND python3 ${CMAKE_SOURCE_DIR}/scripts/check_budget_alerts_contract.py)
add_test(NAME subscription_catalog COMMAND python3 ${CMAKE_SOURCE_DIR}/scripts/check_subscription_catalog.py --structural-only)
add_test(NAME no_hardcoded_pricing COMMAND python3 ${CMAKE_SOURCE_DIR}/scripts/check_no_hardcoded_pricing.py)
add_test(NAME non_invasive_monitoring COMMAND python3 ${CMAKE_SOURCE_DIR}/scripts/check_non_invasive_monitoring.py)
add_test(NAME provider_capability_docs COMMAND python3 ${CMAKE_SOURCE_DIR}/scripts/check_provider_capability_docs.py)
add_test(NAME config_portability COMMAND python3 ${CMAKE_SOURCE_DIR}/scripts/check_config_portability.py)

add_executable(test_historymaintenance test_historymaintenance.cpp ${TEST_USAGE_DB_SRC})
target_include_directories(test_historymaintenance PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(test_historymaintenance PRIVATE Qt6::Core Qt6::Test Qt6::Sql Qt6::Concurrent)
add_test(NAME historymaintenance COMMAND test_historymaintenance)

add_executable(test_browsercookieextractor
    test_browsercookieextractor.cpp
    ${CMAKE_SOURCE_DIR}/plugin/browsercookieextractor.cpp
)
target_include_directories(test_browsercookieextractor PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(test_browsercookieextractor PRIVATE
    Qt6::Core Qt6::Test Qt6::Sql OpenSSL::Crypto KF6::Wallet KF6::I18n
)
add_test(NAME browsercookieextractor COMMAND test_browsercookieextractor)
