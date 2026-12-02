<!-- Generated from docs/user-guide/subscriptions.md by scripts/generate_wiki_docs.py; do not edit. -->
# Subscription & AI Tools

AI Usage Monitor supports **7 local coding assistants and AI subscription tools** alongside hosted API providers. A **tool-only setup** requires zero cloud API keys and works as a complete daily quota and activity monitor.

> [!IMPORTANT]
> Treat subscription cards as **local activity estimates** unless the card explicitly labels an authenticated live source (such as **Antigravity local**, **Codex local auth**, or **Browser Sync Labs**). Published plan caps and local custom limits never drive **Lowest live quota** or **Next live reset**.

## Supported AI tools

| Tool | Live Quota Source | Local Activity Tracking | Local Session Token History |
| --- | --- | --- | --- |
| **Google Antigravity 2.x** | Read-only localhost daemon (auto-detected plan, 5 h & weekly buckets, per-model rows) | — | — |
| **Codex CLI** | Automatic local `codex login` auth (5 h & weekly windows); optional Browser Sync fallback | Local state + plan tracking | Opt-in in **Settings → History** |
| **Claude Code** | Optional Browser Sync Labs (signed-in browser profile) | Local activity vs. session/weekly plan | Opt-in in **Settings → History** |
| **GitHub Copilot** | Optional GitHub token for organization seat metrics | Local activity + billing mode | — |
| **Cursor** | — | Local state watcher + plan estimate | — |
| **Windsurf** | — | Local state watcher + plan estimate | — |
| **JetBrains AI** | — | Local state watcher + plan estimate | — |

Open **Settings → Sources**, filter by **Detected tools**, enable the tools you use, choose the matching plan (automatic for Antigravity), and click **Apply**.

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/provider-settings.png" alt="Settings Sources showing detected Claude Code tool configuration" width="760"><br>
  <i>Enabling and configuring a detected local AI tool under Settings → Sources.</i>
</p>

---

## Google Antigravity 2.x

Antigravity monitoring is **opt-in** and supports the current **Antigravity 2.x Linux desktop app**.

- **Requirements:** Antigravity must be installed, running, and signed in.
- **What it reports:** Automatically detects your signed-in plan, displays shared **5-hour** and **weekly** quota buckets, and lists dynamic per-model quota rows returned for your account. Models without quota progress stay visible as available, and temporarily disabled models display their reported reason.
- **Strict security boundary:**
  - Connects **only** to a `language_server` process owned by the current Linux user listening on loopback (`127.0.0.1`/`::1`).
  - Validates both the Antigravity 2.x `resources/bin/language_server` layout and older extension layout, pinning the bundled localhost TLS certificate shipped with that executable.
  - Calls **only** the read-only `GetUserStatus` and `RetrieveUserQuotaSummary` RPCs.
  - Keeps the daemon CSRF token strictly in memory — never written to disk, logs, diagnostics, history, or exports.
  - Never launches Antigravity, signs in, or reads prompts, conversations, OAuth tokens, or caches.
- **Stale recovery:** If a temporary error occurs after a successful check, the last snapshot stays visible as **Stale**. After restarting or updating Antigravity, click **Refresh quota** in the source detail pane (after applying any pending changes).

> [!NOTE]
> `gemini.google.com` web usage is **not** included in the Antigravity card. The Gemini web app uses a separate quota system without a documented read-only local quota interface.

---

## Codex CLI

- **Automatic local-auth quota:** Once Codex CLI monitoring is enabled, the widget automatically uses your existing local Codex login (respecting `CODEX_HOME`) to fetch live **5-hour** and **weekly** quota windows at startup, on schedule, and upon enabling.
- **Independent of Browser Sync:** Automatic Codex local-auth refresh **never** reads browser cookies and continues working even if Browser Sync is off or its circuit breaker has tripped.
- **Fallback & auth expiry:** If local auth is missing, the card falls back to local plan tracking. If the endpoint returns HTTP `401`/`403`, the card displays **`Run codex login`** and pauses automatic retries until local credentials change. Run `codex login` in a terminal, then manually refresh.
- **Session token history:** Opt in independently under **Settings → History → Codex session data** to search and compare recorded session tokens by project, model, and date.

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/coding-sessions-detail.png" alt="Codex CLI Source Detail with live 5-hour quota window and Coding sessions summary" width="760"><br>
  <i>Codex CLI Source Detail combining its live provider-reported 5-hour quota window with a compact local Coding sessions summary.</i>
</p>

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/attention-state.png" alt="Critical Codex CLI quota alert in Overview" width="760"><br>
  <i>When a synchronized tool quota drops to critical levels, Overview moves it to Daily focus immediately.</i>
</p>

---

## Claude Code

- **Standard card:** Tracks local filesystem activity against your selected session and weekly plan preset.
- **Live session sync (optional):** Enabling **Browser Sync Labs** adds live session usage from a supported signed-in browser profile.
- **Session token history:** Separately enable **Claude Code session data** under **Settings → History**. It parses local Claude Code JSONL usage records without storing prompts, replies, conversation titles, or raw paths. See [Coding Sessions & Projects](Coding-Sessions).

---

## GitHub Copilot

- Tracks local activity and your selected billing mode.
- **Optional organization metrics:** Enter a GitHub token with the displayed read permission in the connection section (and optionally set the organization name under Advanced overrides). Staged credentials save to KWallet only when you click **Apply**.
- Historical Copilot premium requests are archived separately and are never used as a denominator for current AI credits.

---

## Local activity tracking (Cursor, Windsurf, JetBrains AI)

- Local watchers monitor tool-specific state directories outside the UI thread (capped at **4,000 entries per watched root** to stay lightweight).
- **Baseline first:** Enabling a watcher establishes a baseline; pre-existing files do not trigger fake fresh usage. Until new activity occurs, the tool displays **Waiting for local activity**.
- **Custom activity targets:** Counting local events against a custom target is a personal estimate — not a vendor entitlement or credit balance. Without an explicit target, local activity displays event counts with no fabricated percentage.

---

## Browser Sync Labs (off by default)

Open **Settings → Sources → Browser sync** to configure optional browser-session syncing for Claude or ChatGPT (and fallback for Codex).

> [!WARNING]
> Browser Sync Labs depends on undocumented web-app endpoints and may break when vendors change their web APIs. A failed sync never invalidates local activity tracking or automatic Codex local-auth refreshes.

**Checklist before enabling:**
1. Sign in to the service in your selected browser.
2. Close and reopen the browser once if its cookie database has not been initialized yet.
3. Ensure **KWallet** or **libsecret** is available for Chromium-family cookie decryption (including Chromium v130+ host-hash prefix support in `v27.0.0+`).
4. Select an explicit browser profile if auto-detection picks the wrong one.
5. Click **Apply** before running a test.

Temporary browser database snapshots (including WAL/SHM files) use strict owner-only permissions (`0700`/`0600`), and cookie values never enter QML, logs, diagnostics, history, or exports. See [Privacy & Security](Privacy-and-Security#browser-sync-labs--codex-local-auth).

---

## Public pricing & subscription evidence

Every plan price and allowance in the shipped subscription catalog carries its own official source links, review date, effective date, and expiry date:

- Valid through its expiry date, with a **30-day review SLO** (`stale` notice) and **90-day runtime hard expiry** — a recent catalog header cannot silently renew an unreviewed row.
- Missing, malformed, expired, or disputed entries become unavailable and appear under **Settings → Diagnostics → Data trust** with direct official reference links.
- Catalog expiry **never** invalidates a separately authenticated live account quota.
- JetBrains personal and commercial prices stay ranges when account type is unknown (never collapsed to minimum fees), and Windsurf/Devin transitions remain explicitly marked under review until verified.

---

**Next step:** [Coding Sessions & Projects](Coding-Sessions) · [Panel & Navigation](Panel-and-Navigation) · [Troubleshooting](Troubleshooting)
