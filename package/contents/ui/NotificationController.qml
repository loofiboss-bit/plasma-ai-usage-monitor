pragma ComponentBehavior: Bound

import QtQuick
import org.kde.notification

Item {
    id: notifications

    visible: false
    width: 0
    height: 0

    required property var configuration
    required property var registry
    required property var dailyState
    required property var guardrails
    required property var usageDatabase
    required property var webhookNotifier
    property var budgetPolicyRepository: null

    // Tests observe prepared payloads without contacting the desktop
    // notification service or configured webhook endpoints.
    property bool deliveryEnabled: true
    property bool injectDeliveryFailure: false
    property var lastNotificationTimes: ({})
    property var previousSourceStates: ({})
    property var quotaWindowObservations: ({})

    readonly property string brandedNotificationIcon: "com.github.loofi.aiusagemonitor"
    readonly property string warningNotificationIcon: "dialog-warning"
    readonly property string errorNotificationIcon: "dialog-error"

    signal notificationPrepared(var payload)
    signal policyRequested(string policyId)
    signal sourceRequested(string stableId)

    component DesktopEvent: Notification {
        componentName: "plasma_applet_com.github.loofi.aiusagemonitor"
        autoDelete: true
    }

    Component {
        id: plainDesktopEvent
        DesktopEvent {}
    }

    Component {
        id: actionableDesktopEvent
        DesktopEvent {
            id: event
            required property string sourceId
            required property string policyId
            required property string actionLabel

            actions: NotificationAction {
                label: event.actionLabel
                onActivated: {
                    if (event.policyId !== "")
                        notifications.policyRequested(event.policyId);
                    else
                        notifications.sourceRequested(event.sourceId);
                }
            }
        }
    }

    function canNotify(eventKey) {
        var cooldown = Math.max(0, Number(configuration.notificationCooldownMinutes || 0))
            * 60 * 1000;
        var now = Date.now();
        var last = lastNotificationTimes[eventKey] || 0;
        if (now - last < cooldown) {
            return false;
        }

        var dndStart = Number(configuration.dndStartHour);
        var dndEnd = Number(configuration.dndEndHour);
        if (dndStart >= 0 && dndEnd >= 0) {
            var hour = new Date().getHours();
            if (dndStart < dndEnd) {
                if (hour >= dndStart && hour < dndEnd) {
                    return false;
                }
            } else if (hour >= dndStart || hour < dndEnd) {
                return false;
            }
        }

        lastNotificationTimes[eventKey] = now;
        return true;
    }

    function dndActive() {
        var dndStart = Number(configuration.dndStartHour);
        var dndEnd = Number(configuration.dndEndHour);
        if (dndStart < 0 || dndEnd < 0) return false;
        var hour = new Date().getHours();
        return dndStart < dndEnd
            ? hour >= dndStart && hour < dndEnd
            : hour >= dndStart || hour < dndEnd;
    }

    function policySuppressionReason(forecast) {
        if (!configuration.alertsEnabled
                || !configuration.forecastNotificationsEnabled)
            return "notifications-disabled";
        if (!guardrailSourceEnabled(forecast)) return "source-disabled";
        if (dndActive()) return "dnd";
        return "";
    }

    function sourceNotificationsEnabled(row) {
        if (row.sourceKind === "provider") {
            return registry.isProviderNotificationEnabled(row.displayName);
        }
        return registry.isToolNotificationEnabled(row.displayName);
    }

    function isFinitePercent(value) {
        var number = Number(value);
        return value !== undefined && value !== null
            && isFinite(number) && number >= 0 && number <= 100;
    }

    function isFiniteNonNegative(value) {
        var number = Number(value);
        return value !== undefined && value !== null
            && isFinite(number) && number >= 0;
    }

    function threshold(name, fallback) {
        var value = Number(configuration[name]);
        return isFinite(value) ? value : fallback;
    }

    function isRealFailure(row) {
        if (!row || row.freshnessState === "stale") {
            return false;
        }
        var readiness = row.readinessState || "";
        return readiness === "failed"
            || readiness === "needs_configuration"
            || readiness === "unavailable_locally"
            || readiness === "degraded";
    }

    function resetLabel(resetAt) {
        if (resetAt === undefined || resetAt === null || resetAt === "") {
            return "";
        }
        var parsed = new Date(resetAt);
        if (isNaN(parsed.getTime())) {
            return "";
        }
        return parsed.toLocaleString(Qt.locale(), Locale.ShortFormat);
    }

    function quotaResetLabel(resetAt) {
        var formatted = resetLabel(resetAt);
        if (formatted === "") {
            return "";
        }
        var parsed = new Date(resetAt);
        var diffMinutes = Math.round((parsed.getTime() - Date.now()) / 60000);
        if (diffMinutes > 0) {
            var hours = Math.floor(diffMinutes / 60);
            var mins = diffMinutes % 60;
            var rel = hours > 0
                ? (mins > 0 ? i18n("%1 h %2 min", hours, mins) : i18n("%1 h", hours))
                : i18n("%1 min", mins);
            return i18n("in %1 (%2)", rel, formatted);
        }
        return formatted;
    }

    function suppressedByFavoriteFilter(row, isCritical) {
        if (isCritical) return false;
        if (!configuration.favoriteOnlyWarnings) return false;
        var favorites = configuration.favoriteSourceIds || [];
        if (!favorites || favorites.length === 0) return false;
        return favorites.indexOf(row.stableId) < 0;
    }

    function quotaSourceLabel(sourceClass) {
        switch (sourceClass) {
        case "actual":
            return i18n("Live quota");
        case "local_estimate":
            return i18n("Local estimate");
        case "configured_limit":
            return i18n("Configured limit");
        default:
            return "";
        }
    }

    function warningQuotaWindows(row) {
        if (row.freshnessState === "stale") {
            return [];
        }
        var windows = row.quotaWindows || [];
        var result = [];
        var warningRemaining = 100 - threshold("warningThreshold", 80);
        for (var i = 0; i < windows.length; i++) {
            var window = windows[i] || {};
            if (quotaSourceLabel(window.sourceClass) === ""
                    || !isFinitePercent(window.percentRemaining)
                    || Number(window.percentRemaining) > warningRemaining) {
                continue;
            }
            result.push(window);
        }
        return result;
    }

    function quotaMessage(row, windows) {
        var lines = [];
        for (var i = 0; i < windows.length; i++) {
            var window = windows[i];
            var name = window.window || window.kind || i18n("Quota window");
            var remaining = Math.round(Number(window.percentRemaining));
            var source = quotaSourceLabel(window.sourceClass);
            var reset = quotaResetLabel(window.resetAt);
            lines.push(reset !== ""
                ? i18n("%1: %2% remaining (%3), resets %4",
                       name, remaining, source, reset)
                : i18n("%1: %2% remaining (%3)",
                       name, remaining, source));
        }
        return i18n("%1 quota status:", row.displayName) + "\n" + lines.join("\n");
    }

    function safeFailureMessage(row) {
        var reason = row.attentionReasonKey || row.lastErrorKind || "failed";
        switch (reason) {
        case "authentication":
            return i18n("%1 needs updated credentials.", row.displayName);
        case "permission":
            return i18n("%1 needs additional permission.", row.displayName);
        case "needs_configuration":
        case "configuration":
            return i18n("%1 needs configuration.", row.displayName);
        case "schema":
        case "format_changed":
            return i18n("%1 returned an unsupported data format.", row.displayName);
        default:
            return i18n("%1 could not refresh. Open the monitor for recovery steps.",
                        row.displayName);
        }
    }

    function createDesktopNotification(payload) {
        var eventId;
        var iconName = brandedNotificationIcon;
        var sourceId = "";
        var policyId = "";
        switch (payload.type) {
        case "quota":
            eventId = "quotaWarning";
            iconName = warningNotificationIcon;
            sourceId = payload.sourceId;
            break;
        case "quota_reset":
            eventId = "quotaReset";
            sourceId = payload.sourceId;
            break;
        case "budget":
            eventId = "budgetWarning";
            sourceId = payload.sourceId || "";
            break;
        case "recovery":
            eventId = "providerReconnected";
            sourceId = payload.sourceId;
            break;
        case "guardrail":
            eventId = "guardrailTransition";
            iconName = warningNotificationIcon;
            if (payload.contractVersion === "budget-pacing-v2")
                policyId = payload.policyId;
            else
                sourceId = payload.sourceId || "";
            break;
        case "stale":
            eventId = "quotaWarning";
            iconName = warningNotificationIcon;
            sourceId = payload.sourceId || "";
            break;
        case "update":
            eventId = "updateAvailable";
            break;
        default:
            eventId = "apiError";
            iconName = errorNotificationIcon;
            sourceId = payload.sourceId;
            break;
        }

        var properties = {
            eventId: eventId,
            iconName: iconName,
            title: payload.title,
            text: payload.message,
            urgency: payload.critical
                ? Notification.CriticalUrgency
                : (payload.type === "recovery" || payload.type === "quota_reset"
                   || (payload.transition === "recovered" && policyId === "")
                   ? Notification.LowUrgency : Notification.NormalUrgency)
        };
        if (sourceId || policyId) {
            properties.sourceId = sourceId;
            properties.policyId = policyId;
            properties.actionLabel = policyId ? i18n("Open Budget Control")
                                               : i18n("Open Source Details");
            return actionableDesktopEvent.createObject(notifications, properties);
        }
        return plainDesktopEvent.createObject(notifications, properties);
    }

    function sendDesktopNotification(payload) {
        if (injectDeliveryFailure) return false;
        if (!deliveryEnabled) return true;
        var notification = createDesktopNotification(payload);
        if (!notification) return false;
        notification.sendEvent();
        return true;
    }

    function deliverPrepared(payload) {
        notificationPrepared(payload);
        if (!sendDesktopNotification(payload)) return false;
        if (!deliveryEnabled) return true;

        if (payload.type === "guardrail"
                && webhookNotifier.sendGuardrailEvent) {
            webhookNotifier.sendGuardrailEvent(payload);
        } else {
            webhookNotifier.sendAlert(payload.eventKey,
                                      payload.title,
                                      payload.message,
                                      payload.critical);
        }
        return true;
    }

    function deliver(payload) {
        return canNotify(payload.eventKey) ? deliverPrepared(payload) : false;
    }

    function quotaPayload(row) {
        var windows = warningQuotaWindows(row);
        if (windows.length === 0) {
            return ({});
        }
        var critical = row.attentionSeverity === "critical";
        return {
            type: "quota",
            eventKey: "daily_quota_" + row.stableId,
            sourceId: row.stableId,
            actionKey: row.nextActionKey || "",
            severity: critical ? "critical" : "warning",
            title: critical
                ? i18n("%1 quota critical", row.displayName)
                : i18n("%1 quota warning", row.displayName),
            message: quotaMessage(row, windows),
            critical: critical,
            quotaWindowCount: windows.length,
            linkText: i18n("Open Source Details")
        };
    }

    function budgetPayload(row) {
        if (!row.budgetAvailable
                || !isFiniteNonNegative(row.budgetPercentUsed)) {
            return ({});
        }
        var critical = row.attentionSeverity === "critical";
        return {
            type: "budget",
            eventKey: "daily_budget_" + row.stableId,
            sourceId: row.stableId,
            actionKey: row.nextActionKey || "",
            severity: row.attentionSeverity,
            title: critical
                ? i18n("%1 budget critical", row.displayName)
                : i18n("%1 budget warning", row.displayName),
            message: i18n("%1 budget usage is %2%.",
                          row.displayName,
                          Math.round(Number(row.budgetPercentUsed))),
            critical: critical
        };
    }

    function failurePayload(row) {
        return {
            type: "failure",
            eventKey: "daily_failure_" + row.stableId,
            sourceId: row.stableId,
            actionKey: row.nextActionKey || "",
            severity: row.attentionSeverity,
            title: i18n("%1 needs attention", row.displayName),
            message: safeFailureMessage(row),
            critical: row.attentionSeverity === "critical",
            linkText: i18n("Open Source Details")
        };
    }

    function stalePayload(row) {
        return {
            type: "stale",
            eventKey: "daily_stale_" + row.stableId,
            sourceId: row.stableId,
            actionKey: row.nextActionKey || "",
            severity: row.attentionSeverity,
            title: i18n("%1 data is stale", row.displayName),
            message: i18n("%1 kept its last useful snapshot, but it could not be refreshed.",
                          row.displayName),
            critical: false
        };
    }

    function recoveryPayload(row) {
        return {
            type: "recovery",
            eventKey: "daily_recovery_" + row.stableId,
            sourceId: row.stableId,
            actionKey: row.nextActionKey || "",
            severity: "none",
            title: i18n("%1 recovered", row.displayName),
            message: i18n("%1 is reporting again.", row.displayName),
            critical: false,
            linkText: i18n("Open Source Details")
        };
    }

    function quotaResetPayload(row, window) {
        var name = window.window || window.kind || i18n("Quota window");
        return {
            type: "quota_reset",
            eventKey: "daily_quota_reset_" + row.stableId,
            sourceId: row.stableId,
            actionKey: "open_source",
            severity: "none",
            title: i18n("%1 quota reset ready", row.displayName),
            message: i18n("%1 (%2) has reset and is ready for use.", row.displayName, name),
            critical: false,
            linkText: i18n("Open Source Details")
        };
    }

    function quotaWindowTime(value) {
        return value === undefined || value === null || value === ""
            ? NaN : new Date(value).getTime();
    }

    function processQuotaWindows(row, notify) {
        if (!row || row.freshnessState !== "fresh" || isRealFailure(row))
            return false;
        var observations = quotaWindowObservations[row.stableId] || ({});
        quotaWindowObservations[row.stableId] = observations;
        var windows = row.quotaWindows || [];
        var now = quotaWindowTime(dailyState.presentationTime);
        if (!Number.isFinite(now)) now = Date.now();
        var warningRemaining = 100 - threshold("warningThreshold", 80);
        var delivered = false;
        for (var i = 0; i < windows.length; i++) {
            var window = windows[i] || {};
            var observedAt = quotaWindowTime(window.observedAt);
            var resetAt = quotaWindowTime(window.resetAt);
            if (window.sourceClass !== "actual" || window.freshnessState !== "fresh"
                    || !isFinitePercent(window.percentRemaining)
                    || !Number.isFinite(observedAt) || observedAt > now
                    || !Number.isFinite(resetAt) || resetAt <= now)
                continue;

            // A reset timer can make a constrained window disappear before the
            // backend refreshes it. Keep its latest valid observation as the
            // baseline until this same window supplies newer evidence.
            var key = JSON.stringify([window.kind || "", window.window || ""]);
            var previous = observations[key];
            if (previous && observedAt <= previous.observedAt)
                continue;
            var remaining = Number(window.percentRemaining);
            var notifiedResetAt = previous ? previous.notifiedResetAt : 0;
            var shouldNotifyReset = !!(previous && previous.remaining <= warningRemaining
                    && remaining > warningRemaining
                    && observedAt >= previous.resetAt && resetAt > previous.resetAt
                    && notifiedResetAt < previous.resetAt);
            if (notify && shouldNotifyReset) {
                var payload = quotaResetPayload(row, window);
                var cooldownKey = payload.eventKey + "_" + key;
                if (canNotify(cooldownKey) && deliverPrepared(payload)) {
                    observations[key] = {
                        observedAt: observedAt,
                        resetAt: resetAt,
                        remaining: remaining,
                        notifiedResetAt: previous.resetAt
                    };
                    delivered = true;
                }
                // Keep the constrained baseline when DND or cooldown suppresses
                // delivery so a later refresh can still deliver the reset once.
                continue;
            }
            observations[key] = {
                observedAt: observedAt,
                resetAt: resetAt,
                remaining: remaining,
                notifiedResetAt: notifiedResetAt
            };
        }
        return delivered;
    }

    function processSourceRow(row) {
        if (!row || !row.stableId)
            return false;

        var previous = previousSourceStates[row.stableId];
        previousSourceStates[row.stableId] = row;
        var enabled = sourceNotificationsEnabled(row);
        var resetDelivered = processQuotaWindows(row, !!previous && enabled
            && configuration.alertsEnabled && configuration.notifyOnQuotaReset !== false
            && !suppressedByFavoriteFilter(row, false));
        if (!previous || !enabled)
            return resetDelivered;

        return processSourceAlert(row, previous) || resetDelivered;
    }

    function processSourceAlert(row, previous) {
        if (isRealFailure(previous) && !isRealFailure(row)) {
            return configuration.notifyOnReconnect
                ? deliver(recoveryPayload(row))
                : false;
        }
        if (!configuration.alertsEnabled) {
            return false;
        }
        if (isRealFailure(row)) {
            var reason = row.attentionReasonKey || row.lastErrorKind || "";
            var disconnected = reason === "network"
                || reason === "network_error"
                || reason === "timeout"
                || reason === "backend_unavailable";
            var failureAllowed = disconnected
                ? configuration.notifyOnDisconnect
                : configuration.notifyOnError;
            var failure = failurePayload(row);
            if (suppressedByFavoriteFilter(row, failure.critical))
                return false;
            return failureAllowed ? deliver(failure) : false;
        }
        if (row.freshnessState === "stale"
                || row.attentionReasonKey === "stale_data") {
            if (suppressedByFavoriteFilter(row, false))
                return false;
            return configuration.notifyOnError
                ? deliver(stalePayload(row))
                : false;
        }
        if (row.attentionReasonKey === "quota_exhausted"
                || row.attentionReasonKey === "quota_critical"
                || row.attentionReasonKey === "quota_warning") {
            var quota = quotaPayload(row);
            if (!quota.eventKey) {
                return false;
            }
            if (suppressedByFavoriteFilter(row, quota.critical)) {
                return false;
            }
            var quotaDelivered = deliver(quota);
            var usedPct = Number(row.percentUsed);
            if (quotaDelivered && usageDatabase
                    && usageDatabase.recordRateLimitEvent
                    && Number.isFinite(usedPct)) {
                usageDatabase.recordRateLimitEvent(
                    row.stableId,
                    quota.severity,
                    Math.round(usedPct));
            }
            return quotaDelivered;
        }
        if ((row.attentionReasonKey === "budget_critical"
                || row.attentionReasonKey === "budget_warning")
                && configuration.notifyOnBudgetWarning) {
            var budget = budgetPayload(row);
            if (!budget.eventKey || suppressedByFavoriteFilter(row, budget.critical))
                return false;
            return deliver(budget);
        }
        return false;
    }

    function processSource(stableId) {
        if (!dailyState || !dailyState.source) {
            return false;
        }
        return processSourceRow(dailyState.source(stableId));
    }

    function synchronizeSources() {
        if (!dailyState || !dailyState.prioritizedSourceIds) {
            return;
        }
        var ids = dailyState.prioritizedSourceIds();
        var active = {};
        for (var i = 0; i < ids.length; i++) {
            var id = ids[i];
            active[id] = true;
            if (!previousSourceStates[id]) {
                previousSourceStates[id] = dailyState.source(id);
                processQuotaWindows(previousSourceStates[id], false);
            }
        }
        var known = Object.keys(previousSourceStates);
        for (var j = 0; j < known.length; j++) {
            if (!active[known[j]]) {
                var stableId = known[j];
                var windows = Object.keys(quotaWindowObservations[stableId] || {});
                for (var k = 0; k < windows.length; k++)
                    delete lastNotificationTimes["daily_quota_reset_" + stableId + "_" + windows[k]];
                delete quotaWindowObservations[stableId];
                delete previousSourceStates[stableId];
            }
        }
    }

    function guardrailSource(forecast) {
        if (!registry || !registry.providerByConfigKey) {
            return null;
        }
        return registry.providerByConfigKey(forecast.sourceId);
    }

    function guardrailSourceEnabled(forecast) {
        if (forecast.sourceKind !== "provider") {
            return false;
        }
        var source = guardrailSource(forecast);
        return !!source && source.enabled && source.notificationsEnabled;
    }

    function guardrailWithinLeadTime(forecast) {
        var predicted = new Date(forecast.predictedAt);
        if (isNaN(predicted.getTime())) {
            return false;
        }
        var leadHours = Number(configuration.forecastLeadTimeHours);
        if ([1, 6, 24, 48].indexOf(leadHours) < 0) {
            return false;
        }
        return predicted.getTime() - Date.now() <= leadHours * 60 * 60 * 1000;
    }

    function guardrailKindLabel(kind) {
        return kind === "budget_overrun"
            ? i18n("monthly budget pacing")
            : i18n("quota runway");
    }

    function guardrailValueLabel(forecast) {
        if (!isFiniteNonNegative(forecast.projectedValue)) {
            return "";
        }
        if (forecast.currency) {
            return i18n("%1 %2 projected",
                        Number(forecast.projectedValue).toFixed(2),
                        forecast.currency);
        }
        return i18n("%1 %2 projected",
                    Number(forecast.projectedValue).toFixed(0),
                    forecast.unit || "");
    }

    function guardrailPayload(forecast, transition) {
        var source = guardrailSource(forecast);
        var sourceName = source ? (source.label || source.name) : forecast.sourceId;
        var kind = guardrailKindLabel(forecast.kind);
        var critical = transition === "critical";
        var predicted = resetLabel(forecast.predictedAt);
        var message;
        if (transition === "recovered") {
            message = forecast.state === "safe"
                ? i18n("%1 %2 returned to a safe state.", sourceName, kind)
                : i18n("%1 %2 is no longer asserted; the current forecast is unavailable.",
                       sourceName, kind);
        } else {
            var value = guardrailValueLabel(forecast);
            message = predicted !== ""
                ? i18n("%1 %2 is %3. The projected event time is %4.",
                       sourceName, kind, transition, predicted)
                : i18n("%1 %2 is %3.", sourceName, kind, transition);
            if (value !== "") {
                message += " " + value + ".";
            }
        }
        return {
            type: "guardrail",
            eventKey: "guardrail_" + forecast.stableId + "_" + transition,
            sourceId: forecast.sourceId,
            kind: forecast.kind,
            state: forecast.state,
            transition: transition,
            predictedAt: forecast.predictedAt,
            periodEnd: forecast.periodEnd,
            evidenceGrade: forecast.evidenceGrade,
            methodId: forecast.methodId,
            valueClass: forecast.valueClass,
            title: transition === "recovered"
                ? i18n("%1 guardrail recovered", sourceName)
                : (critical
                   ? i18n("%1 guardrail critical", sourceName)
                   : i18n("%1 guardrail warning", sourceName)),
            message: message,
            critical: critical
        };
    }

    function budgetPeriodLabel(forecast) {
        var periods = ["calendar_day", "iso_week", "calendar_month",
                       "anchored_month", "provider_reset"];
        return periods.indexOf(forecast.window) >= 0
            ? forecast.window : "calendar_month";
    }

    function budgetPercentClass(forecast) {
        if (forecast.state === "unavailable") return "unavailable";
        if (forecast.state === "exceeded") return "exceeded";
        if (forecast.state === "critical") return "critical";
        if (forecast.state === "warning") return "warning";
        return "safe";
    }

    function budgetPolicyPayload(forecast, event) {
        var source = guardrailSource(forecast);
        var sourceName = source ? (source.label || source.name) : i18n("AI provider");
        var transition = event.transition;
        var critical = transition === "critical" || transition === "exceeded";
        var percent = Number(forecast.consumedPercent);
        var period = budgetPeriodLabel(forecast);
        var message;
        if (transition === "period_reset") {
            message = i18n("%1 started a new budget period.", sourceName);
        } else if (transition === "recovered") {
            message = i18n("%1 budget returned to a safe state.", sourceName);
        } else if (Number.isFinite(percent)) {
            message = i18n("%1 budget is %2 at %3% for this period.",
                           sourceName, transition, Math.round(percent));
        } else {
            message = i18n("%1 budget is %2 for this period.",
                           sourceName, transition);
        }
        return {
            type: "guardrail",
            contractVersion: "budget-pacing-v2",
            eventKey: "budget-policy-transition-" + transition,
            policyId: event.policyId,
            sourceId: forecast.sourceId,
            providerDisplayName: sourceName,
            kind: "budget_overrun",
            state: forecast.state,
            risk: transition === "period_reset" ? forecast.state : transition,
            transition: transition,
            percentClass: budgetPercentClass(forecast),
            period: period,
            linkText: i18n("Open Budget Control"),
            periodStart: event.periodStart,
            periodEnd: event.periodEnd,
            title: transition === "recovered"
                ? i18n("%1 budget recovered", sourceName)
                : transition === "period_reset"
                  ? i18n("%1 budget period reset", sourceName)
                  : i18n("%1 budget %2", sourceName, transition),
            message: message,
            critical: critical
        };
    }

    function processBudgetPolicy(forecast) {
        if (!budgetPolicyRepository || !budgetPolicyRepository.prepareTransitions)
            return false;
        var prepared = budgetPolicyRepository.prepareTransitions(
            forecast, policySuppressionReason(forecast));
        if (!prepared || !prepared.ok) return false;
        var events = prepared.events || [];
        var handedOff = false;
        for (var i = 0; i < events.length; ++i) {
            var event = events[i] || {};
            if (!event.deliver) continue;
            var payload = budgetPolicyPayload(forecast, event);
            var channels = ["kde"];
            if (configuration.slackWebhookEnabled) channels.push("slack");
            if (configuration.discordWebhookEnabled) channels.push("discord");
            var due = budgetPolicyRepository.prepareChannelDeliveries(
                event.eventId, channels, Number(configuration.webhookCooldownMinutes || 15),
                Number(configuration.notificationCooldownMinutes || 0));
            for (var j = 0; j < due.length; ++j) {
                var channel = due[j].channel;
                if (channel === "kde") {
                    notificationPrepared(payload);
                    var accepted = sendDesktopNotification(payload);
                    budgetPolicyRepository.completeChannelDelivery(event.eventId,
                        "kde", accepted, !accepted, "notification-delivery-failed", 0,
                        Number(configuration.notificationCooldownMinutes || 15));
                    handedOff = handedOff || accepted;
                } else if (webhookNotifier.sendPolicyChannel) {
                    webhookNotifier.sendPolicyChannel(event.eventId, channel, payload);
                }
            }
        }
        return handedOff;
    }

    function processGuardrail(forecast) {
        if (forecast && forecast.contractVersion === "budget-pacing-v2"
                && forecast.kind === "budget_overrun"
                && forecast.policyId) {
            return processBudgetPolicy(forecast);
        }
        if (!forecast || !forecast.stableId
                || !configuration.alertsEnabled
                || !configuration.forecastNotificationsEnabled
                || !guardrailSourceEnabled(forecast)
                || !usageDatabase
                || !usageDatabase.recordGuardrailTransition
                || !usageDatabase.lastGuardrailTransition) {
            return false;
        }

        var transition = "";
        if ((forecast.state === "warning" || forecast.state === "critical")
                && guardrailWithinLeadTime(forecast)) {
            transition = forecast.state;
        } else if (forecast.state === "safe"
                   || forecast.state === "unavailable") {
            var previous = usageDatabase.lastGuardrailTransition(
                forecast.stableId);
            if (previous.transition === "warning"
                    || previous.transition === "critical") {
                transition = "recovered";
            }
        }
        if (transition === "") {
            return false;
        }

        var payload = guardrailPayload(forecast, transition);
        if (!canNotify(payload.eventKey)) {
            return false;
        }
        if (!usageDatabase.recordGuardrailTransition(
                    forecast, transition)) {
            delete lastNotificationTimes[payload.eventKey];
            return false;
        }
        return deliverPrepared(payload);
    }

    function processGuardrails() {
        if (!guardrails || !guardrails.forecasts) {
            return;
        }
        var forecasts = guardrails.forecasts;
        for (var i = 0; i < forecasts.length; i++) {
            processGuardrail(forecasts[i]);
        }
    }

    function sendUpdateAvailable(latestVersion, releaseUrl) {
        if (!configuration.notifyOnUpdate) {
            return;
        }

        sendDesktopNotification({
            type: "update",
            title: i18n("AI Usage Monitor - Update Available"),
            message: i18n("Version %1 is available! Visit %2 to update.",
                          latestVersion, releaseUrl)
        });
    }

    Connections {
        target: notifications.webhookNotifier
        ignoreUnknownSignals: true
        function onPolicyChannelResult(eventId, channel, accepted, retryable, reasonKey, retryAfterSeconds) {
            if (notifications.budgetPolicyRepository
                    && notifications.budgetPolicyRepository.completeChannelDelivery)
                notifications.budgetPolicyRepository.completeChannelDelivery(eventId, channel,
                    accepted, retryable, reasonKey, retryAfterSeconds,
                    Number(notifications.configuration.webhookCooldownMinutes || 15));
        }
    }

    Connections {
        target: notifications.dailyState

        function onSourceChanged(stableId) {
            notifications.processSource(stableId);
        }

        function onCountChanged() {
            notifications.synchronizeSources();
        }
    }

    Connections {
        target: notifications.guardrails

        function onForecastsChanged() {
            notifications.processGuardrails();
        }
    }

    Timer {
        interval: 60000
        repeat: true
        running: !!notifications.budgetPolicyRepository
            && !!notifications.guardrails
            && notifications.configuration.alertsEnabled
            && notifications.configuration.forecastNotificationsEnabled
        onTriggered: notifications.processGuardrails()
    }

    Component.onCompleted: {
        Qt.callLater(synchronizeSources);
        Qt.callLater(processGuardrails);
    }
}
