set(aiusagemonitor_SRCS
    appinfo.cpp
    costengine.cpp
    catalogupdater.cpp
    catalogloader.cpp
    providerpricingcatalog.cpp
    subscriptionplancatalog.cpp
    secretsmanager.cpp
    providerbackend.cpp
    descriptorprovider.cpp
    providermanager.cpp
    sourcereadinessmodel.cpp
    dailystatemodel.cpp
    sourcedetailmodel.cpp
    refreshschedulermodel.cpp
    openaicompatibleprovider.cpp
    openaiprovider.cpp
    azureopenaiprovider.cpp
    anthropicadminparser.cpp
    anthropicprovider.cpp
    googleprovider.cpp
    mistralprovider.cpp
    deepseekprovider.cpp
    groqprovider.cpp
    xaiprovider.cpp
    ollamacloudprovider.cpp
    openrouterprovider.cpp
    togetherprovider.cpp
    cohereprovider.cpp
    googleveoprovider.cpp
    forecastcontract.cpp
    budgetpolicyschema.cpp
    budgetpolicyrepository.cpp
    budgetpolicymodel.cpp
    billingcycleresolver.cpp
    currencyminorunits.cpp
    budgetobservationquery.cpp
    budgetpacingquery.cpp
    quotarunwayquery.cpp
    runwayquery.cpp
    guardrailmodel.cpp
    scopebreakdownquery.cpp
    analystquery.cpp
    localsessionparser.cpp
    localsessionmodel.cpp
    sessionquery.cpp
    usagedatabase.cpp
    updatechecker.cpp
    subscriptiontoolbackend.cpp
    localactivitymonitorbase.cpp
    claudecodemonitor.cpp
    codexclimonitor.cpp
    copilotmonitor.cpp
    cursormonitor.cpp
    windsurfmonitor.cpp
    jetbrainsaimonitor.cpp
    antigravitymonitor.cpp
    browsercookieextractor.cpp
    browsersyncservice.cpp
    awssigv4signer.cpp
    bedrockprovider.cpp
    localmetricsserver.cpp
    webhooknotifier.cpp
)

set(aiusagemonitor_HDRS
    appinfo.h
    costengine.h
    catalogupdater.h
    catalogloader.h
    providerpricingcatalog.h
    subscriptionplancatalog.h
    secretsmanager.h
    providerbackend.h
    descriptorprovider.h
    providermanager.h
    sourcereadinessmodel.h
    dailystatemodel.h
    sourcedetailmodel.h
    refreshschedulermodel.h
    openaicompatibleprovider.h
    openaiprovider.h
    azureopenaiprovider.h
    anthropicadminparser.h
    anthropicprovider.h
    googleprovider.h
    mistralprovider.h
    deepseekprovider.h
    groqprovider.h
    xaiprovider.h
    ollamacloudprovider.h
    openrouterprovider.h
    togetherprovider.h
    cohereprovider.h
    googleveoprovider.h
    forecastcontract.h
    budgetpolicyschema.h
    budgetpolicyrepository.h
    budgetpolicymodel.h
    billingcycleresolver.h
    currencyminorunits.h
    budgetobservationquery.h
    budgetpacingquery.h
    quotarunwayquery.h
    runwayquery.h
    guardrailmodel.h
    scopebreakdownquery.h
    analystquery.h
    localsessionparser.h
    localsessionmodel.h
    sessionquery.h
    usagedatabase.h
    clipboardhelper.h
    updatechecker.h
    subscriptiontoolbackend.h
    localactivitymonitorbase.h
    claudecodemonitor.h
    codexclimonitor.h
    copilotmonitor.h
    cursormonitor.h
    windsurfmonitor.h
    jetbrainsaimonitor.h
    antigravitymonitor.h
    browsercookieextractor.h
    browsersyncservice.h
    awssigv4signer.h
    bedrockprovider.h
    localmetricsserver.h
    webhooknotifier.h
)

protobuf_generate_cpp(ANTIGRAVITY_PROTO_SRCS ANTIGRAVITY_PROTO_HDRS
    ${CMAKE_CURRENT_SOURCE_DIR}/proto/antigravity_local.proto
)

add_library(antigravityprotocol STATIC
    ${ANTIGRAVITY_PROTO_SRCS}
    ${ANTIGRAVITY_PROTO_HDRS}
)
set_target_properties(antigravityprotocol PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(antigravityprotocol PUBLIC ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(antigravityprotocol PUBLIC protobuf::libprotobuf)

add_compile_definitions(TRANSLATION_DOMAIN="plasma_applet_com.github.loofi.aiusagemonitor")

qt_add_qml_module(aiusagemonitorplugin
    URI com.github.loofi.aiusagemonitor
    VERSION 1.0
    PLUGIN_TARGET aiusagemonitorplugin
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/com/github/loofi/aiusagemonitor
    SOURCES ${aiusagemonitor_SRCS} ${aiusagemonitor_HDRS}
)

# QQmlExtensionPlugin resolves native plugins as lib<name>.so on Linux.  Keep
# the conventional prefix explicit because qt_add_qml_module() otherwise
# produced aiusagemonitorplugin.so in Fedora packages, which the runtime could
# not discover from qmldir.
set_target_properties(aiusagemonitorplugin PROPERTIES PREFIX "lib")

target_compile_definitions(aiusagemonitorplugin
    PRIVATE AIUSAGE_MONITOR_VERSION="${PROJECT_VERSION}"
)

target_link_libraries(aiusagemonitorplugin
    PRIVATE
    Qt6::Core
    Qt6::Qml
    Qt6::Quick
    Qt6::Network
    Qt6::Sql
    Qt6::Concurrent
    OpenSSL::Crypto
    KF6::Wallet
    KF6::Notifications
    KF6::I18n
    antigravityprotocol
    ${CMAKE_DL_LIBS}
)

install(TARGETS aiusagemonitorplugin DESTINATION ${KDE_INSTALL_QMLDIR}/com/github/loofi/aiusagemonitor)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/com/github/loofi/aiusagemonitor/qmldir
              ${CMAKE_CURRENT_BINARY_DIR}/com/github/loofi/aiusagemonitor/aiusagemonitorplugin.qmltypes
        DESTINATION ${KDE_INSTALL_QMLDIR}/com/github/loofi/aiusagemonitor)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
