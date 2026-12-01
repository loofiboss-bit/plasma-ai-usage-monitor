pragma ComponentBehavior: Bound

import QtQuick
import org.kde.plasma.plasmoid
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM
import com.github.loofi.aiusagemonitor 1.0
import "components" as Components

KCM.SimpleKCM {
    id: alertsPage
    signal configurationChanged()

    property alias cfg_alertsEnabled: alertsSwitch.checked
    property alias cfg_warningThreshold: warningSlider.value
    property alias cfg_criticalThreshold: criticalSlider.value
    property alias cfg_notifyOnError: errorNotifySwitch.checked
    property alias cfg_notifyOnBudgetWarning: budgetNotifySwitch.checked
    property alias cfg_notifyOnDisconnect: disconnectNotifySwitch.checked
    property alias cfg_notifyOnReconnect: reconnectNotifySwitch.checked
    property alias cfg_notifyOnQuotaReset: quotaResetNotifySwitch.checked
    property alias cfg_favoriteOnlyWarnings: favoriteOnlyWarningsSwitch.checked
    property alias cfg_notificationCooldownMinutes: cooldownSlider.value
    property alias cfg_automaticUpdateChecks: automaticUpdateChecksSwitch.checked
    property alias cfg_notifyOnUpdate: updateNotifySwitch.checked
    property alias cfg_updateCheckInterval: updateCheckSpinBox.value

    property alias cfg_slackWebhookEnabled: slackWebhookSwitch.checked
    property alias cfg_discordWebhookEnabled: discordWebhookSwitch.checked
    property alias cfg_webhookCooldownMinutes: webhookCooldownSlider.value

    property var providerNotificationDraft: ({})
    property bool providerNotificationsDirty: false
    readonly property bool unsavedChanges: secretChanges.dirty || providerNotificationsDirty
    property string secretStatusMessage: ""
    property bool secretStatusError: false

    function webhookRuntimeSnapshot() {
        try {
            var value = JSON.parse(Plasmoid.configuration.webhookRuntimeSnapshot || "{}");
            var updated = Date.parse(value.timestamp || "");
            if (!value.sessionId || !isFinite(updated) || Date.now() - updated > 60000
                    || updated > Date.now() + 5000) return null;
            return value;
        } catch (error) {
            return null;
        }
    }

    function webhookRuntimeText(channel) {
        var snapshot = webhookRuntimeSnapshot();
        if (!snapshot) return i18n("%1: runtime status unknown; no recent status snapshot.", channel.toUpperCase());
        var result = snapshot.channels ? snapshot.channels[channel] : null;
        if (!result) return i18n("%1: no delivery recorded in this runtime session.", channel.toUpperCase());
        var time = result.timestamp
            ? new Date(result.timestamp).toLocaleString(Qt.locale(), Locale.ShortFormat) : "";
        if (result.status === "delivered")
            return i18n("%1: accepted by the endpoint (HTTP %2) at %3.", channel.toUpperCase(), result.httpStatus, time);
        var reason = result.reasonKey === "invalid-webhook-url" ? i18n("configure a valid HTTPS webhook")
            : result.reasonKey === "authentication-or-permission" ? i18n("check the endpoint credentials and permissions")
            : result.reasonKey === "rate-limited" ? i18n("the endpoint requested a later retry")
            : result.reasonKey === "timeout" ? i18n("the request timed out")
            : result.reasonKey === "channel-disabled" ? i18n("the channel was disabled")
            : result.reasonKey === "service-error" ? i18n("the endpoint returned a server error")
            : i18n("the endpoint did not accept the request");
        return i18n("%1: delivery failed (%2) at %3.", channel.toUpperCase(), reason, time);
    }

    // DND hours: config stores -1 (disabled) or 0-23 (hour).
    // ComboBox index: 0 = "Disabled", 1-24 = hours 0-23.
    property int cfg_dndStartHour: Plasmoid.configuration.dndStartHour
    property int cfg_dndEndHour: Plasmoid.configuration.dndEndHour

    property ProviderCatalog providerCatalog: ProviderCatalog {}
    readonly property var localToolNotificationEntries: {
        var keyMap = {
            "google-antigravity": "antigravityNotifications",
            "claude-code": "claudeCodeNotifications",
            "codex-cli": "codexNotifications",
            "github-copilot": "copilotNotifications",
            "cursor": "cursorNotifications",
            "windsurf": "windsurfNotifications",
            "jetbrains-ai": "jetbrainsAiNotifications"
        };
        var tools = SubscriptionPlanCatalog.tools() || [];
        var result = [];
        for (var i = 0; i < tools.length; ++i) {
            var tool = tools[i] || {};
            var configKey = keyMap[tool.key] || "";
            if (configKey) {
                result.push({
                    key: tool.key,
                    label: tool.label || tool.key,
                    notificationsConfigKey: configKey
                });
            }
        }
        return result;
    }

    property var channelDeliveryRows: []
    BudgetPolicyRepository {
        id: deliveryRepository
        // qmllint disable unresolved-type
        ownerId: "applet:" + String(Plasmoid["id"])
        // qmllint enable unresolved-type
        Component.onCompleted: { init(); alertsPage.channelDeliveryRows = deliveryStatus(); }
    }
    Timer {
        interval: 10000
        running: alertsPage.visible
        repeat: true
        onTriggered: alertsPage.channelDeliveryRows = deliveryRepository.deliveryStatus()
    }

    SecretsManager {
        id: alertSecrets

        onWalletOpenChanged: {
            if (walletOpen && !secretChanges.dirty) {
                alertsPage.loadWebhookSecrets();
            }
        }
    }

    SecretChangeSet {
        id: secretChanges
        store: alertSecrets
    }

    function loadWebhookSecrets() {
        refreshWebhookSecret("slack_webhook_url", slackWebhookField);
        refreshWebhookSecret("discord_webhook_url", discordWebhookField);
    }

    function refreshWebhookSecret(key, field) {
        if (alertSecrets.hasKey(key)) {
            field.text = "********";
        } else {
            field.text = "";
        }
    }

    function stageSecret(key, value) {
        if (value.length > 0) secretChanges.stageStore(key, value);
        else secretChanges.stageRemove(key);
        secretStatusMessage = "";
        secretStatusError = false;
    }

    function saveConfig() {
        var providers = providerCatalog.providers || [];
        for (var providerIndex = 0; providerIndex < providers.length; ++providerIndex) {
            var notificationKey = providers[providerIndex].notificationsConfigKey;
            if (notificationKey)
                Plasmoid.configuration[notificationKey] = !!providerNotificationDraft[notificationKey];
        }
        var tools = localToolNotificationEntries || [];
        for (var toolIndex = 0; toolIndex < tools.length; ++toolIndex) {
            var toolKey = tools[toolIndex].notificationsConfigKey;
            if (toolKey)
                Plasmoid.configuration[toolKey] = !!providerNotificationDraft[toolKey];
        }
        providerNotificationsDirty = false;
        var result = secretChanges.commit();
        secretStatusError = !result.ok;
        if (result.ok) {
            secretStatusMessage = result.appliedKeys.length > 0
                ? i18n("Webhook credentials saved securely in KDE Wallet.") : "";
            if (result.appliedKeys.length > 0) loadWebhookSecrets();
        } else if (result.message === "wallet-not-open") {
            secretStatusMessage = i18n("KDE Wallet is not open. Unlock it and retry Apply.");
        } else {
            secretStatusMessage = i18n("Some webhook credentials could not be saved. Retry Apply.");
            if (result.appliedKeys.indexOf("slack_webhook_url") >= 0) {
                refreshWebhookSecret("slack_webhook_url", slackWebhookField);
            }
            if (result.appliedKeys.indexOf("discord_webhook_url") >= 0) {
                refreshWebhookSecret("discord_webhook_url", discordWebhookField);
            }
        }
        if (!result.ok) {
            Qt.callLater(function() { alertsPage.configurationChanged(); });
        }
    }

    function notificationEnabled(notificationsConfigKey) {
        return !!providerNotificationDraft[notificationsConfigKey];
    }

    function setNotificationEnabled(notificationsConfigKey, enabled) {
        var next = Object.assign({}, providerNotificationDraft);
        next[notificationsConfigKey] = enabled;
        providerNotificationDraft = next;
        providerNotificationsDirty = true;
        configurationChanged();
    }

    function loadProviderNotifications() {
        var next = {};
        var providers = providerCatalog.providers || [];
        for (var index = 0; index < providers.length; ++index) {
            var key = providers[index].notificationsConfigKey;
            if (key) next[key] = !!Plasmoid.configuration[key];
        }
        var tools = localToolNotificationEntries || [];
        for (var toolIndex = 0; toolIndex < tools.length; ++toolIndex) {
            var toolKey = tools[toolIndex].notificationsConfigKey;
            if (toolKey) next[toolKey] = !!Plasmoid.configuration[toolKey];
        }
        providerNotificationDraft = next;
        providerNotificationsDirty = false;
    }

    function buildHourModel() {
        var items = [i18n("Disabled")];
        for (var h = 0; h < 24; h++) {
            items.push(h.toString().padStart(2, "0") + ":00");
        }
        return items;
    }

    Component.onCompleted: {
        loadProviderNotifications();
        if (alertSecrets.walletOpen) {
            loadWebhookSecrets();
        }
    }

    Component.onDestruction: providerNotificationDraft = ({})

    Components.SettingsFormLayout {

        Kirigami.InlineMessage {
            visible: alertsPage.secretStatusMessage.length > 0
            text: alertsPage.secretStatusMessage
            type: alertsPage.secretStatusError ? Kirigami.MessageType.Error : Kirigami.MessageType.Positive
            Layout.fillWidth: true
        }

        QQC2.Switch {
            id: alertsSwitch
            Kirigami.FormData.label: i18n("Enable alerts:")
            checked: Plasmoid.configuration.alertsEnabled
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: i18n("Rate Limit Thresholds")
        }

        ColumnLayout {
            Kirigami.FormData.label: i18n("Warning threshold:")
            enabled: alertsSwitch.checked
            spacing: Kirigami.Units.smallSpacing

            QQC2.Slider {
                id: warningSlider
                Layout.fillWidth: true
                from: 50
                to: 95
                stepSize: 5
                value: Plasmoid.configuration.warningThreshold

                onValueChanged: {
                    if (value >= criticalSlider.value) {
                        value = criticalSlider.value - 5;
                    }
                }
            }

            QQC2.Label {
                text: i18n("%1% of rate limit used", warningSlider.value)
                color: Kirigami.Theme.disabledTextColor
                Layout.alignment: Qt.AlignHCenter
            }

            QQC2.Label {
                text: i18n("Shows yellow warning indicator and optional notification")
                font.pointSize: Kirigami.Theme.smallFont.pointSize
                color: Kirigami.Theme.disabledTextColor
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
        }

        ColumnLayout {
            Kirigami.FormData.label: i18n("Critical threshold:")
            enabled: alertsSwitch.checked
            spacing: Kirigami.Units.smallSpacing

            QQC2.Slider {
                id: criticalSlider
                Layout.fillWidth: true
                from: 60
                to: 100
                stepSize: 5
                value: Plasmoid.configuration.criticalThreshold

                onValueChanged: {
                    if (value <= warningSlider.value) {
                        value = warningSlider.value + 5;
                    }
                }
            }

            QQC2.Label {
                text: i18n("%1% of rate limit used", criticalSlider.value)
                color: Kirigami.Theme.disabledTextColor
                Layout.alignment: Qt.AlignHCenter
            }

            QQC2.Label {
                text: i18n("Shows red critical indicator and urgent notification")
                font.pointSize: Kirigami.Theme.smallFont.pointSize
                color: Kirigami.Theme.disabledTextColor
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: i18n("Notification Types")
        }

        QQC2.Switch {
            id: errorNotifySwitch
            Kirigami.FormData.label: i18n("API errors:")
            enabled: alertsSwitch.checked
            checked: Plasmoid.configuration.notifyOnError
        }

        QQC2.Switch {
            id: budgetNotifySwitch
            Kirigami.FormData.label: i18n("Budget warnings:")
            enabled: alertsSwitch.checked
            checked: Plasmoid.configuration.notifyOnBudgetWarning
        }

        QQC2.Switch {
            id: disconnectNotifySwitch
            Kirigami.FormData.label: i18n("Provider disconnected:")
            enabled: alertsSwitch.checked
            checked: Plasmoid.configuration.notifyOnDisconnect
        }

        QQC2.Switch {
            id: reconnectNotifySwitch
            Kirigami.FormData.label: i18n("Provider reconnected:")
            enabled: alertsSwitch.checked
            checked: Plasmoid.configuration.notifyOnReconnect
        }

        QQC2.Switch {
            id: quotaResetNotifySwitch
            Kirigami.FormData.label: i18n("Quota reset ready:")
            enabled: alertsSwitch.checked
            checked: Plasmoid.configuration.notifyOnQuotaReset
        }

        QQC2.Switch {
            id: favoriteOnlyWarningsSwitch
            Kirigami.FormData.label: i18n("Favorites only for warnings:")
            enabled: alertsSwitch.checked
            checked: Plasmoid.configuration.favoriteOnlyWarnings
            text: i18n("Limit non-critical warnings to starred favorites")
        }

        QQC2.Label {
            text: i18n("Critical alerts always notify, even when a source is not starred.")
            enabled: alertsSwitch.checked
            opacity: alertsSwitch.checked ? 1.0 : 0.6
            font.pointSize: Kirigami.Theme.smallFont.pointSize
            color: Kirigami.Theme.disabledTextColor
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: i18n("Per-Provider Notifications")
        }

        QQC2.Label {
            text: i18n("Disable notifications for specific providers. Global types above still apply.")
            font.pointSize: Kirigami.Theme.smallFont.pointSize
            color: Kirigami.Theme.disabledTextColor
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }

        Repeater {
            model: alertsPage.providerCatalog.providers

            QQC2.Switch {
                required property var modelData
                checked: alertsPage.notificationEnabled(modelData.notificationsConfigKey)
                Kirigami.FormData.label: modelData.label + ":"
                enabled: alertsSwitch.checked
                onClicked: alertsPage.setNotificationEnabled(modelData.notificationsConfigKey, checked)
            }
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: i18n("Per-Tool Notifications")
        }

        QQC2.Label {
            text: i18n("Disable notifications for specific local or subscription tools. Global types above still apply.")
            font.pointSize: Kirigami.Theme.smallFont.pointSize
            color: Kirigami.Theme.disabledTextColor
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }

        Repeater {
            model: alertsPage.localToolNotificationEntries

            QQC2.Switch {
                required property var modelData
                checked: alertsPage.notificationEnabled(modelData.notificationsConfigKey)
                Kirigami.FormData.label: modelData.label + ":"
                enabled: alertsSwitch.checked
                onClicked: alertsPage.setNotificationEnabled(modelData.notificationsConfigKey, checked)
            }
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: i18n("Update Notifications")
        }

        QQC2.Switch {
            id: automaticUpdateChecksSwitch
            Kirigami.FormData.label: i18n("Check for new AI Usage Monitor releases:")
            checked: Plasmoid.configuration.automaticUpdateChecks
        }

        QQC2.Switch {
            id: updateNotifySwitch
            Kirigami.FormData.label: i18n("Notify on new version:")
            enabled: alertsSwitch.checked
            checked: Plasmoid.configuration.notifyOnUpdate
        }

        RowLayout {
            Kirigami.FormData.label: i18n("Check every:")
            enabled: automaticUpdateChecksSwitch.checked
            spacing: Kirigami.Units.smallSpacing

            QQC2.SpinBox {
                id: updateCheckSpinBox
                from: 1
                to: 168
                stepSize: 1
                value: Plasmoid.configuration.updateCheckInterval
            }

            QQC2.Label {
                text: i18n("hours")
                color: Kirigami.Theme.disabledTextColor
            }
        }

        QQC2.Label {
            text: i18n("Automatic checks contact GitHub for new AI Usage Monitor releases. Update notifications remain controlled separately.")
            font.pointSize: Kirigami.Theme.smallFont.pointSize
            color: Kirigami.Theme.disabledTextColor
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: i18n("Webhooks")
        }

        QQC2.Label {
            Kirigami.FormData.label: i18n("Recent budget delivery:")
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: {
                var rows = alertsPage.channelDeliveryRows;
                if (deliveryRepository.errorString.length > 0)
                    return i18n("Delivery history could not be opened. Check History and recovery settings.");
                if (rows.length === 0) return i18n("No channel deliveries recorded.");
                return rows.slice(0, 6).map(function(row) {
                    var state = row.status === "delivered" ? i18n("Accepted")
                        : row.status === "failed" ? i18n("Action required")
                        : row.status === "suppressed" ? i18n("Suppressed")
                        : row.status === "in_flight" ? i18n("Sending") : i18n("Retry pending");
                    var retry = row.status === "pending" && row.nextAttemptAt
                        ? i18n("; next attempt %1", new Date(row.nextAttemptAt).toLocaleString(Qt.locale(), Locale.ShortFormat)) : "";
                    return i18n("%1: %2 (%3 attempts)%4", row.channel.toUpperCase(), state, row.attempts, retry)
                        + (row.reasonKey === "invalid-webhook-url" ? i18n(" — Configure a valid HTTPS webhook.")
                           : row.reasonKey === "webhook-rejected" ? i18n(" — Check webhook permissions and credentials.")
                           : row.reasonKey === "rate-limited" ? i18n(" — The service requested a later retry.")
                           : row.reasonKey === "network-error" || row.reasonKey === "server-error" ? i18n(" — The service could not accept the notification.")
                           : row.reasonKey === "channel-disabled" ? i18n(" — Channel disabled.")
                           : row.reasonKey === "stale-event" || row.reasonKey === "superseded" ? i18n(" — Event no longer current.")
                           : row.reasonKey === "attempts-exhausted" ? i18n(" — Retry limit reached.") : "");
                }).join("\n");
            }
        }

        QQC2.Label {
            Kirigami.FormData.label: i18n("Recent direct delivery:")
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: alertsPage.webhookRuntimeText("slack") + "\n"
                + alertsPage.webhookRuntimeText("discord")
            Accessible.name: text
        }

        QQC2.Switch {
            id: slackWebhookSwitch
            Kirigami.FormData.label: i18n("Slack:")
            enabled: alertsSwitch.checked
            checked: Plasmoid.configuration.slackWebhookEnabled
        }

        QQC2.TextField {
            id: slackWebhookField
            Kirigami.FormData.label: i18n("Slack URL:")
            enabled: alertsSwitch.checked && slackWebhookSwitch.checked && alertSecrets.walletOpen
            echoMode: TextInput.Password
            placeholderText: i18n("Stored in KWallet")
            Layout.fillWidth: true
            onTextEdited: alertsPage.stageSecret("slack_webhook_url", text)
        }

        QQC2.Switch {
            id: discordWebhookSwitch
            Kirigami.FormData.label: i18n("Discord:")
            enabled: alertsSwitch.checked
            checked: Plasmoid.configuration.discordWebhookEnabled
        }

        QQC2.TextField {
            id: discordWebhookField
            Kirigami.FormData.label: i18n("Discord URL:")
            enabled: alertsSwitch.checked && discordWebhookSwitch.checked && alertSecrets.walletOpen
            echoMode: TextInput.Password
            placeholderText: i18n("Stored in KWallet")
            Layout.fillWidth: true
            onTextEdited: alertsPage.stageSecret("discord_webhook_url", text)
        }

        ColumnLayout {
            Kirigami.FormData.label: i18n("Webhook cooldown:")
            enabled: alertsSwitch.checked && (slackWebhookSwitch.checked || discordWebhookSwitch.checked)
            spacing: Kirigami.Units.smallSpacing

            QQC2.Slider {
                id: webhookCooldownSlider
                Layout.fillWidth: true
                from: 1
                to: 60
                stepSize: 1
                value: Plasmoid.configuration.webhookCooldownMinutes
            }

            QQC2.Label {
                text: i18n("%1 minutes", webhookCooldownSlider.value)
                color: Kirigami.Theme.disabledTextColor
                Layout.alignment: Qt.AlignHCenter
            }
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: i18n("Cooldown & Do Not Disturb")
        }

        ColumnLayout {
            Kirigami.FormData.label: i18n("Notification cooldown:")
            enabled: alertsSwitch.checked
            spacing: Kirigami.Units.smallSpacing

            QQC2.Slider {
                id: cooldownSlider
                Layout.fillWidth: true
                from: 1
                to: 60
                stepSize: 1
                value: Plasmoid.configuration.notificationCooldownMinutes
            }

            QQC2.Label {
                text: i18np("%1 minute between repeated notifications",
                            "%1 minutes between repeated notifications",
                            cooldownSlider.value)
                color: Kirigami.Theme.disabledTextColor
                Layout.alignment: Qt.AlignHCenter
                font.pointSize: Kirigami.Theme.smallFont.pointSize
            }
        }

        RowLayout {
            Kirigami.FormData.label: i18n("Do Not Disturb:")
            enabled: alertsSwitch.checked
            spacing: Kirigami.Units.smallSpacing

            QQC2.ComboBox {
                id: dndStartCombo
                model: alertsPage.buildHourModel()
                currentIndex: alertsPage.cfg_dndStartHour >= 0 ? alertsPage.cfg_dndStartHour + 1 : 0
                onCurrentIndexChanged: alertsPage.cfg_dndStartHour = currentIndex === 0 ? -1 : currentIndex - 1
            }

            QQC2.Label {
                text: i18n("to")
            }

            QQC2.ComboBox {
                id: dndEndCombo
                enabled: dndStartCombo.currentIndex > 0
                model: alertsPage.buildHourModel()
                currentIndex: alertsPage.cfg_dndEndHour >= 0 ? alertsPage.cfg_dndEndHour + 1 : 0
                onCurrentIndexChanged: alertsPage.cfg_dndEndHour = currentIndex === 0 ? -1 : currentIndex - 1
            }
        }

        QQC2.Label {
            enabled: alertsSwitch.checked
            text: i18n("Suppress all notifications during this time window. Set start to 'Disabled' to turn off DND.")
            font.pointSize: Kirigami.Theme.smallFont.pointSize
            color: Kirigami.Theme.disabledTextColor
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: i18n("Preview")
        }

        RowLayout {
            Kirigami.FormData.label: i18n("Status colors:")
            spacing: Kirigami.Units.largeSpacing

            RowLayout {
                spacing: Kirigami.Units.smallSpacing
                Rectangle { implicitWidth: 12; implicitHeight: 12; radius: 6; color: Kirigami.Theme.positiveTextColor }
                QQC2.Label { text: i18n("OK"); font.pointSize: Kirigami.Theme.smallFont.pointSize }
            }

            RowLayout {
                spacing: Kirigami.Units.smallSpacing
                Rectangle { implicitWidth: 12; implicitHeight: 12; radius: 6; color: Kirigami.Theme.neutralTextColor }
                QQC2.Label { text: i18n("Warning"); font.pointSize: Kirigami.Theme.smallFont.pointSize }
            }

            RowLayout {
                spacing: Kirigami.Units.smallSpacing
                Rectangle { implicitWidth: 12; implicitHeight: 12; radius: 6; color: Kirigami.Theme.negativeTextColor }
                QQC2.Label { text: i18n("Critical"); font.pointSize: Kirigami.Theme.smallFont.pointSize }
            }
        }
    }
}
