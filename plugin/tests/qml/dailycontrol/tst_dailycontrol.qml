import QtQuick
import QtTest
import "../../../../package/contents/ui" as Monitor
import "../../../../package/contents/ui/components" as Components

TestCase {
    id: testCase
    name: "DailyControl"

    function i18n(message) {
        var result = message;
        for (var i = 1; i < arguments.length; i++)
            result = result.replace("%" + i, arguments[i]);
        return result;
    }

    function i18np(singular, plural, count) {
        var args = [count === 1 ? singular : plural];
        for (var i = 2; i < arguments.length; i++) args.push(arguments[i]);
        if (args.length === 1) args.push(count);
        return i18n.apply(null, args);
    }

    QtObject {
        id: fakeDailyState
        property var presentationTime: new Date("2026-09-07T12:00:00Z")
        property var rows: ({})
        property var ids: []
        property var summary: ({})
        signal sourceChanged(string stableId)
        signal countChanged()

        function prioritizedSourceIds() { return ids; }
        function source(stableId) { return rows[stableId] || ({}); }
    }

    Components.DailyOverviewState {
        id: dailyPresentation
        dailyState: fakeDailyState
    }

    Component {
        id: statusHeaderComponent
        Components.StatusHeader { width: 800; presentation: dailyPresentation }
    }

    Component {
        id: attentionComponent
        Components.AttentionList { width: 800; presentation: dailyPresentation }
    }

    Component {
        id: quotaComponent
        Monitor.QuotaResetCard { width: 800; presentation: dailyPresentation }
    }

    Component {
        id: spendComponent
        Monitor.CostSummaryCard { width: 800; summary: dailyPresentation.summary }
    }

    Component {
        id: panelFavoritesComponent
        Components.PanelFavoriteState { favoriteIds: []; enabledSources: [] }
    }

    Component {
        id: dailyFocusComponent
        Components.DailyFocus { width: 600; presentation: dailyPresentation }
    }

    Component {
        id: sourceComponent
        Monitor.DailySourceCard { width: 800; row: ({}) }
    }

    function row(id, quality, options) {
        var values = options || {};
        return {
            stableId: id,
            displayName: values.displayName || id,
            sourceKind: values.sourceKind || "provider",
            qualityClass: quality,
            freshnessState: values.freshnessState || "fresh",
            attentionSeverity: values.attentionSeverity || "none",
            attentionReasonKey: values.attentionReasonKey || "none",
            nextActionKey: values.nextActionKey || "none",
            primaryMetricAvailable: values.primaryMetricAvailable === true,
            primaryMetricValue: values.primaryMetricValue,
            primaryMetricUnit: values.primaryMetricUnit || ""
        };
    }

    function summary(options) {
        var values = options || {};
        return {
            enabledSourceCount: values.enabledSourceCount || 0,
            reportingUsefulSourceCount: values.reportingUsefulSourceCount || 0,
            actualSourceCount: values.actualSourceCount || 0,
            estimatedSourceCount: values.estimatedSourceCount || 0,
            balanceSourceCount: values.balanceSourceCount || 0,
            connectivityOnlySourceCount: values.connectivityOnlySourceCount || 0,
            attentionSourceCount: values.attentionSourceCount || 0,
            staleSourceCount: values.staleSourceCount || 0,
            highestSeverity: values.highestSeverity || "none",
            mostUrgentSource: values.mostUrgentSource || ({}),
            lowestRemainingQuota: values.lowestRemainingQuota || ({}),
            nearestReset: values.nearestReset || ({}),
            lowestActualRemainingQuota: values.lowestActualRemainingQuota || ({}),
            nearestActualReset: values.nearestActualReset || ({}),
            spendGroups: values.spendGroups || [],
            fixedSubscriptionFees: values.fixedSubscriptionFees || ({}),
            remainingRequests: values.remainingRequests || ({})
        };
    }

    function load(rows, activeSummary) {
        fakeDailyState.rows = rows;
        fakeDailyState.ids = Object.keys(rows);
        fakeDailyState.summary = activeSummary;
        dailyPresentation.revision++;
    }

    function init() { load({}, summary({})); }

    function test_panelFavoritesKeepStableSelectionAndSkipUnavailableIds() {
        var state = createTemporaryObject(panelFavoritesComponent, testCase, {
            favoriteIds: ["unknown", "openai", "codex-cli", "openai"],
            enabledSources: [
                {stableId: "openai", displayName: "OpenAI"},
                {stableId: "codex-cli", displayName: "Codex"}
            ]
        });
        verify(state);
        compare(state.sourceIds, ["openai", "codex-cli"]);
        verify(state.cycle(1));
        compare(state.sourceIds, ["openai"]);
        compare(state.scopeText, "Source: OpenAI");

        state.favoriteIds = ["codex-cli", "openai", "unknown"];
        compare(state.sourceIds, ["openai"]);
        verify(state.cycle(-1));
        compare(state.sourceIds, ["codex-cli"]);

        state.enabledSources = [{stableId: "openai", displayName: "OpenAI"}];
        compare(state.selectedFavoriteId, "");
        compare(state.scopeText, "Favorites");
        verify(!state.cycle(1));
        state.enabledSources = [];
        compare(state.sourceIds, null);
        compare(state.scopeText, "All sources");
    }

    function test_panelFavoritesRespectExplicitScope() {
        var state = createTemporaryObject(panelFavoritesComponent, testCase, {
            favoriteIds: ["openai", "codex-cli"],
            enabledSources: [
                {stableId: "openai", displayName: "OpenAI"},
                {stableId: "codex-cli", displayName: "Codex"}
            ]
        });
        verify(state.cycle(1));
        state.scope = "source";
        state.configuredSourceId = "codex-cli";
        compare(state.sourceIds, ["codex-cli"]);
        compare(state.scopeText, "Source: Codex");
        verify(!state.cycle(1));
        state.scope = "automatic";
        compare(state.sourceIds, ["openai", "codex-cli"]);
        compare(state.selectedFavoriteId, "");
    }

    function test_dailyRecoveryShowsObservationAndHonorsRetryDeadline() {
        var now = new Date("2026-09-07T12:00:00Z");
        fakeDailyState.presentationTime = now;
        var pending = {
            stableId: "openai", displayName: "OpenAI", sourceKind: "provider",
            attentionSeverity: "warning", attentionReasonKey: "rate_limit",
            nextActionKey: "retry_later",
            nextActionText: "Retry the verification later",
            lastUsableObservationAt: new Date("2026-09-07T11:59:00Z"),
            nextScheduledRefresh: new Date("2026-09-07T12:01:00Z")
        };
        load({openai: pending}, summary({attentionSourceCount: 1}));
        var focus = createTemporaryObject(dailyFocusComponent, testCase);
        var card = createTemporaryObject(sourceComponent, testCase, {
            row: pending, nowMs: now.getTime(), attentionReasonText: "Rate limited"
        });
        verify(focus);
        verify(card);
        compare(card.observationText, focus.observationText);
        verify(card.observationText.indexOf("Last observation:") === 0);
        verify(focus.explanationText().indexOf("OpenAI") >= 0);
        compare(card.retryText, focus.retryText);

        var cardAction = findChild(card, "sourceRecoveryAction");
        var focusAction = findChild(focus, "dailyFocusAction");
        verify(cardAction);
        verify(focusAction);
        verify(!cardAction.enabled);
        verify(!focusAction.enabled);
        fakeDailyState.presentationTime = pending.nextScheduledRefresh;
        card.nowMs = pending.nextScheduledRefresh.getTime();
        verify(cardAction.enabled);
        verify(focusAction.enabled);
        compare(cardAction.text, "Refresh");

        card.row = Object.assign({}, pending, {
            nextActionKey: "sign_in", retryAfter: new Date("2099-01-01T00:00:00Z")
        });
        verify(cardAction.enabled);
        compare(cardAction.text, "Open sign-in settings");
    }

    function test_tooltipUsesNormalizedLiveWindows() {
        load({ "codex-cli": {
            stableId: "codex-cli", freshnessState: "fresh",
            quotaWindows: [
                { sourceClass: "configured_limit", percentRemaining: 0 },
                { sourceClass: "local_estimate", percentRemaining: 2 },
                { sourceClass: "actual", percentRemaining: 96 },
                { sourceClass: "actual", percentRemaining: 48 }
            ]
        } }, summary({}));
        compare(dailyPresentation.lowestLiveQuota("codex-cli"), 48);
        compare(dailyPresentation.lowestLiveQuota("missing"), null);
        fakeDailyState.rows["codex-cli"].quotaWindows.push(
            { sourceClass: "actual", percentRemaining: 0 });
        fakeDailyState.sourceChanged("codex-cli");
        compare(dailyPresentation.lowestLiveQuota("codex-cli"), 0);
    }

    function test_tooltipRejectsUnavailableAndStaleQuota_data() {
        return [
            { tag: "null", value: null, freshness: "fresh" },
            { tag: "undefined", value: undefined, freshness: "fresh" },
            { tag: "empty", value: "", freshness: "fresh" },
            { tag: "nan", value: NaN, freshness: "fresh" },
            { tag: "infinite", value: Infinity, freshness: "fresh" },
            { tag: "negative", value: -1, freshness: "fresh" },
            { tag: "over-100", value: 101, freshness: "fresh" },
            { tag: "stale", value: 25, freshness: "stale" },
            { tag: "never", value: 25, freshness: "never" }
        ];
    }

    function test_tooltipRejectsUnavailableAndStaleQuota(data) {
        load({ tool: {
            stableId: "tool", freshnessState: data.freshness,
            quotaWindows: [{ sourceClass: "actual", percentRemaining: data.value }]
        } }, summary({}));
        compare(dailyPresentation.lowestLiveQuota("tool"), null);
    }

    function test_subscriptionRangeRemainsRange() {
        var card = createTemporaryObject(spendComponent, testCase);
        verify(card !== null);
        fakeDailyState.summary = { fixedSubscriptionFees: {},
            fixedSubscriptionFeeRanges: [{ stableId: "tool", displayName: "Tool",
                currency: "USD", rangeMin: 20, rangeMax: 40 }] };
        compare(card.spendRows.length, 1);
        verify(card.accessibleSummary().indexOf("20.00") >= 0);
        verify(card.accessibleSummary().indexOf("40.00") >= 0);
    }

    function test_sharedClockUpdatesCountdownWithoutSourceChanges() {
        fakeDailyState.presentationTime = new Date("2026-09-07T12:00:00Z");
        load({}, summary({ nearestActualReset: {
            stableId: "tool", resetAt: "2026-09-07T12:30:00Z"
        } }));
        compare(dailyPresentation.compactText("next-reset"), "30 min");
        fakeDailyState.presentationTime = new Date("2026-09-07T12:10:00Z");
        compare(dailyPresentation.compactText("next-reset"), "20 min");
        compare(dailyPresentation.relativeReset("2026-09-07T12:30:00Z"), "20 min");
    }

    function test_tooltipUsesNormalizedZeroAndStaleReasons() {
        load({ tool: {
            stableId: "tool", displayName: "Tool", freshnessState: "fresh",
            quotaWindows: [{ sourceClass: "actual", percentRemaining: 0,
                window: "weekly", resetAt: "2026-09-08T12:00:00Z" }]
        } }, summary({}));
        verify(dailyPresentation.tooltipText().indexOf("0% remaining") >= 0);
        verify(dailyPresentation.tooltipText().indexOf("weekly") >= 0);
        fakeDailyState.rows.tool.freshnessState = "stale";
        fakeDailyState.sourceChanged("tool");
        verify(dailyPresentation.tooltipText().indexOf("Stale") >= 0);
        verify(dailyPresentation.tooltipText().indexOf("0% remaining") < 0);
    }

    function test_legacyPanelModesMapToCanonicalModes() {
        compare(dailyPresentation.normalizeCompactMode("count"), "active-sources");
        compare(dailyPresentation.normalizeCompactMode("critical"), "attention");
        compare(dailyPresentation.normalizeCompactMode("cost"), "actual-spend");
        compare(dailyPresentation.normalizeCompactMode("dailycost"), "dailycost");
        compare(dailyPresentation.normalizeCompactMode("requests"), "requests");
        compare(dailyPresentation.normalizeCompactMode("unknown"), "icon");
    }

    function test_panelModesPreserveUnavailableAndAvailableZero() {
        load({}, summary({ enabledSourceCount: 1 }));
        compare(dailyPresentation.compactText("lowest-quota"), "\u2014");
        compare(dailyPresentation.compactText("next-reset"), "\u2014");
        compare(dailyPresentation.compactText("actual-spend"), "\u2014");
        compare(dailyPresentation.compactText("dailycost"), "\u2014");
        compare(dailyPresentation.compactText("requests"), "\u2014");
        compare(dailyPresentation.compactStatusKey(), "unverified");

        load({}, summary({
            enabledSourceCount: 1,
            reportingUsefulSourceCount: 1,
            spendGroups: [
                { currency: "USD", value: 0, quality: "actual", window: "current",
                    bounded: false, sourceNames: ["OpenAI"] },
                { currency: "USD", value: 0, quality: "actual", window: "day",
                    bounded: false, sourceNames: ["OpenAI"] }
            ],
            remainingRequests: { stableId: "openai", value: 0 },
            lowestActualRemainingQuota: {
                stableId: "openai", displayName: "OpenAI", percentRemaining: 0
            }
        }));
        verify(dailyPresentation.compactText("actual-spend") !== "\u2014");
        verify(dailyPresentation.compactText("dailycost") !== "\u2014");
        compare(dailyPresentation.compactText("requests"), "0 req");
        compare(dailyPresentation.compactText("lowest-quota"), "0% · OpenAI");
        compare(dailyPresentation.compactText("active-sources"), "1");
        compare(dailyPresentation.compactStatusKey(), "healthy");

        load({}, summary({ enabledSourceCount: 1, connectivityOnlySourceCount: 1 }));
        compare(dailyPresentation.compactText("attention"), "Connectivity only");
        compare(dailyPresentation.compactStatusKey(), "connectivity");
    }

    function test_rowsAreGroupedFromDailyStateOnly() {
        var critical = row("openai", "actual", {
            attentionSeverity: "critical", attentionReasonKey: "quota_critical",
            nextActionKey: "review_quota"
        });
        var local = row("codex-cli", "estimated", { sourceKind: "local_tool" });
        var connection = row("anthropic", "connectivity_only");
        load({ openai: critical, "codex-cli": local, anthropic: connection }, summary({
            enabledSourceCount: 3, reportingUsefulSourceCount: 2,
            connectivityOnlySourceCount: 1, attentionSourceCount: 1,
            highestSeverity: "critical", mostUrgentSource: critical
        }));

        compare(dailyPresentation.actualRows.length, 1);
        compare(dailyPresentation.estimatedRows.length, 1);
        compare(dailyPresentation.connectivityRows.length, 1);
        compare(dailyPresentation.topAction.stableId, "openai");
        compare(dailyPresentation.headline(), "Your daily monitor needs attention");
    }

    function test_headlineUsesOnlyRelevantFacts() {
        var resetAt = new Date(Date.now() + 60 * 60 * 1000);
        load({}, summary({
            enabledSourceCount: 2, reportingUsefulSourceCount: 2,
            lowestActualRemainingQuota: {
                stableId: "openai", displayName: "OpenAI", percentRemaining: 12
            },
            nearestActualReset: {
                stableId: "codex-cli", displayName: "Codex CLI", resetAt: resetAt
            }
        }));
        var facts = dailyPresentation.factRows();
        compare(facts.length, 2);
        compare(facts[0].value, "12%");
        verify(facts[1].label.indexOf("Codex CLI") >= 0);

        var header = createTemporaryObject(statusHeaderComponent, testCase);
        verify(header);
        compare(findChild(header, "dailyHeadline").text, "2 sources are reporting");
    }

    function test_onlyTopActionGetsRecoveryButton() {
        var first = row("openai", "unavailable", {
            attentionSeverity: "critical", attentionReasonKey: "authentication",
            nextActionKey: "replace_credentials"
        });
        var second = row("codex-cli", "unavailable", {
            sourceKind: "local_tool", attentionSeverity: "warning",
            attentionReasonKey: "stale_data", nextActionKey: "refresh_stale_data"
        });
        load({ openai: first, "codex-cli": second }, summary({
            enabledSourceCount: 2, attentionSourceCount: 2,
            highestSeverity: "critical", mostUrgentSource: first
        }));
        var attention = createTemporaryObject(attentionComponent, testCase);
        verify(attention);
        compare(attention.row.stableId, "openai");
        compare(findChild(attention, "topActionTitle").text, "openai");
        compare(findChild(attention, "topActionButton").text, "Review credential");
    }

    function test_publishedLimitDoesNotRenderAsLiveQuota() {
        load({}, summary({
            enabledSourceCount: 1,
            lowestRemainingQuota: {
                stableId: "published", displayName: "Published", percentRemaining: 10
            }
        }));
        var card = createTemporaryObject(quotaComponent, testCase);
        verify(card);
        verify(!card.visible);

        fakeDailyState.summary = summary({
            enabledSourceCount: 1,
            lowestActualRemainingQuota: {
                stableId: "live", displayName: "Live", percentRemaining: 0
            }
        });
        dailyPresentation.revision++;
        tryVerify(function() { return card.quota.stableId === "live"; });
        compare(findChild(card, "lowestQuotaValue").text, "0% remaining");
    }

    function test_spendCategoriesStaySeparateAndKeepAvailableZero() {
        load({}, summary({
            enabledSourceCount: 1,
            spendGroups: [
                { currency: "USD", value: 0, quality: "actual", window: "month",
                    bounded: false, sourceNames: ["OpenAI"] },
                { currency: "EUR", value: 2.5, quality: "estimated", window: "day",
                    bounded: false, sourceNames: ["Cursor"] }
            ],
            fixedSubscriptionFees: { USD: 20 }
        }));
        var card = createTemporaryObject(spendComponent, testCase);
        verify(card);
        compare(card.spendRows.length, 3);
        compare(card.spendRows[0].group.value, 0);
        compare(card.spendRows[1].group.value, 2.5);
        compare(card.spendRows[2].totals.USD, 20);
    }

    function test_toolOnlyCardUsesDailyStateMetric() {
        var source = createTemporaryObject(sourceComponent, testCase, {
            row: row("codex-cli", "estimated", {
                sourceKind: "local_tool", primaryMetricAvailable: true,
                primaryMetricValue: 75, primaryMetricUnit: "percent_remaining"
            })
        });
        verify(source);
        compare(source.stateText(), "Local estimate");
        compare(source.metricText(), "75% left");
        compare(findChild(source, "sourceMetricValue").text, "75% left");
        verify(source.logoSource().toString().indexOf("tools/codex-cli.svg") >= 0);
    }

    function test_providerCardsUseTheirOwnLogos() {
        var source = createTemporaryObject(sourceComponent, testCase, {
            row: row("openrouter", "actual", {
                displayName: "OpenRouter",
                primaryMetricAvailable: true,
                primaryMetricValue: 0
            })
        });
        verify(source);
        verify(source.logoSource().toString().indexOf("providers/openrouter.svg") >= 0);
        verify(findChild(source, "sourceLogo"));
    }
}
