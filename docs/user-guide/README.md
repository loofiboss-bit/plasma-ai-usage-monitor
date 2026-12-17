<p align="center">
  <img src="../../assets/logo.png" alt="AI Usage Monitor logo" width="140">
</p>

<h1 align="center">AI Usage Monitor for KDE Plasma 6</h1>

<p align="center">
  <b>Local-first KDE Plasma 6 widget for AI API usage, costs, live tool quotas, budget guardrails, and coding-session history.</b><br>
  No telemetry · Secrets stay in KWallet · History stays in local SQLite · Current release: <b>v27.0.1</b>
</p>

<p align="center">
  <a href="installation.md"><b>Install</b></a> ·
  <a href="getting-started.md"><b>First Setup</b></a> ·
  <a href="gallery.md"><b>Visual Gallery</b></a> ·
  <a href="provider-capabilities.md"><b>Provider Matrix</b></a> ·
  <a href="troubleshooting.md"><b>Troubleshooting</b></a> ·
  <a href="faq.md"><b>FAQ</b></a>
</p>

---

<p align="center">
  <img src="../wiki-assets/panel-lowest-quota-strip.png" alt="AI Usage Monitor compact widget in the KDE Plasma 6 panel showing 28% Codex CLI" width="880"><br>
  <i>Compact Plasma 6 panel showing the lowest live synchronized quota — scroll to cycle favorites or click to open the popup.</i>
</p>

<p align="center">
  <img src="../../assets/screenshots/overview-popup.png" alt="AI Usage Monitor Overview popup in Breeze Dark" width="540"><br>
  <i>Action-first Overview popup keeping actual provider spend, local estimates, account balances, and fixed fees strictly separate. All screenshots use synthetic data on Fedora KDE Plasma 6 (Breeze Dark).</i>
</p>

## What's new in v27.0.1 (Reliable Daily Monitoring)

- **Breeze UI & visual polish (`27.0.1`):** Fixed duplicate text painting behind editable Breeze `ComboBox` fields (`Budget Control` currency and `Sources` model override), card-border clipping in Insights, 5-line `Support report` visibility in Plugin Recovery, full-height Guided First Success, full-width source section dividers, and wide session-row alignment.
- **Reliable daily workflow (`27.0.0`):** Panel favorite cycling tracks sources by stable ID with context-menu actions and tooltip identification; KDE notifications route directly to their source or budget policy; quota-reset notices verify fresh per-window observations and survive temporary DND/cooldown suppression; popup opens without the legacy 500 ms loader delay.
- **Cross-tool session comparisons:** In **All tools**, session comparisons resolve local project aliases and annotate incomplete token coverage before computing ratios.
- **Packaging & compatibility:** Fedora 44 and 45 COPR packages ship both the Plasma widget and matching `27.0.1` native Qt plugin; GitHub Releases provides a verified Arch Linux `PKGBUILD`. Existing SQLite v9 history, configuration schema v3 settings, local aliases, and session opt-ins upgrade seamlessly.

See [Release History & Roadmap](release-history.md) for full version details and upcoming v28 plans.

> [!IMPORTANT]
> **Two parts are required:** AI Usage Monitor needs both the **Plasma 6 QML widget** and the matching **compiled native Qt plugin**. Fedora COPR, the Arch `PKGBUILD`, and the source installer install both automatically. The KDE Store `.plasmoid` contains the frontend only — install the matching native plugin first. See [Installation](installation.md).

## Choose your starting path

```mermaid
flowchart LR
    Start["New to AI Usage Monitor"] --> Install["1. Install Widget + Plugin"]
    Install --> Choice{"What do you want to track first?"}
    Choice -->|"Local coding logs"| Sessions["Enable Codex / Claude Code<br/>session history"]
    Choice -->|"Live tool quotas"| Tools["Enable Antigravity / Codex /<br/>AI Tools"]
    Choice -->|"API spend & usage"| Providers["Configure OpenAI / Anthropic /<br/>OpenRouter / LiteLLM / DeepSeek"]
    Sessions --> Daily["Daily Monitoring, Panel Modes,<br/>Budgets & Insights"]
    Tools --> Daily
    Providers --> Daily
```

| I want to… | Go to |
| --- | --- |
| Install on Fedora COPR, Arch Linux, or from source | [Installation](installation.md) |
| Complete **Guided first success** and add a first source | [Getting Started](getting-started.md) |
| Browse all v27.0.1 views and settings screens | [Visual Gallery](gallery.md) |
| Check what each of the 18 API providers can actually report | [Provider Capabilities](provider-capabilities.md) |
| Understand actual vs. estimated vs. unavailable values | [Understanding the Data](understanding-data.md) |
| Configure API providers (OpenAI, Anthropic, LiteLLM, OpenRouter, etc.) | [API Providers](providers.md) |
| Monitor Antigravity 2.x, Codex CLI, Claude Code, Copilot, Cursor, Windsurf, JetBrains | [Subscription & AI Tools](subscriptions.md) |
| Search and compare local Codex & Claude Code sessions by project and model | [Coding Sessions & Projects](coding-sessions.md) |
| Customize Plasma panel modes, favorites, and keyboard shortcuts | [Panel & Navigation](panel-and-navigation.md) |
| Set up deterministic Budget Control policies and quota-runway guardrails | [Budget Control & Runway](runway-guardrails.md) |
| Use SQLite History, Insights, JSON/CSV exports, Prometheus, Grafana, and webhooks | [History, Insights & Integrations](history-and-integrations.md) |
| Review schemas, runtime architecture, or build from source | [Configuration & Architecture](configuration-and-architecture.md) |
| Audit KWallet storage, network traffic, and privacy guarantees | [Privacy & Security](privacy-and-security.md) |
| Fix version mismatches, API errors, or collect a safe support report | [Troubleshooting](troubleshooting.md) |
| Read quick answers to common questions | [FAQ](faq.md) |

## Core design principles

1. **Truthful data boundaries:** Scheduled provider refreshes are strictly read-only and never run billable inference. Connectivity checks are never disguised as zero usage, and currencies are never silently converted or summed.
2. **Local-first privacy:** API keys and webhook URLs stay in **KWallet**. Usage history, budget policies, and optional coding-session indexes stay in a local **SQLite v9** database. Prompts, replies, conversation titles, and raw file paths are never persisted.
3. **Tool-only setups are first-class:** You do not need any cloud API key to monitor local coding-session tokens or live tool quotas.
4. **Deterministic analysis & guardrails:** Insights and Budget Control require documented sample counts and coverage thresholds before displaying forecasts, explaining exactly why a result is unavailable instead of guessing.

## Before asking for help

Open **Settings → Diagnostics** to verify matching frontend and native-plugin versions, install layers, database health, KWallet status, and catalog freshness. Use **Copy support report** to generate a redacted report that excludes credentials, endpoint hosts, account IDs, project IDs, and KWallet values.

---

**Next step:** [Installation](installation.md) · [Getting Started](getting-started.md) · [Visual Gallery](gallery.md)
