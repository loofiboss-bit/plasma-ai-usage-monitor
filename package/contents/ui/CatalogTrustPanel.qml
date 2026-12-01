pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import org.kde.plasma.components as PlasmaComponents
import org.kde.kirigami as Kirigami
import com.github.loofi.aiusagemonitor 1.0

ColumnLayout {
    id: panel

    spacing: Kirigami.Units.smallSpacing

    Repeater {
        model: [
            {
                label: i18n("Providers"),
                schemaVersion: ProviderPricingCatalog.schemaVersion,
                catalogVersion: ProviderPricingCatalog.catalogVersion,
                lastReviewed: ProviderPricingCatalog.lastReviewed,
                runtimeScraping: ProviderPricingCatalog.runtimeScraping,
                verificationState: ProviderPricingCatalog.verificationState,
                sequence: ProviderPricingCatalog.sequence,
                hardExpiresAt: ProviderPricingCatalog.hardExpiresAt,
                estimatesAllowed: ProviderPricingCatalog.estimatesAllowed,
                freshnessSloDays: ProviderPricingCatalog.freshnessSloDays,
                valid: ProviderPricingCatalog.valid,
                stale: ProviderPricingCatalog.stale,
                manualReviewCount: ProviderPricingCatalog.manualReviewCount,
                sourceConflictCount: ProviderPricingCatalog.sourceConflictCount,
                reviewItems: ProviderPricingCatalog.reviewItems
            },
            {
                label: i18n("Subscriptions"),
                schemaVersion: SubscriptionPlanCatalog.schemaVersion,
                catalogVersion: SubscriptionPlanCatalog.catalogVersion,
                lastReviewed: SubscriptionPlanCatalog.lastReviewed,
                runtimeScraping: SubscriptionPlanCatalog.runtimeScraping,
                verificationState: "packaged",
                sequence: 0,
                hardExpiresAt: "",
                estimatesAllowed: true,
                freshnessSloDays: 30,
                valid: SubscriptionPlanCatalog.valid,
                stale: SubscriptionPlanCatalog.stale,
                manualReviewCount: SubscriptionPlanCatalog.manualReviewCount,
                sourceConflictCount: SubscriptionPlanCatalog.sourceConflictCount,
                reviewItems: SubscriptionPlanCatalog.reviewItems
            }
        ]

        delegate: ColumnLayout {
            id: catalogRow
            required property var modelData
            Layout.fillWidth: true
            spacing: Kirigami.Units.smallSpacing

            RowLayout {
                Layout.fillWidth: true
                spacing: Kirigami.Units.smallSpacing

                Kirigami.Icon {
                    source: catalogRow.modelData.valid
                            && !catalogRow.modelData.stale
                            && !catalogRow.modelData.runtimeScraping
                        ? "dialog-ok" : "dialog-warning"
                    Layout.preferredWidth: Kirigami.Units.iconSizes.small
                    Layout.preferredHeight: Kirigami.Units.iconSizes.small
                    color: catalogRow.modelData.valid
                           && !catalogRow.modelData.stale
                           && !catalogRow.modelData.runtimeScraping
                        ? Kirigami.Theme.positiveTextColor
                        : Kirigami.Theme.neutralTextColor
                }

                PlasmaComponents.Label {
                    Layout.fillWidth: true
                    text: i18nc("catalog summary separator", "%1 — %2",
                        i18n("%1: schema %2, catalog %3, sequence %4, reviewed %5, state %6",
                             catalogRow.modelData.label,
                             catalogRow.modelData.schemaVersion,
                             catalogRow.modelData.catalogVersion,
                             catalogRow.modelData.sequence || i18n("n/a"),
                             catalogRow.modelData.lastReviewed,
                             catalogRow.modelData.verificationState),
                        i18n("expires %1, estimates %2, runtime scraping %3, review items %4, conflicts %5",
                             catalogRow.modelData.hardExpiresAt || i18n("not set"),
                             catalogRow.modelData.estimatesAllowed ? i18n("allowed") : i18n("stopped"),
                             catalogRow.modelData.runtimeScraping ? i18n("enabled") : i18n("disabled"),
                             catalogRow.modelData.manualReviewCount,
                             catalogRow.modelData.sourceConflictCount))
                    wrapMode: Text.WordWrap
                }
            }

            PlasmaComponents.Label {
                Layout.fillWidth: true
                Layout.leftMargin: Kirigami.Units.largeSpacing
                visible: catalogRow.modelData.label === i18n("Providers")
                    && !catalogRow.modelData.estimatesAllowed
                text: catalogRow.modelData.verificationState === "expired"
                    ? i18n("The provider price catalog has expired. New local cost estimates are unavailable; actual billing values remain available.")
                    : i18n("Local cost estimates are unavailable under this catalog policy. Actual billing values remain available.")
                wrapMode: Text.WordWrap
                color: Kirigami.Theme.neutralTextColor
            }

            Repeater {
                model: catalogRow.modelData.reviewItems

                delegate: RowLayout {
                    id: reviewRow
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: Kirigami.Units.smallSpacing

                    Kirigami.Icon {
                        source: reviewRow.modelData.sourceConflict
                            ? "dialog-error" : "dialog-warning"
                        Layout.preferredWidth: Kirigami.Units.iconSizes.small
                        Layout.preferredHeight: Kirigami.Units.iconSizes.small
                        color: reviewRow.modelData.sourceConflict
                            ? Kirigami.Theme.negativeTextColor
                            : Kirigami.Theme.neutralTextColor
                    }

                    PlasmaComponents.Label {
                        Layout.fillWidth: true
                        text: {
                            var reason = reviewRow.modelData.sourceConflict
                                ? (reviewRow.modelData.sourceConflictReason
                                   || reviewRow.modelData.reviewReason)
                                : reviewRow.modelData.reviewReason;
                            if (!reason || reason.length === 0) {
                                reason = reviewRow.modelData.source
                                    || i18n("Needs maintainer review before it can be shown as exact.");
                            }
                            return i18n(
                                "%1: %2", reviewRow.modelData.label, reason);
                        }
                        wrapMode: Text.WordWrap
                        font.pointSize: Kirigami.Theme.smallFont.pointSize
                    }
                }
            }
        }
    }
}
