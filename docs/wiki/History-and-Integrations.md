<!-- Generated from docs/user-guide/history-and-integrations.md by scripts/generate_wiki_docs.py; do not edit. -->
# History, Insights & Integrations

Local history, analytical insights, file exports, Prometheus metrics, and alert webhooks are all **optional and local-first**. Enable only the integrations you plan to use.

---

## Local SQLite history

Open **Settings → History** to enable recording and choose a retention window from **7 to 365 days** (default: **90 days**).

```text
~/.local/share/plasma-ai-usage-monitor/usage_history.db
```

- **Usage & Sessions modes:** The **History** tab (`Alt+2`) splits into **Usage** (provider/tool time-series over 24 h, 7 d, 30 d, or 90 d with single-source and compatible multi-source comparison) and **Sessions** (local Codex and Claude Code token history — see [Coding Sessions & Projects](Coding-Sessions)).
- **Retained & history-only sources:** Disabled sources with stored data remain selectable; sources removed from the active catalog stay queryable with a **History only** label.
- **Explicit missing-data gaps:** Offline or suspended workstation intervals appear as genuine gaps — never smoothed over or filled with zero. Coverage text below the chart reports stored samples, plotted points, gaps, stale state, and history-only status.
- **Async safety:** Changing source, metric, or range supersedes older in-flight queries so late results never overwrite newer selections.
- **Maintenance:** Inspect main DB and WAL file sizes separately and prune expired rows in the background under **Settings → History**. Database errors surface explicitly instead of pretending history is empty or `0 B`.

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/history-gap.png" alt="History chart showing a disabled OpenAI source with an explicit missing-data gap" width="760"><br>
  <i>History → Usage preserves disabled sources and draws explicit chart gaps during missing intervals rather than inventing zeros.</i>
</p>

> [!NOTE]
> Enabling budget/runway forecast notifications also activates the local SQLite database for minimum observation and transition evidence even if the general History toggle is off.

---

## Insights (30-day Analyst engine)

Open **Insights** (`Alt+3`) to review **Usage insights** or **Coding sessions** comparisons:

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/analyst-sufficient.png" alt="Insights Usage insights view with Period summary, Budget pacing, and Spend trend chart" width="760"><br>
  <i>Usage insights displaying 30-day period coverage, Budget pacing, and Spend trend (average daily spend, week-over-week change, volatility).</i>
</p>

- Evaluates a single background snapshot over the labeled **Last 30 days** UTC period.
- Displays only sections grounded in compatible observations: coverage, budget pacing, spend trend, activity, top drivers, anomaly candidates, and a written summary.
- Keeps actual and estimated spend separate; pauses cost KPIs for mixed currencies while retaining compatible token, request, and local-tool activity.
- Explains unmet sample requirements explicitly instead of showing `0.0` (see [Understanding the Data](Understanding-the-Data#insights-analyst-sample-requirements)).
- **Report copy actions:** Generate 7-day or 30-day text reports containing coverage, currency status, actual/estimated sample counts, unavailable explanations, and calculation method.

---

## JSON & CSV exports

### Selected-series export (popup)
From **History → Usage**, click **Export file** to write the exact active chart series as **JSON (schema v6)** or **CSV**, or copy CSV to the clipboard. Exports preserve units, currencies, periods, quality classes, explicit gaps, and unavailable `null` separately from numeric zero, while omitting internal DB names and raw scope IDs.

### Scheduled & full-history export (Settings → History)
Choose a local directory you own and enable scheduled exports, or click **Write Export Files** on demand:

- **Full-history JSON (schema v7):** Independent of SQLite schema v9; contains observations, metadata, guardrail transitions, policy transitions, and per-channel delivery receipts.
- **CSV:** Writes observations plus a separate `ai-usage-policy-events-*.csv` for policy/channel delivery evidence.
- **Atomic & bounded:** Files write atomically; repeated clicks cannot overlap an active export, and partial batch failures report the exact files written.
- **Privacy boundary:** Explicit allowlists omit API keys, cookies, personal access tokens, webhook URLs, raw scope IDs, policy IDs, and local coding-session data. Review exports before sharing since source names and amounts reveal usage patterns.

---

## Portable configuration backup (schema v3)

Open **Settings → Diagnostics** to export or import non-secret widget configuration:

| Schema | Contents |
| --- | --- |
| **Schema v3** (current) | Widget preferences + current applet's Budget Control policies |
| **Schema v2** (legacy import) | Widget preferences only (retains existing policies untouched) |

- **Staged validation:** Choosing an import file validates every key and policy into a transient draft without modifying saved stores. Click **Apply** to commit policies transactionally before saving KConfig, or **Discard pending import** to cancel safely.
- **Failure rollback:** A failed policy save leaves both SQLite and KConfig unchanged and keeps the draft ready for retry (and `ConfigApplyGuard` prevents native **OK** from closing prematurely on a failed Apply).

> [!WARNING]
> **Sensitive local files:** Schema-v3 backups exclude all secrets (KWallet keys, cookies, webhook URLs) and local session history, **but can include policy scope identities** required for exact restoration. Treat backup files as sensitive local files and never attach them to public bug reports.

---

## Prometheus & Grafana

Enable the opt-in Prometheus HTTP endpoint under **Settings → History** and select an unused port (default `9464`):

```bash
curl http://127.0.0.1:9464/metrics
```

> [!CAUTION]
> **Network binding:** The endpoint binds to **`127.0.0.1` (loopback only)** by default. Enabling **Listen on all IPv4 interfaces** binds to `0.0.0.0` with **no authentication or TLS** — always protect that port with a host or network firewall whenever non-loopback listening is enabled.

**Settings → History** displays live bound address, port, and typed failure reasons (e.g., port already in use); opening Settings inspects the active endpoint without launching a second server.

### Exported Prometheus metrics reference

| Metric | Labels / Notes |
| --- | --- |
| `ai_usage_provider_connected` | `provider` (`1` connected, `0` disconnected) |
| `ai_usage_provider_source_info` | `provider`, `cost_source`, `usage_source`, `currency`, `data_quality` |
| `ai_usage_provider_metric` / `_available` | Typed provider metrics (missing values omitted, never zero) |
| `ai_usage_provider_last_refresh_seconds` | `provider` |
| `ai_usage_api_spend` | `period="current\|today\|month"`, `currency` — actual provider-reported spend |
| `ai_usage_estimated_burn` | `period="month"`, `cost_source="estimated_from_usage"`, `currency` |
| `ai_usage_subscription_fees` | `period="month"`, `cost_source="self_tracked"`, `currency` |
| `ai_usage_tool_subscription_fee` | `tool`, `cost_source="self_tracked"`, `currency` |
| `ai_usage_tool_installed` | `tool` (`1`/`0`) |
| `ai_usage_tool_quota_percent_remaining` | `tool`, `kind`, `source`, `quality` (authenticated live tool quotas) |
| `ai_usage_tool_quota_reset_timestamp_seconds` | Unix reset timestamp when reported |
| `ai_usage_tool_usage_count` / `_percent_used` / `_usage_limit` | Self-tracked local tool estimates (requires fresh observation ≤ 15 min) |
| `ai_usage_tool_last_activity_seconds` | `tool` (retained even when activity is older than 15 min) |
| `ai_usage_guardrail_risk_state` | `source`, `risk`, `value_class` (`0`=unavailable, `1`=safe, `2`=warning, `3`=critical, `4`=exceeded) |
| `ai_usage_guardrail_seconds_until_event` | Present only when a predicted event exists (no policy/scope ID labels) |

> [!NOTE]
> **v21+ metric change:** `ai_usage_total_monthly_exposure` was removed because it mixed actual billing, local estimates, and fixed subscription fees. Query `ai_usage_api_spend`, `ai_usage_estimated_burn`, and `ai_usage_subscription_fees` separately by currency.

### Starter Grafana dashboard
Import [`docs/grafana-dashboard.json`](https://github.com/loofiboss-bit/plasma-ai-usage-monitor/blob/main/docs/grafana-dashboard.json) into Grafana, select your Prometheus data source, and pick a subscription tool from the dashboard variable if desired.

---

## Alerts, Slack & Discord webhooks

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/settings-alerts.png" alt="Settings Alerts showing global toggle, rate limit thresholds, and notification types" width="760"><br>
  <i>Settings → Alerts configures rate-limit thresholds, notification types, per-provider and per-tool toggles, DND/cooldowns, and webhooks.</i>
</p>

1. Open **Settings → Alerts**.
2. Enable global alerts, adjust **Warning / Critical** rate-limit thresholds, and toggle the event types you want (`API errors`, `Budget warnings`, `Provider disconnected`, `Provider reconnected`, `Quota reset ready`, and optional `Favorites only for warnings` — critical alerts always deliver).
3. Fine-tune individual **API provider** and **Per-Tool** notification toggles (all 7 AI tools supported in `v27.0.0+`).
4. Set **Do Not Disturb** hours and a **cooldown** interval to prevent alert storms during upstream outages.
5. Optional: enable **Slack** or **Discord**, paste the incoming webhook URL (stored securely in **KWallet**), and set a webhook cooldown.

### Delivery receipts & retry policy

- **Persist-before-delivery:** Policy state and event transitions save to SQLite before delivering to KDE, Slack, or Discord — each channel tracks its status (`accepted`, `sending`, `retry-pending`, `suppressed`, `action-required`) independently under **Settings → Alerts → Recent budget delivery**.
- **Direct webhooks:** Latest safe status for ordinary Slack/Discord notifications appears under **Recent direct delivery** (never prints webhook URLs or raw network errors).
- **Bounded retries:** Transient network errors, timeouts, HTTP 429, and 5xx retry up to **3 attempts** per event/channel with cooldown and `Retry-After`. Invalid URLs or rejected credentials pause and flag `action-required`. A failed channel never re-sends an already-accepted channel.
- **Click-to-open (`v27`):** Clicking a KDE notification routes directly to the matching source or Budget Control policy.

---

**Next step:** [Panel & Navigation](Panel-and-Navigation) · [Configuration & Architecture](Configuration-and-Architecture) · [Privacy & Security](Privacy-and-Security)
