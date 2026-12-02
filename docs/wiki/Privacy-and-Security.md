<!-- Generated from docs/user-guide/privacy-and-security.md by scripts/generate_wiki_docs.py; do not edit. -->
# Privacy & Security

AI Usage Monitor is **local-first**. It has **no telemetry**, no account service, no hosted backend, and no cloud sync.

## Local-first data boundary

```mermaid
flowchart LR
    subgraph Local["Your Computer (Local Only)"]
        KW["KWallet<br/>(API keys & webhook URLs)"]
        SQL["SQLite v9<br/>(History, policies, HMAC session index)"]
        CFG["Plasma Config<br/>(Non-secret preferences)"]
        AG["Antigravity Daemon<br/>(Loopback pinned TLS, RAM CSRF)"]
        UI["AI Usage Monitor<br/>(Plasma 6 + Native C++ Plugin)"]
        KW --> UI
        SQL <--> UI
        CFG <--> UI
        AG -->|"Read-only RPCs"| UI
    end

    subgraph External["Direct User-Enabled Endpoints (HTTPS)"]
        API["Enabled AI Provider APIs<br/>(Read-only usage / models)"]
        GH["GitHub Releases API<br/>(Optional update check)"]
        WH["Slack / Discord Webhooks<br/>(Optional allow-listed alerts)"]
    end

    UI -->|"Direct HTTPS"| API
    UI -.->|"Optional, toggleable"| GH
    UI -.->|"Optional, opt-in"| WH
```

---

## Where data is stored locally

| Data | Storage Location | Notes |
| --- | --- | --- |
| **Provider API keys & webhook URLs** | **KWallet** (`AI Usage Monitor` folder) | Never written to Plasma config files; no plaintext fallback if KWallet is locked or unavailable. |
| **Usage history, policies & sessions** | `~/.local/share/plasma-ai-usage-monitor/usage_history.db` | Local SQLite v9 database; forecasts are ephemeral and never written as raw provider facts. |
| **Widget preferences** | Plasma applet configuration (`KConfig`) | Non-secret settings only. |
| **Manual & scheduled exports** | User-selected directory | Atomic writes using explicit field allowlists. |

- **Separate Anthropic keys:** Standard and Admin API keys live in distinct KWallet entries and are never copied into each other.
- **Scoped identifiers stay local:** Model, project, workspace, service-tier, and line-item IDs remain in local SQLite data and are excluded from diagnostics, support reports, standard reports, webhook payloads, and Prometheus labels.
- **Configuration backups:** Schema-v3 backups omit all secrets, cookies, tokens, webhook URLs, and coding-session history. Because they can include policy scope identities needed to restore scoped budgets, treat explicit backup files as sensitive local files.

---

## Network traffic

- **Direct provider calls:** Enabled providers talk directly to their official HTTPS endpoints (plain HTTP is allowed **only** for loopback `127.0.0.1`, `localhost`, and `::1`).
- **Strictly read-only schedule:** Background refreshes never execute inference or billable model calls. Optional manual inference tests are explicitly labeled.
- **Update check (toggleable):** Checks `https://api.github.com/repos/loofiboss-bit/plasma-ai-usage-monitor/releases/latest` by default. Disable anytime under **Settings → Alerts → Update Notifications** without affecting monitoring.
- **Local forecasting:** Budget pacing and quota runway read local SQLite only and make zero network requests.
- **Prometheus endpoint (opt-in):** Binds to `127.0.0.1` by default. Enabling all-IPv4 (`0.0.0.0`) listening exposes unauthenticated, unencrypted metrics — always restrict with a firewall. Guardrail metrics expose only `source`, `risk`, and `value_class` (never model, project, workspace, policy ID, or API-key labels).
- **Slack & Discord webhooks (opt-in):** Policy notifications send an allow-listed payload (provider display name, risk state, coarse percentage class, period, local link text) and exclude URLs, account/scope/policy IDs, credentials, cookies, raw errors, and KWallet contents.
- **Zero provider mutations:** Budget Control never changes models, modifies provider budgets/credentials, revokes keys, or starts inference.

---

## KWallet & secret handling

- Secrets are read and written exclusively via **KWallet**.
- If KWallet is disabled or locked, secret-backed providers cannot load credentials — the widget refuses to fall back to insecure plaintext storage.

---

## Browser Sync Labs & Codex local auth

- **Browser Sync Labs** is **disabled by default**. Only enabling it permits reading a selected local browser profile to call the service directly using your existing authenticated session.
- **Isolation of cookie material:**
  - Temporary browser database copies (including WAL/SHM) use owner-only permissions (`0700` directory / `0600` files) and are cleaned up immediately.
  - Cookie values never cross into QML, logs, diagnostics, SQLite history, or exports.
  - Supports Chromium v130+ (`meta.version >= 24`) host-hash prefix stripping with per-browser-type cache isolation and per-session Safe Storage caching (`v27.0.0+`).
- **Codex local auth is independent:** Automatic Codex quota refreshes read local Codex CLI credentials directly and **never** inspect browser storage. An explicit Browser Sync check acts only as a fallback if local auth fails.

---

## Antigravity local monitoring

- Connects **only** to a `language_server` process owned by the current user listening on loopback.
- Validates the executable layout (`resources/bin/language_server` or legacy extension path) and pins the bundled localhost TLS certificate shipped with that Antigravity installation.
- Keeps the daemon CSRF token strictly in RAM — never logged, persisted, diagnosed, or exported.
- Calls only read-only `GetUserStatus` and `RetrieveUserQuotaSummary` RPCs; never reads prompts, conversations, OAuth tokens, logs, or `gemini.google.com` sessions.

---

## Local coding-session history

- Independently disabled for Codex and Claude Code until opted in and saved with **Apply**.
- Stores only allow-listed metadata: session/event timestamps, model ID, token categories (`input`, `output`, `cache_read`, `cache_write`), and coverage flags.
- **Never stores or logs:** prompts, assistant replies, conversation titles, full filesystem paths, or raw tool/session identities.
- **User-local HMAC keys:** Project and session identities are keyed with a random user-local HMAC key; friendly project aliases stay strictly local on this machine.
- **Excluded everywhere else:** Session records, aliases, and private identity keys are excluded from configuration backups, scheduled provider exports, diagnostics, Prometheus, and webhooks. Manual session exports (schema v1) assign export-local anonymous IDs and omit aliases, search text, paths, credentials, and raw identities.

---

## Redacted support reports

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/settings-diagnostics.png" alt="Settings Diagnostics view for inspecting health and generating safe support reports" width="760"><br>
  <i>Native Diagnostics builds redacted support reports in C++ from a strict field allowlist.</i>
</p>

- **Native Diagnostics (`Copy support report`):** Includes only allow-listed source IDs, readiness states, typed error kinds, next-action keys, install layers, and version alignment. Excludes endpoint hosts, query strings, account/project IDs, credentials, cookies, webhook URLs, free-form backend errors, and KWallet contents.
- **Plugin Recovery (`Copy report`):** Emits an even smaller 5-line bootstrap report omitting error details and paths.

---

## Removing local data

Uninstalling the RPM or package intentionally leaves user data intact:

1. **History & session records:** Delete via **Settings → History** (or remove `~/.local/share/plasma-ai-usage-monitor/usage_history.db*`).
2. **Stored API keys & webhooks:** Clear credentials in **Settings → Sources / Alerts** or remove only the AI Usage Monitor folder in **KWalletManager**.
   > [!CAUTION]
   > Do **not** delete your entire KDE Wallet just to remove AI Usage Monitor's credentials.

---

## Reporting a security vulnerability

Please report suspected vulnerabilities privately via [GitHub Security Advisories](https://github.com/loofiboss-bit/plasma-ai-usage-monitor/security/advisories/new) instead of opening a public issue. See [`SECURITY.md`](https://github.com/loofiboss-bit/plasma-ai-usage-monitor/blob/main/SECURITY.md) for supported release versions and disclosure timelines.

---

**Related pages:** [Configuration & Architecture](Configuration-and-Architecture) · [Troubleshooting](Troubleshooting) · [FAQ](FAQ)
