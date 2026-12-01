#!/usr/bin/env python3
"""Validate catalog-driven KCM bindings and transactional secret hooks."""

from __future__ import annotations

import json
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CATALOG = ROOT / "package/contents/catalog/providers-v4.json"
CONFIG = ROOT / "package/contents/config/main.xml"
UI = ROOT / "package/contents/ui"


def fail(message: str) -> None:
    print(f"KCM contract check FAIL: {message}", file=sys.stderr)
    raise SystemExit(1)


def declared_cfg_properties(path: Path) -> set[str]:
    text = path.read_text(encoding="utf-8")
    return set(
        re.findall(
            r"\bproperty\s+(?:alias|bool|int|real|double|string|var)\s+cfg_([A-Za-z0-9_]+)",
            text,
        )
    )


def require_bindings(
    providers: list[dict], config_field: str, qml_file: str, *, capability: str | None = None
) -> None:
    path = UI / qml_file
    declared = declared_cfg_properties(path)
    missing: list[str] = []

    for provider in providers:
        if capability and capability not in provider.get("capabilities", []):
            continue
        config_key = provider.get("config", {}).get(config_field, "")
        if config_key and config_key not in declared:
            missing.append(f"{provider.get('key', '<unknown>')}:{config_key}")

    if missing:
        fail(f"{qml_file} lacks {config_field} bindings: {', '.join(missing)}")


def validate_secret_pages() -> None:
    for name in ("configProviders.qml", "configAlerts.qml"):
        text = (UI / name).read_text(encoding="utf-8")
        destruction_hooks = re.findall(
            r"Component\.onDestruction\s*:\s*(.*?)(?=\n\s*(?:Component\.|[A-Z][A-Za-z]+\s*\{|$))",
            text,
            re.S,
        )
        for hook in destruction_hooks:
            if re.search(r"\b(?:commit|storeKey|removeKey)\s*\(", hook):
                fail(f"{name} must not persist secrets from Component.onDestruction")
        if not re.search(r"\bunsavedChanges\s*:\s*secretChanges\.dirty\b", text):
            fail(f"{name} does not expose SecretChangeSet dirtiness")
        if not re.search(r"\bfunction\s+saveConfig\s*\(", text):
            fail(f"{name} does not commit from Plasma's saveConfig hook")

    providers = (UI / "configProviders.qml").read_text(encoding="utf-8")
    tool_details = (UI / "ConfigSubscriptions.qml").read_text(encoding="utf-8")
    for token in (
        "ConfigApplyGuard",
        "secretChanges.commit()",
        "protectFailedApply()",
        'stageSecret("copilot_github", value)',
        'removeSecret("copilot_github")',
    ):
        source = tool_details if token.startswith(('stageSecret("copilot', 'removeSecret("copilot')) else providers
        if token not in source:
            fail(f"shared Sources Apply flow is missing {token}")
    for token in ("required property var descriptor", "required property var controller", "required property var configPage"):
        if token not in tool_details:
            fail(f"tool detail component is missing its internal owner interface: {token}")


def validate_catalog_notifications(providers: list[dict]) -> None:
    text = (UI / "configAlerts.qml").read_text(encoding="utf-8")
    for token in (
        "providerCatalog.providers",
        "notificationsConfigKey",
        "providerNotificationDraft",
        "Plasmoid.configuration[notificationKey]",
    ):
        if token not in text:
            fail(f"configAlerts.qml lacks dynamic notification binding: {token}")
    hardcoded = re.findall(r"\bcfg_[a-z0-9]+NotificationsEnabled\b", text)
    if hardcoded:
        fail(f"configAlerts.qml contains hardcoded provider notifications: {', '.join(sorted(set(hardcoded)))}")
    if any(not provider.get("config", {}).get("notifications") for provider in providers):
        fail("every provider must declare its notification config key")


def validate_diagnostics() -> None:
    diagnostics_path = UI / "configDiagnostics.qml"
    command_policy_path = UI / "DiagnosticsCommands.js"
    text = diagnostics_path.read_text(encoding="utf-8")
    command_policy = command_policy_path.read_text(encoding="utf-8")
    forbidden = ("konsole --hold", "sh -c", "install_doctor.sh", "show_installed_versions.sh")
    for path, source in ((diagnostics_path, text), (command_policy_path, command_policy)):
        found = [token for token in forbidden if token in source]
        if found:
            fail(f"{path.name} contains shell-launch tokens: {', '.join(found)}")
    for token in (
        'import "DiagnosticsCommands.js" as DiagnosticsCommands',
        "DiagnosticsCommands.versionCheckCommand(systemInfo.productType)",
        "clipboard.setText(diagnosticsPage.versionCheckCommand)",
    ):
        if token not in text:
            fail(f"Diagnostics version-check copy contract is missing: {token}")
    for token in (
        'productType === "fedora"',
        'return "plasmashell --version; rpm -q plasma-ai-usage-monitor"',
        'return "plasmashell --version"',
    ):
        if token not in command_policy:
            fail(f"Diagnostics command policy is missing: {token}")
    if "diagnosticsPage.systemInfo.nativePluginVersion" not in text:
        fail("Diagnostics must display the detected native plugin version")
    if not re.search(r'troubleshootingUrl:\s*"https://', text):
        fail("Diagnostics troubleshooting action must use HTTPS")
    if "Qt.resolvedUrl" in text:
        fail("Diagnostics actions must not depend on repository-relative files")
    for token in (
        "AppInfo.systemDiagnostics(frontendVersion)",
        "AppInfo.databaseDiagnostics()",
        "AppInfo.buildSupportReport",
        "diagnosticsSourceSnapshot",
        "providerGuideUrl",
        "providerCatalogUrl",
        "subscriptionGuideUrl",
    ):
        if token not in text:
            fail(f"Diagnostics is missing the native recovery contract: {token}")

    bootstrap = (UI / "DependencyBootstrap.qml").read_text(encoding="utf-8")
    controller = (UI / "DependencyBootstrapController.qml").read_text(encoding="utf-8")
    platform_terms = [term for term in ("Fedora", "COPR", "dnf", "rpm") if term in bootstrap]
    if platform_terms:
        fail(f"Missing-plugin recovery contains platform-specific guidance: {', '.join(platform_terms)}")
    if "required property string supportReport" not in bootstrap or "Copy report" not in bootstrap:
        fail("Missing-plugin recovery does not expose a copyable support report")
    if "function supportReport()" not in controller or "Native status:" not in controller:
        fail("Missing-plugin support report does not classify the bootstrap state")


def validate_source_choice_settings() -> None:
    providers = (UI / "configProviders.qml").read_text(encoding="utf-8")
    source_list = (UI / "ProviderSourceList.qml").read_text(encoding="utf-8")
    details = (UI / "ProviderSourceDetails.qml").read_text(encoding="utf-8")
    general = (UI / "configGeneral.qml").read_text(encoding="utf-8")
    onboarding = (UI / "onboarding" / "SetupConfigureStep.qml").read_text(encoding="utf-8")
    tool_details = (UI / "ConfigSubscriptions.qml").read_text(encoding="utf-8")

    if providers.count("ProviderSourceDetails {") != 1 or "ProviderSourceList {" not in providers:
        fail("Providers Settings must render one catalog-driven master/detail surface")
    config_model = (ROOT / "package" / "contents" / "config" / "config.qml").read_text(encoding="utf-8")
    if providers.count("ConfigSubscriptions {") != 1 or "configSubscriptions.qml" in config_model:
        fail("Sources must render shared AI-tool details without a separate subscriptions page")
    if "ProviderSettingsController" not in providers or "detectedLocalSources" not in providers:
        fail("Providers Settings must include deterministic selection and detected local sources")
    for token in ("activeFocusOnTab: true", "Keys.onUpPressed", "Keys.onDownPressed"):
        if token not in source_list:
            fail(f"Provider source list is missing its keyboard contract: {token}")
    if "CredentialEditor" not in details or "CredentialEditor" not in onboarding:
        fail("Settings and onboarding must share the credential editor")
    if 'i18n("Live quota")' not in tool_details:
        fail("AI-tool details must label actual_quota as Live quota")
    if "Data source: %1" not in onboarding:
        fail("onboarding must describe the selected source data directly")
    if "Local-First" in general or "presetCombo" in general:
        fail("General Settings still contains misleading presets")
    if "enabledProviders" not in general or "cfg_advancedSettingsMode ? generalPage.enabledProviders" not in general:
        fail("per-source intervals must be advanced-only and limited to enabled sources")

    config_model = (ROOT / "package" / "contents" / "config" / "config.qml").read_text(encoding="utf-8")
    if 'name: i18n("Subscriptions")' in config_model:
        fail("Subscriptions must not remain a separate navigation category")


def validate_budget_control() -> None:
    page = (UI / "configBudget.qml").read_text(encoding="utf-8")
    store = (UI / "components" / "BudgetPolicyDraftStore.qml").read_text(
        encoding="utf-8"
    )
    editor = (UI / "components" / "BudgetPolicyEditor.qml").read_text(
        encoding="utf-8"
    )
    config_model = (ROOT / "package" / "contents" / "config" / "config.qml").read_text(
        encoding="utf-8"
    )

    if 'name: i18n("Budget Control")' not in config_model:
        fail("the budget settings category must be visibly named Budget Control")
    for token in (
        "BudgetPolicyRepository",
        "BudgetPolicyDraftStore",
        "function saveConfig()",
        "Component.onDestruction:",
        "policyDrafts.discard()",
        "deleteDialog.open()",
        "activeFocusOnTab: true",
        "Accessible.name",
    ):
        if token not in page:
            fail(f"Budget Control is missing its staged editor contract: {token}")
    for config_qml in sorted(UI.glob("config*.qml")):
        content = config_qml.read_text(encoding="utf-8")
        for handler in ("Component.onDestruction:", "Component.onCompleted:"):
            top_level = re.findall(rf"^    {re.escape(handler)}", content, flags=re.MULTILINE)
            if len(top_level) > 1:
                fail(f"{config_qml.name} defines duplicate top-level {handler}")
    for retired in ("DailyBudget", "MonthlyBudget"):
        if re.search(rf"\bcfg_[A-Za-z0-9_]*{retired}\b", page):
            fail(f"Budget Control still binds the hidden legacy {retired} inventory")
    if "replacePolicies(payload)" not in store or "function apply()" not in store:
        fail("BudgetPolicyDraftStore lacks its atomic Apply boundary")
    if re.search(r"repository\.(?:createPolicy|updatePolicy|deletePolicy|setPolicyEnabled)\s*\(", editor):
        fail("BudgetPolicyEditor writes through the repository during field navigation")
    for token in (
        "supportedBudgetScopes",
        "Live threshold preview",
        "scopeIdentity",
        "warningPercent",
        "criticalPercent",
        "setSnoozedUntilNextPeriod",
    ):
        if token not in editor:
            fail(f"Budget policy editor is missing: {token}")


def main() -> None:
    try:
        catalog = json.loads(CATALOG.read_text(encoding="utf-8"))
        config_root = ET.parse(CONFIG).getroot()
    except (json.JSONDecodeError, ET.ParseError, OSError) as exc:
        fail(str(exc))

    providers = catalog.get("providers", [])
    if not isinstance(providers, list):
        fail("provider catalog does not contain a providers list")

    config_keys = {
        element.attrib["name"]
        for element in config_root.iter()
        if element.tag.endswith("entry") and "name" in element.attrib
    }
    for provider in providers:
        for field, key in provider.get("config", {}).items():
            if field != "key" and key not in config_keys:
                fail(f"{provider.get('key')} config.{field} references missing KConfig key {key}")

    require_bindings(providers, "refreshInterval", "configGeneral.qml")
    validate_catalog_notifications(providers)
    require_bindings(providers, "enabled", "configProviders.qml")
    require_bindings(providers, "model", "configProviders.qml")
    validate_secret_pages()
    validate_diagnostics()
    validate_source_choice_settings()
    validate_budget_control()

    print(
        f"KCM contract check OK: {len(providers)} providers, staged budget policies, transactional secrets, safe diagnostics"
    )


if __name__ == "__main__":
    main()
