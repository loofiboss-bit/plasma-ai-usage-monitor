.import "SourceHealth.js" as SourceHealth

/**
 * Shared utility functions for AI Usage Monitor QML components.
 */

/**
 * Format a large number with localized K/M/B suffixes.
 * @param {number} n - The number to format
 * @returns {string} Formatted string (e.g., "1.2M", "5.3K", "42")
 */
function formatNumber(n, locale) {
    if (n === undefined || n === null || n === "") return "";
    var value = Number(n);
    if (!Number.isFinite(value)) return "";
    var activeLocale = locale || Qt.locale();
    var magnitude = Math.abs(value);
    if (magnitude >= 1000000000)
        return (value / 1000000000).toLocaleString(activeLocale, "f", 1) + "\u202fB";
    if (magnitude >= 1000000)
        return (value / 1000000).toLocaleString(activeLocale, "f", 1) + "\u202fM";
    if (magnitude >= 1000)
        return (value / 1000).toLocaleString(activeLocale, "f", 1) + "\u202fK";
    return Math.round(value).toLocaleString(activeLocale, "f", 0);
}

/** Format discrete counts and exact token values without decimal places. */
function formatCount(value, locale) {
    if (value === undefined || value === null || value === ""
            || !Number.isFinite(Number(value))) return "";
    return Math.round(Number(value)).toLocaleString(locale || Qt.locale(), "f", 0);
}

function formatMoney(value, currency, locale) {
    var code = (currency || "USD").toUpperCase();
    var amount = Number(value);
    if (!Number.isFinite(amount)) return "";
    var formatted = amount.toLocaleString(locale || Qt.locale(), "f", 2);
    return code + "\u00a0" + formatted;
}

function addCurrencyTotal(totals, currency, value) {
    var code = (currency || "USD").toUpperCase();
    var amount = Number(value);
    if (!Number.isFinite(amount)) return;
    totals[code] = (totals[code] || 0) + amount;
}

function formatCurrencyTotals(totals) {
    var currencies = Object.keys(totals || {}).sort();
    if (currencies.length === 0) return "\u2014";
    var parts = [];
    for (var i = 0; i < currencies.length; i++) {
        var currency = currencies[i];
        parts.push(formatMoney(totals[currency], currency));
    }
    return parts.join(" + ");
}

function spendWindowText(group) {
    var window = (group && group.window) || "";
    var labels = {
        day: i18n("today"),
        week: i18n("this week"),
        month: i18n("this month"),
        current: i18n("current period"),
        all_time: i18n("all time"),
        session: i18n("session"),
        "five-hour": i18n("five-hour window"),
        rolling: i18n("rolling window")
    };
    var period = window ? (labels[window] || window) : i18n("period not reported");
    var start = group && group.periodStart ? new Date(group.periodStart) : null;
    var end = group && group.periodEnd ? new Date(group.periodEnd) : null;
    if (group && group.bounded === true && start && end
            && Number.isFinite(start.getTime()) && Number.isFinite(end.getTime())) {
        period += i18n(" (%1 – %2)", Qt.formatDate(start, Qt.DefaultLocaleShortDate),
                       Qt.formatDate(end, Qt.DefaultLocaleShortDate));
    }
    var sources = group && group.sourceNames ? group.sourceNames : [];
    if (sources.length === 1)
        period += i18n(" · %1", sources[0]);
    else if (!group || group.bounded !== true)
        period += i18n(" · source-specific");
    return period;
}

function formatSpendGroup(group) {
    if (!group || !Number.isFinite(Number(group.value))) return "";
    var currency = (group.currency || "").toString().trim().toUpperCase();
    var amount = Number(group.value).toLocaleString(Qt.locale(), "f", 2);
    return currency ? formatMoney(group.value, currency)
                    : i18n("%1 · currency unavailable", amount);
}

function formatSpendGroups(groups, quality, window) {
    var values = [];
    var candidates = groups || [];
    for (var i = 0; i < candidates.length; ++i) {
        var group = candidates[i] || {};
        if (quality && group.quality !== quality) continue;
        if (window && group.window !== window) continue;
        var amount = formatSpendGroup(group);
        if (amount === "") continue;
        values.push(i18n("%1 · %2", amount, spendWindowText(group)));
    }
    return values.join(i18n(" / "));
}

function filterOverviewSourceRows(rows, searchText, needsAttention) {
    var query = String(searchText || "").trim().toLocaleLowerCase();
    return (rows || []).filter(function(row) {
        if (needsAttention && (!row.attentionSeverity || row.attentionSeverity === "none"))
            return false;
        if (!query) return true;
        if ((row.displayName && String(row.displayName).toLocaleLowerCase().indexOf(query) >= 0)
            || (row.stableId && String(row.stableId).toLocaleLowerCase().indexOf(query) >= 0)
            || (row.qualityClass && String(row.qualityClass).toLocaleLowerCase().indexOf(query) >= 0)
            || (row.nextActionText && String(row.nextActionText).toLocaleLowerCase().indexOf(query) >= 0)) {
            return true;
        }
        var windows = row.quotaWindows || [];
        for (var i = 0; i < windows.length; ++i) {
            var w = windows[i] || {};
            if ((w.window && String(w.window).toLocaleLowerCase().indexOf(query) >= 0)
                || (w.kind && String(w.kind).toLocaleLowerCase().indexOf(query) >= 0)) {
                return true;
            }
        }
        return false;
    });
}

function groupOverviewSourceRows(rows) {
    var groups = [
        { key: "local_tool", label: i18n("AI tools"), rows: [] },
        { key: "provider", label: i18n("API services"), rows: [] }
    ];
    (rows || []).forEach(function(row) {
        var group = row && row.sourceKind === "local_tool" ? groups[0] : groups[1];
        group.rows.push(row);
    });
    return groups.filter(function(group) { return group.rows.length > 0; });
}

function availableMetric(backend, kind, window) {
    if (!backend) return null;
    var metrics = backend.metrics || [];
    for (var i = 0; i < metrics.length; i++) {
        var metric = metrics[i] || {};
        if (metric.kind !== kind || metric.available !== true) continue;
        if (window !== undefined && window !== null && (metric.window || "") !== window) continue;
        if (!Number.isFinite(Number(metric.value))) continue;
        return metric;
    }
    return null;
}

function isActualCostSource(source) {
    return ["billing_api", "usage_api", "actual_api"].indexOf(source || "unknown") >= 0;
}

function providerOutcomeBadgeKeys(usageSource, costSource, monitoringLevel, qualityClass) {
    var keys = [];
    function appendUnique(key) {
        if (key !== "" && keys.indexOf(key) < 0) keys.push(key);
    }

    if (usageSource === "actual_api" || usageSource === "usage_api") {
        appendUnique(monitoringLevel === "gateway_aggregate" ? "gateway_usage"
            : monitoringLevel === "actual_key_usage" ? "key_usage" : "provider_usage");
    } else if (usageSource === "estimated_from_usage") appendUnique("estimated_usage");
    else if (usageSource === "self_tracked") appendUnique("self_tracked");
    else if (usageSource === "browser_sync") appendUnique("browser_sync");
    else if (["model_discovery_api", "connectivity_read_only", "connectivity_probe"].indexOf(usageSource) >= 0)
        appendUnique("connectivity_only");

    if (costSource === "billing_api" || costSource === "usage_api" || costSource === "actual_api")
        appendUnique(monitoringLevel === "gateway_aggregate" ? "gateway_spend" : "provider_spend");
    else if (costSource === "estimated_from_usage") appendUnique("estimated_cost");
    else if (costSource === "connectivity_probe") appendUnique("connectivity_only");

    if (keys.length === 0 && qualityClass === "balance") appendUnique("provider_balance");
    if (keys.length === 0 && qualityClass === "connectivity") appendUnique("connectivity_only");
    return keys;
}

function hasCompatibleCostData(backend) {
    if (!backend) return false;
    var metrics = backend.metrics || [];
    var sawCostMetric = false;
    for (var i = 0; i < metrics.length; i++) {
        var metric = metrics[i] || {};
        if (metric.kind !== "cost") continue;
        sawCostMetric = true;
        if (metric.available === true && Number.isFinite(Number(metric.value))) return true;
    }
    if (sawCostMetric) return false;
    return ["billing_api", "usage_api", "actual_api", "estimated_from_usage"]
        .indexOf(backend.costSource || "unknown") >= 0;
}

/**
 * Format a date/time as a human-readable relative time string.
 * @param {Date} dateTime - The date to format
 * @returns {string} Relative time string (e.g., "just now", "5m ago")
 */
function formatRelativeTime(dateTime) {
    if (!dateTime) return "";
    var now = new Date();
    var diff = Math.floor((now - dateTime) / 1000);
    if (diff < 5) return i18n("just now");
    if (diff < 60) return i18n("%1s ago", diff);
    if (diff < 3600) return i18n("%1m ago", Math.floor(diff / 60));
    if (diff < 86400) return i18n("%1h ago", Math.floor(diff / 3600));
    return Qt.formatTime(dateTime, "hh:mm:ss");
}

/**
 * Get a theme-appropriate color for a usage percentage.
 * @param {number} percent - Usage percentage (0-100)
 * @param {object} theme - Kirigami.Theme reference
 * @returns {color} The appropriate status color
 */
function usageColor(percent, theme, warningThreshold, criticalThreshold) {
    var warning = warningThreshold || 80;
    var critical = criticalThreshold || 95;
    if (percent >= critical) return theme.negativeTextColor;
    if (percent >= warning) return theme.neutralTextColor;
    if (percent >= 50) return theme.neutralTextColor;
    return theme.positiveTextColor;
}

/**
 * Get a theme-appropriate color for rate limit remaining ratio.
 * @param {number} remaining - Remaining count
 * @param {number} total - Total limit
 * @param {object} theme - Kirigami.Theme reference
 * @returns {color} The appropriate status color
 */
function rateLimitColor(remaining, total, theme) {
    if (total <= 0) return theme.disabledTextColor;
    var ratio = remaining / total;
    if (ratio > 0.5) return theme.positiveTextColor;
    if (ratio > 0.2) return theme.neutralTextColor;
    return theme.negativeTextColor;
}

/**
 * Get a theme-appropriate color for budget spending ratio.
 * @param {number} spent - Amount spent
 * @param {number} budget - Budget limit
 * @param {object} theme - Kirigami.Theme reference
 * @returns {color} The appropriate status color
 */
function budgetColor(spent, budget, theme, warningThreshold) {
    if (budget <= 0) return theme.disabledTextColor;
    var ratio = spent / budget;
    var warning = (warningThreshold || 80) / 100.0;
    if (ratio < 0.5) return theme.positiveTextColor;
    if (ratio < warning) return theme.neutralTextColor;
    return theme.negativeTextColor;
}

function parseTimestamp(value) {
    if (value === undefined || value === null || value === "") return NaN;
    if (value instanceof Date) return value.getTime();
    if (typeof value === "number") return Number.isFinite(value) ? value : NaN;
    var parsed = Date.parse(value);
    return Number.isFinite(parsed) ? parsed : NaN;
}

function startOfDay(date) {
    return new Date(date.getFullYear(), date.getMonth(), date.getDate()).getTime();
}

/**
 * Format a timestamp with unambiguous, localized presentation.
 * style: "relative" | "dateTime" | "date" | "time"
 */
function formatWhen(value, style, locale, nowMs) {
    var ms = parseTimestamp(value);
    if (!Number.isFinite(ms)) return "";
    var d = new Date(ms);
    var now = new Date(nowMs !== undefined && nowMs !== null ? nowMs : Date.now());
    var time = Qt.formatTime(d, "hh:mm");
    if (style === "time") return time;
    var sameYear = d.getFullYear() === now.getFullYear();
    var date = Qt.formatDate(d, sameYear ? "d MMM" : "d MMM yyyy");
    if (style === "date") return date;
    if (style === "relative") {
        var dayDiff = Math.round((startOfDay(d) - startOfDay(now)) / 86400000);
        if (dayDiff === 0) return i18n("today %1", time);
        if (dayDiff === -1) return i18n("yesterday %1", time);
        if (dayDiff === 1) return i18n("tomorrow %1", time);
    }
    return i18nc("date, time", "%1, %2", date, time);
}

function formatDuration(ms) {
    var totalSeconds = Math.max(0, Math.round(Number(ms || 0) / 1000));
    var days = Math.floor(totalSeconds / 86400);
    var hours = Math.floor((totalSeconds % 86400) / 3600);
    var minutes = Math.floor((totalSeconds % 3600) / 60);
    if (days > 0) {
        return hours > 0
            ? i18n("%1 d %2 h", days, hours)
            : i18np("%1 day", "%1 days", days);
    }
    if (hours > 0) {
        return minutes > 0
            ? i18n("%1 h %2 min", hours, minutes)
            : i18np("%1 hour", "%1 hours", hours);
    }
    if (minutes > 0) {
        return i18np("%1 minute", "%1 minutes", minutes);
    }
    return i18n("< 1 min");
}

function formatResetCountdown(resetAt, nowMs) {
    var ms = parseTimestamp(resetAt);
    if (!Number.isFinite(ms)) return "";
    var now = nowMs !== undefined && nowMs !== null ? nowMs : Date.now();
    var diff = ms - now;
    if (diff <= 0) return i18n("Resetting soon");
    return i18n("Resets in %1 (%2)", formatDuration(diff), formatWhen(ms, "relative", null, now));
}

function sourceRetryText(row, nowMs) {
    var retryAt = SourceHealth.retryTime(row, row.nextActionKey);
    return SourceHealth.retryBlocked(retryAt, nowMs)
        ? i18n("Retry at %1", formatWhen(retryAt, "relative", Qt.locale(), nowMs)) : "";
}

function sourceObservationText(row, nowMs) {
    var observation = SourceHealth.dateMilliseconds(row.lastUsableObservationAt);
    return observation > 0 && observation <= nowMs
        ? i18n("Last observation: %1", formatWhen(observation, "dateTime", Qt.locale(), nowMs))
        : "";
}

function sourceActionLabel(row) {
    var action = row.nextActionKey || "";
    switch (action) {
    case "":
    case "none":
    case "wait_for_verification":
        return "";
    case "sign_in":
        return i18n("Open sign-in settings");
    case "add_credentials":
        return i18n("Add credential");
    case "replace_credentials":
        return i18n("Review credential");
    case "review_quota":
        return i18n("Review quota");
    default:
        return SourceHealth.refreshAction(action) ? i18n("Refresh")
            : i18n("Open source settings");
    }
}

function sourceAttentionText(row) {
    switch (row.attentionReasonKey) {
    case "authentication":
        return row.nextActionKey === "sign_in"
            ? i18n("Authentication failed. Sign in to this source.")
            : i18n("Authentication failed. Review the credentials.");
    case "needs_configuration":
    case "configuration":
        return i18n("Complete this source's configuration.");
    case "unavailable_locally":
        return i18n("Install the local tool, then check again.");
    case "permission":
        return i18n("This source needs read-only permission.");
    case "network":
        return i18n("This source could not connect.");
    case "timeout":
        return i18n("The request timed out.");
    case "rate_limit":
        return i18n("This source is waiting after a rate limit.");
    case "quota_exhausted":
        return i18n("The current quota is exhausted.");
    case "quota_critical":
        return i18n("The current quota is nearly exhausted.");
    case "budget_critical":
        return i18n("The configured budget has been reached.");
    case "stale_data":
        return i18n("The latest data is out of date.");
    case "quota_warning":
        return i18n("The current quota is running low.");
    case "budget_warning":
        return i18n("Spend is approaching the configured budget.");
    case "ready_to_verify":
        return i18n("Run the safe read-only verification.");
    default:
        return row.nextActionKey !== "none" ? (row.nextActionText || "") : "";
    }
}
