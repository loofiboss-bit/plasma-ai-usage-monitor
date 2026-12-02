pragma ComponentBehavior: Bound

import QtQuick
import org.kde.plasma.plasmoid
import QtQuick.Layouts
import QtQuick.Controls as Controls
import org.kde.kirigami as Kirigami
import com.github.loofi.aiusagemonitor 1.0
import "components" as Components

Kirigami.ScrollablePage {
    id: analystPage
    required property var monitor
    property var sessionState: null
    property var viewState: null
    signal sessionHistoryRequested(string toolId, string projectId, int rangeDays, string sessionId, int pageOffset, var modelFilter)
    signal sessionHistoryRangeRequested(var selection)
    property bool sessionsMode: false
    property bool coverageExpanded: false
    property bool driversExpanded: false

    title: i18n("Insights")
    Accessible.name: analystState.loading
        ? i18n("Insights view loading")
        : i18n("Insights view ready")

    readonly property bool mediaScenario: AppInfo.demoMode
        && AppInfo.smokeView.indexOf("media-analyst") === 0
    readonly property bool mediaSufficient:
        AppInfo.smokeView === "media-analyst-sufficient"
    readonly property var db: analystPage.monitor
        && (Plasmoid.configuration.historyEnabled || mediaScenario)
        ? analystPage.monitor.usageDb
        : null
    readonly property var runwayRows: pacingAndRunwayRows()

    function captureViewState() {
        return {
            sessionsMode: sessionsMode,
            coverageExpanded: coverageExpanded,
            driversExpanded: driversExpanded,
            contentY: analystPage.flickable
                ? Number(analystPage.flickable.contentY || 0) : 0
        };
    }

    function applyViewState(state) {
        if (!state || typeof state !== "object") return false;
        sessionsMode = state.sessionsMode === true;
        coverageExpanded = state.coverageExpanded === true;
        driversExpanded = state.driversExpanded === true;
        var savedContentY = Math.max(0, Number(state.contentY || 0));
        Qt.callLater(function() {
            var flickable = analystPage.flickable;
            if (!flickable) return;
            var maxY = Math.max(0, flickable.contentHeight - flickable.height);
            flickable.contentY = Math.max(0, Math.min(savedContentY, maxY));
        });
        return true;
    }

    onViewStateChanged: {
        if (viewState) applyViewState(viewState);
    }

    function mediaSnapshot() {
        var sufficient = mediaSufficient;
        var spend = [];
        for (var day = 0; day < (sufficient ? 20 : 1); ++day) {
            spend.push({
                date: "2026-07-" + String(day + 1).padStart(2, "0"),
                actualAvailable: true,
                actual: sufficient ? 0.34 + (day % 5) * 0.09 : 0.42,
                estimatedAvailable: false,
                estimated: null
            });
        }
        return {
            ok: true,
            from: "2026-06-27T00:00:00Z",
            to: "2026-07-27T00:00:00Z",
            coverage: {
                observedDayCount: sufficient ? 20 : 1,
                requestedDayCount: 30,
                percent: sufficient ? 67 : 3
            },
            currencyStatus: "single",
            currency: "USD",
            actualSampleCount: sufficient ? 20 : 1,
            estimatedSampleCount: 0,
            spendSeries: spend,
            activityAvailable: false,
            topDrivers: sufficient ? [{
                provider: "OpenRouter",
                model: "account",
                quality: "actual",
                value: 8.46,
                currency: "USD"
            }] : [],
            kpis: {
                averageDailySpend: sufficient
                    ? { available: true, value: 0.56 }
                    : {
                        available: false,
                        reasonKey: "insufficient_day_samples",
                        sampleCount: 1,
                        minimumSamples: 3
                    },
                weekOverWeekChange: sufficient
                    ? { available: true, value: 12.4 }
                    : {
                        available: false,
                        reasonKey: "incomplete_comparison_windows",
                        sampleCount: 1,
                        minimumSamples: 14
                    },
                volatility: sufficient
                    ? { available: true, value: 18.2 }
                    : {
                        available: false,
                        reasonKey: "insufficient_volatility_samples",
                        sampleCount: 1,
                        minimumSamples: 7
                    },
                outputInputRatio: {
                    available: false,
                    reasonKey: "insufficient_ratio_samples",
                    sampleCount: sufficient ? 0 : 1,
                    minimumSamples: 3
                }
            }
        };
    }

    function pacingAndRunwayRows() {
        if (!Plasmoid.configuration.forecastUiEnabled) return [];
        if (mediaScenario) {
            return [{
                kind: "budget_overrun",
                state: mediaSufficient ? "warning" : "unavailable",
                sourceId: "openrouter",
                sourceKind: "provider",
                window: "calendar_month",
                scope: "organization",
                currentValue: mediaSufficient ? 8.46 : null,
                projectedValue: mediaSufficient ? 18.72 : null,
                limitValue: mediaSufficient ? 15.0 : null,
                unit: "USD",
                currency: "USD",
                contractVersion: "budget-pacing-v2",
                policyId: "media-openrouter-monthly",
                periodStart: "2026-07-01T00:00:00Z",
                predictedAt: mediaSufficient
                    ? "2026-07-29T10:00:00Z" : null,
                periodEnd: "2026-08-01T00:00:00Z",
                spentMinor: mediaSufficient ? 846 : null,
                remainingMinor: mediaSufficient ? 654 : null,
                consumedPercent: mediaSufficient ? 56.4 : null,
                projectedPeriodEndMinor: mediaSufficient ? 1872 : null,
                predictedOverrun: mediaSufficient,
                safeTodayMinor: mediaSufficient ? 32 : null,
                remainingDailyAllowanceMinor: mediaSufficient ? 55 : null,
                previousPeriodSpentMinor: mediaSufficient ? 762 : null,
                previousPeriodChangePercent: mediaSufficient ? 11.0 : null,
                sampleCount: mediaSufficient ? 20 : 1,
                coveragePercent: mediaSufficient ? 80 : 3,
                evidenceGrade: mediaSufficient ? "strong" : "unavailable",
                methodId: "budget-pacing-v2",
                reasonKey: mediaSufficient ? "" : "insufficient_samples",
                reasonText: mediaSufficient ? ""
                    : i18n("Not enough compatible observations"),
                valueClass: "actual"
            }];
        }
        var rows = analystPage.monitor && analystPage.monitor.guardrails
            ? (analystPage.monitor.guardrails.forecasts || []).slice() : [];
        var rank = { critical: 0, warning: 1, safe: 2, unavailable: 3 };
        rows.sort(function(left, right) {
            return Number(rank[left.state] === undefined ? 4 : rank[left.state])
                - Number(rank[right.state] === undefined
                         ? 4 : rank[right.state]);
        });
        return rows.filter(function(row) { return row.state !== "unavailable"; }).slice(0, 8);
    }
    Components.AnalystState {
        id: analystState
        db: analystPage.db
        onReportReady: function(report) {
            clipboard.setText(report);
        }
    }

    onDbChanged: if (!mediaScenario && db !== null) analystState.refreshData()
    Component.onCompleted: {
        if (viewState) applyViewState(viewState);
        if (mediaScenario) {
            analystState.snapshot = mediaSnapshot();
            analystState.loading = false;
        } else {
            analystState.refreshData();
        }
    }
    onVisibleChanged: if (visible && analystState.reportRequestId === "")
        analystState.refreshData()

    actions: [
        Kirigami.Action {
            icon.name: "view-refresh"
            text: i18n("Refresh")
            enabled: analystState.reportRequestId === ""
            onTriggered: {
                analystState.refreshData();
                analystPage.monitor.refreshGuardrails();
            }
        },
        Kirigami.Action {
            objectName: "insightsReportAction"
            icon.name: "edit-copy"
            text: i18n("Copy report")
            enabled: analystPage.db !== null
                && !analystState.loading
                && analystState.reportRequestId === ""
            children: [
                Kirigami.Action {
                    objectName: "copy7DayReportAction"
                    text: i18n("Last 7 days")
                    onTriggered: analystState.requestReport(7)
                },
                Kirigami.Action {
                    objectName: "copy30DayReportAction"
                    text: i18n("Last 30 days")
                    onTriggered: analystState.requestReport(30)
                }
            ]
        }
    ]

    ClipboardHelper {
        id: clipboard
    }

    ColumnLayout {
        width: Math.min(analystPage.availableWidth, Kirigami.Units.gridUnit * 64)
        x: Math.max(0, (analystPage.availableWidth - width) / 2)
        spacing: Kirigami.Units.largeSpacing

        Controls.ComboBox {
            objectName: "insightsModePicker"
            Layout.fillWidth: true
            model: [i18n("Usage insights"), i18n("Coding sessions")]
            currentIndex: analystPage.sessionsMode ? 1 : 0
            Accessible.name: i18n("Insights mode")
            onActivated: analystPage.sessionsMode = currentIndex === 1
        }
        Components.LocalSessionPanel {
            id: analysisSessions
            Layout.fillWidth: true
            visible: analystPage.sessionsMode
            presentationMode: "analysis"
            presentationTime: analystPage.monitor && analystPage.monitor.dailyState
                ? analystPage.monitor.dailyState.presentationTime : new Date()
            sessionModel: analystPage.monitor ? analystPage.monitor.localSessions : null
            sessionState: analystPage.sessionState
            onSessionHistoryRequested: function(toolId, projectId, rangeDays, sessionId, pageOffset, modelFilter) {
                analystPage.sessionHistoryRequested(toolId, projectId, rangeDays, sessionId, pageOffset, modelFilter);
            }
            onSessionHistoryRangeRequested: function(selection) {
                analystPage.sessionHistoryRangeRequested(selection);
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            visible: !analystPage.sessionsMode
        Controls.BusyIndicator {
            Layout.alignment: Qt.AlignHCenter
            visible: analystState.loading
            running: visible
        }

            Kirigami.InlineMessage {
                Layout.fillWidth: true
                visible: !analystState.loading && !analystState.hasSnapshot
                type: Kirigami.MessageType.Information
                text: analystState.reasonText(analystState.snapshot.errorKey || "history_unavailable",
                                 0, 0)
            }

            Kirigami.AbstractCard {
                Layout.fillWidth: true
                visible: analystState.hasSnapshot

                header: Kirigami.Heading {
                    text: i18n("Period summary")
                    level: 3
                }

                contentItem: ColumnLayout {
                    spacing: Kirigami.Units.smallSpacing
                    Controls.Label {
                        objectName: "insightsPeriod"
                        Layout.fillWidth: true
                        text: i18n("Last 30 days · %1 – %2 · %3 of %4 days recorded",
                            analystState.formatDate(analystState.snapshot.from),
                            analystState.formatDate(new Date(new Date(analystState.snapshot.to).getTime() - 1)),
                            analystState.coverage.observedDayCount || 0,
                            analystState.coverage.requestedDayCount || 30)
                        wrapMode: Text.WordWrap
                        color: Kirigami.Theme.disabledTextColor
                    }
                    Controls.Label {
                        objectName: "writtenSummary"
                        Layout.fillWidth: true
                        text: analystState.writtenSummary()
                        wrapMode: Text.WordWrap
                    }
                }
            }
            Kirigami.InlineMessage {
                Layout.fillWidth: true
                visible: analystState.hasSnapshot
                    && analystState.snapshot.mixedCurrencies === true
                    && !analystState.kpi("averageDailySpend").available
                type: analystState.snapshot.mixedCurrencies
                    ? Kirigami.MessageType.Warning
                    : Kirigami.MessageType.Information
                text: analystState.reasonText(
                    analystState.kpi("averageDailySpend").reasonKey,
                    analystState.kpi("averageDailySpend").sampleCount,
                    analystState.kpi("averageDailySpend").minimumSamples)
            }

            Kirigami.Heading {
                Layout.fillWidth: true
                visible: Plasmoid.configuration.forecastUiEnabled
                    && analystPage.runwayRows.some(function(row) { return row.state !== "unavailable"; })
                text: i18n("Pacing and runway")
                level: 3
            }

            Controls.BusyIndicator {
                Layout.alignment: Qt.AlignHCenter
                visible: Plasmoid.configuration.forecastUiEnabled
                    && analystPage.monitor
                    && analystPage.monitor.guardrails
                    && analystPage.monitor.guardrails.busy
                    && analystPage.runwayRows.length === 0
                running: visible
            }

            Repeater {
                model: analystPage.runwayRows.filter(function(row) {
                    return row.state !== "unavailable";
                })

                RunwayCard {
                    required property var modelData
                    Layout.fillWidth: true
                    forecast: modelData
                }
            }

            Kirigami.AbstractCard {
                Layout.fillWidth: true
                visible: analystState.hasSnapshot
                    && analystState.kpi("averageDailySpend").available

                header: Kirigami.Heading {
                    text: i18n("Spend trend")
                    level: 3
                }

                contentItem: ColumnLayout {
                    spacing: Kirigami.Units.mediumSpacing

                    GridLayout {
                        id: kpiCards
                        Layout.fillWidth: true
                        columns: analystPage.width >= Kirigami.Units.gridUnit * 32 ? 3 : 1
                        rowSpacing: Kirigami.Units.smallSpacing
                        columnSpacing: Kirigami.Units.smallSpacing

                        Components.MetricTile {
                            objectName: "averageSpendValue"
                            Layout.fillWidth: true
                            title: analystState.averageSpendLabel(analystState.snapshot)
                            formattedValue: analystState.formatMoney(
                                analystState.kpi("averageDailySpend").value,
                                analystState.snapshot.currency)
                            prominent: true
                        }

                        Components.MetricTile {
                            Layout.fillWidth: true
                            visible: analystState.kpi("weekOverWeekChange").available
                            title: i18n("Week over week")
                            formattedValue: analystState.formatPercent(analystState.kpi("weekOverWeekChange").value)
                            prominent: true
                        }

                        Components.MetricTile {
                            Layout.fillWidth: true
                            visible: analystState.kpi("volatility").available
                            title: i18n("Volatility")
                            formattedValue: analystState.formatPercent(analystState.kpi("volatility").value)
                            prominent: true
                        }
                    }

                    MultiSeriesChart {
                        Layout.fillWidth: true
                        Layout.preferredHeight: Kirigami.Units.gridUnit * 12
                        metric: "cost"
                        seriesData: analystState.spendChartSeries()
                    }
                }
            }

            Kirigami.AbstractCard {
                Layout.fillWidth: true
                visible: analystState.hasSnapshot
                    && analystState.snapshot.anomaliesAvailable === true
                    && (analystState.snapshot.anomalies || []).length > 0

                header: Kirigami.Heading {
                    text: i18n("Anomaly candidates")
                    level: 3
                }

                contentItem: ColumnLayout {
                    spacing: Kirigami.Units.smallSpacing


                    Repeater {
                        model: analystState.snapshot.anomalies || []

                        Controls.Label {
                            required property var modelData
                            Layout.fillWidth: true
                            text: i18n("%1: %2, compared with a %3 period baseline",
                                       modelData.date,
                                       analystState.formatMoney(modelData.value,
                                                   modelData.currency),
                                       analystState.formatMoney(modelData.baseline,
                                                   modelData.currency))
                            wrapMode: Text.WordWrap
                        }
                    }

                }
            }

            Kirigami.AbstractCard {
                Layout.fillWidth: true
                visible: analystState.hasSnapshot
                    && analystState.snapshot.activityAvailable === true

                header: Kirigami.Heading {
                    text: i18n("Activity trend")
                    level: 3
                }

                contentItem: ColumnLayout {
                    spacing: Kirigami.Units.mediumSpacing

                    MultiSeriesChart {
                        Layout.fillWidth: true
                        Layout.preferredHeight: Kirigami.Units.gridUnit * 11
                        visible: analystState.seriesHasValues("tokens")
                        metric: "tokens"
                        seriesData: analystState.activityChartSeries("tokens")
                    }

                    MultiSeriesChart {
                        Layout.fillWidth: true
                        Layout.preferredHeight: Kirigami.Units.gridUnit * 11
                        visible: analystState.seriesHasValues("requests")
                        metric: "requests"
                        seriesData: analystState.activityChartSeries("requests")
                    }

                    ColumnLayout {
                        visible: analystState.seriesHasValues("toolUsage")
                        spacing: Kirigami.Units.smallSpacing

                        Kirigami.Heading {
                            text: i18n("Local tool activity")
                            level: 4
                        }

                        MultiSeriesChart {
                            Layout.fillWidth: true
                            Layout.preferredHeight: Kirigami.Units.gridUnit * 11
                            metric: "requests"
                            seriesData: analystState.activityChartSeries("toolUsage")
                        }
                    }

                    OutputInputRatioCard {
                        Layout.fillWidth: true
                        visible: analystState.kpi("outputInputRatio").available
                        outputInputRatio: Number(
                            analystState.kpi("outputInputRatio").value)
                    }

                }
            }

            Controls.ToolButton {
                objectName: "insightsDriversToggle"
                Layout.fillWidth: true
                visible: analystState.hasSnapshot && (analystState.snapshot.topDrivers || []).length > 0
                text: i18n("Spend by source and model")
                icon.name: checked ? "arrow-down" : "arrow-right"
                display: Controls.AbstractButton.TextBesideIcon
                checkable: true
                checked: analystPage.driversExpanded
                onClicked: analystPage.driversExpanded = !analystPage.driversExpanded
            }

            Kirigami.AbstractCard {
                Layout.fillWidth: true
                visible: analystState.hasSnapshot && analystPage.driversExpanded
                    && (analystState.snapshot.topDrivers || []).length > 0

                header: Kirigami.Heading {
                    text: i18n("Top compatible spend drivers")
                    level: 3
                }

                contentItem: ColumnLayout {
                    spacing: Kirigami.Units.smallSpacing

                    Repeater {
                        model: analystState.snapshot.topDrivers || []

                        RowLayout {
                            id: driverRow
                            required property int index
                            required property var modelData
                            Layout.fillWidth: true
                            spacing: Kirigami.Units.smallSpacing

                            Controls.Label {
                                text: (driverRow.index + 1) + "."
                                color: Kirigami.Theme.disabledTextColor
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 0

                                Controls.Label {
                                    Layout.fillWidth: true
                                    text: driverRow.modelData.provider + "  ["
                                          + driverRow.modelData.model + "]"
                                    elide: Text.ElideRight
                                }
                                Controls.Label {
                                    text: driverRow.modelData.quality === "estimated"
                                        ? i18n("Estimated")
                                        : i18n("Actual")
                                    color: Kirigami.Theme.disabledTextColor
                                }
                            }

                            Controls.Label {
                                text: analystState.formatMoney(
                                    driverRow.modelData.value,
                                    driverRow.modelData.currency)
                                font.weight: Font.DemiBold
                            }
                        }
                    }
                }
            }

            Controls.ToolButton {
                objectName: "insightsCoverageToggle"
                Layout.fillWidth: true
                visible: analystState.hasSnapshot
                text: i18n("Data coverage and method")
                icon.name: checked ? "arrow-down" : "arrow-right"
                display: Controls.AbstractButton.TextBesideIcon
                checkable: true
                checked: analystPage.coverageExpanded
                onClicked: analystPage.coverageExpanded = !analystPage.coverageExpanded
            }

            Kirigami.AbstractCard {
                Layout.fillWidth: true
                visible: analystState.hasSnapshot && analystPage.coverageExpanded

                header: Kirigami.Heading {
                    text: i18n("Data coverage")
                    level: 3
                }

                contentItem: ColumnLayout {
                    spacing: Kirigami.Units.smallSpacing

                    Controls.Label {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: i18n("Period: %1 – %2",
                                   analystState.formatDate(analystState.snapshot.from),
                                   analystState.formatDate(new Date(
                                       new Date(analystState.snapshot.to).getTime()
                                       - 1)))
                        color: Kirigami.Theme.disabledTextColor
                    }

                    Controls.Label {
                        objectName: "coverageLabel"
                        Layout.fillWidth: true
                        text: i18n("%1 of %2 days contain compatible observations (%3%)",
                                   analystState.coverage.observedDayCount || 0,
                                   analystState.coverage.requestedDayCount || 30,
                                   Number(analystState.coverage.percent || 0).toFixed(0))
                        wrapMode: Text.WordWrap
                    }

                    Controls.Label {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: i18n("%1 actual and %2 estimated compatible cost samples",
                                   analystState.snapshot.actualSampleCount || 0,
                                   analystState.snapshot.estimatedSampleCount || 0)
                        color: Kirigami.Theme.disabledTextColor
                    }
                    Controls.Label {
                        Layout.fillWidth: true
                        text: i18n("Volatility requires seven recorded days. Anomaly candidates require two standard deviations above the period mean and a material absolute increase. Output / input ratio describes activity and does not measure quality or productivity.")
                        wrapMode: Text.WordWrap
                        color: Kirigami.Theme.disabledTextColor
                    }
                    Repeater {
                        model: ["weekOverWeekChange", "volatility", "outputInputRatio"]
                        Controls.Label {
                            required property string modelData
                            Layout.fillWidth: true
                            visible: !analystState.kpi(modelData).available
                            text: analystState.reasonText(analystState.kpi(modelData).reasonKey,
                                analystState.kpi(modelData).sampleCount,
                                analystState.kpi(modelData).minimumSamples)
                            wrapMode: Text.WordWrap
                            color: Kirigami.Theme.disabledTextColor
                        }
                    }

                }
            }

        }
        }

    onSessionStateChanged: {
        if (sessionState) sessionsMode = !!sessionState.analystMode;
    }
    onSessionsModeChanged: {
        if (sessionState) sessionState.analystMode = sessionsMode;
    }
}
