<!-- Generated from docs/user-guide/faq.md by scripts/generate_wiki_docs.py; do not edit. -->
# Frequently Asked Questions (FAQ)

Quick answers to the most common installation, data, privacy, and provider questions.

---

## Installation & Compatibility

### Why does the KDE Store download also need a native plugin?
AI Usage Monitor uses a compiled C++/Qt 6 plugin for KWallet integration, SQLite history and session indexing, pinned-TLS Antigravity daemon RPCs, browser cookie decryption, budget pacing, and the local Prometheus server. The KDE Store only distributes QML `.plasmoid` archives, so the matching compiled plugin must be installed via **Fedora COPR**, the **Arch Linux `PKGBUILD`**, or a **source build**.
- **Fedora users:** Install solely from [Fedora COPR](Installation#fedora-copr-recommended-on-fedora) — do not install the KDE Store package separately.

### Does AI Usage Monitor work on KDE Plasma 5 or Flatpak?
No. It requires **KDE Plasma 6 / Qt 6 / KF6**. Plasma 5 and the old Flatpak scaffold are unsupported.

### Will updating wipe my API keys, history, or project aliases?
No. Updating from `v24.x`, `v25.x`, `v26.x`, or `v27.0.0` to `v27.0.1` preserves all KWallet credentials, Plasma preferences, SQLite v9 usage/session history, Budget Control policies, and local project aliases. Always **log out and back in** after updating so Plasma loads the matching compiled plugin binary.

---

## Usage, Costs & Providers

### Does the widget make billable AI inference calls in the background?
**Never.** Every scheduled provider refresh uses strictly read-only endpoints (such as `/organization/usage/completions`, `/organization/costs`, `/key`, `/spend/logs`, `/user/balance`, or `/models`). Any manual inference test is explicitly labeled and triggered only when you click it.

### Why do Gemini, Mistral, Groq, xAI, Cerebras, or Perplexity show "Connectivity only" instead of spend?
Those providers currently do not expose a read-only account billing/usage API that the widget can poll safely. Rather than inventing fake numbers or guessing your bill from static docs, AI Usage Monitor labels them transparently as **Connectivity only** (confirming key and endpoint availability). See [Provider Capabilities](Provider-Capabilities) for the full 18-provider contract.

### Why does OpenAI or Anthropic return HTTP 403 even though my API key works for chat?
Organization usage and cost endpoints on OpenAI and Anthropic require dedicated **Admin API keys** with read-only organization reporting permissions. Standard project/inference keys are rejected with `403` by those endpoints. On Anthropic, you can keep both your standard key and your Admin key in their separate slots simultaneously.

### Can I use AI Usage Monitor without any cloud API keys?
**Yes.** Tool-only setups are first-class citizens:
- Track live **Google Antigravity 2.x** or **Codex CLI** quota windows without configuring an API provider.
- Enable local **Codex** or **Claude Code** coding-session history in **Settings → History** to inspect token usage by project, model, and date.

### Why is `gemini.google.com` usage not shown in the Antigravity card?
The Gemini consumer web app (`gemini.google.com`) uses a separate product quota and does not provide a stable, documented read-only local quota interface. The Antigravity card monitors only your signed-in **Antigravity 2.x** desktop app's loopback daemon.

---

## Data Accuracy, Budgets & Catalogs

### Why does Insights say "This result is unavailable" instead of showing numbers?
Insights enforces minimum sample gates (e.g., **3 recorded days** for average daily spend, **7 recorded days** for volatility/anomalies, **two full 7-day windows** for week-over-week change) so sparse history never produces misleading `0.0` or fabricated trends. Keep history enabled and check back once enough days are recorded.

### Why are my currencies not summed into one grand total?
AI Usage Monitor **never performs silent currency conversion** and never adds unlike classes (actual billing vs. local pricing estimates vs. fixed subscription fees). USD, EUR, and other ISO currencies stay strictly separate in Overview, History, Insights, Budget Control, and Prometheus.

### What happens when the pricing or subscription catalog expires?
Shipped catalogs use a **30-day review SLO** (`stale` notice in Diagnostics) and a **90-day runtime hard expiry**. If the catalog expires before you install a package update, **new local price estimates** pause with an explanation in Source Detail — while **actual provider-reported spend, balances, and live authenticated tool quotas continue working normally**.

---

## Privacy & Security

### Where are my API keys and webhook URLs stored?
Exclusively in **KWallet**. They are never written to Plasma config files, SQLite history, diagnostics reports, or configuration backups. If KWallet is locked or disabled, there is no plaintext fallback.

### Does Coding Session History store my prompts, code, or folder paths?
**Never.** Session history stores only timestamps, reported model IDs, token counts (`input`, `output`, `cache_read`, `cache_write`), and coverage flags under user-local random HMAC identities. Prompts, assistant replies, conversation titles, and raw filesystem paths are never persisted. Friendly project names exist only if you manually create a local alias in **Settings → History → Project aliases**.

### Is the Prometheus `/metrics` endpoint exposed to my network?
Not by default. It is **disabled by default**, and when enabled binds strictly to **`127.0.0.1` (loopback)**. Exposing `0.0.0.0` requires checking an explicit opt-in box and should always be protected by a firewall.

---

## Roadmap

### What is planned next (v28.0.0)?
Planned work for `v28.0.0` includes opt-in local session parsers for **Gemini CLI** and **OpenCode** (SQLite v10), direct read-only OAuth sync for **Claude Code** and personal **GitHub Copilot** quota polling, richer structured telemetry for Cursor/Windsurf/JetBrains AI, an opt-in Ed25519-signed catalog feed toggle, and generic custom HTTPS webhook templates. See [Release History & Roadmap](Release-History).

---

**Still stuck?** Check [Troubleshooting](Troubleshooting) or open a [GitHub Issue](https://github.com/loofiboss-bit/plasma-ai-usage-monitor/issues) with your redacted support report from **Settings → Diagnostics**.
