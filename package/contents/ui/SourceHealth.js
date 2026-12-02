.pragma library

function dateMilliseconds(value) {
    if (value === undefined || value === null || value === "") return 0;
    var date = value instanceof Date ? value : new Date(value);
    var milliseconds = date.getTime();
    return Number.isFinite(milliseconds) ? milliseconds : 0;
}

function retryBlocked(retryAfter, nowMs) {
    var retryAt = dateMilliseconds(retryAfter);
    var currentTime = nowMs === undefined ? Date.now() : nowMs;
    return retryAt > currentTime;
}

function canRequestAction(retryAfter, nowMs) {
    return !retryBlocked(retryAfter, nowMs);
}

function refreshAction(actionKey) {
    return actionKey === "verify_source" || actionKey === "refresh_stale_data"
        || actionKey === "check_network" || actionKey === "retry_later";
}

function retryTime(row, actionKey) {
    if (!refreshAction(actionKey)) return 0;
    return Math.max(dateMilliseconds(row.retryAfter),
        actionKey === "retry_later" ? dateMilliseconds(row.nextScheduledRefresh) : 0);
}
