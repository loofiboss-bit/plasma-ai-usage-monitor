pragma ComponentBehavior: Bound

import QtQuick

QtObject {
    required property var favoriteIds
    required property var enabledSources
    property string scope: "automatic"
    property string configuredSourceId: ""
    property string selectedFavoriteId: ""

    readonly property var enabledNames: {
        var names = new Map();
        for (const row of enabledSources)
            names.set(row.stableId, row.displayName || row.stableId);
        return names;
    }
    readonly property var eligibleIds: [...new Set(favoriteIds.filter(id => enabledNames.has(id)))]
    readonly property bool canCycle: scope === "automatic" && eligibleIds.length > 1
    readonly property string sourceId: scope === "source" ? configuredSourceId
        : scope === "automatic" && eligibleIds.indexOf(selectedFavoriteId) >= 0
            ? selectedFavoriteId : ""
    readonly property var sourceIds: scope === "source" || sourceId !== ""
        ? [sourceId] : scope === "automatic" && eligibleIds.length > 0 ? eligibleIds : null
    readonly property string scopeText: scope === "source" || sourceId !== ""
        ? i18n("Source: %1", enabledNames.get(sourceId) || i18n("Selected source unavailable"))
        : sourceIds !== null ? i18n("Favorites") : i18n("All sources")

    onEligibleIdsChanged: {
        if (selectedFavoriteId !== "" && eligibleIds.indexOf(selectedFavoriteId) < 0)
            selectedFavoriteId = "";
    }
    onScopeChanged: selectedFavoriteId = ""

    function cycle(direction) {
        if (!canCycle || (direction !== 1 && direction !== -1)) return false;
        var next = eligibleIds.indexOf(selectedFavoriteId) + direction;
        if (next >= eligibleIds.length) next = -1;
        else if (next < -1) next = eligibleIds.length - 1;
        selectedFavoriteId = next < 0 ? "" : eligibleIds[next];
        return true;
    }
}
