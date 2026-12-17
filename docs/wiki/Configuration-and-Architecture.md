<!-- Generated from docs/user-guide/configuration-and-architecture.md by scripts/generate_wiki_docs.py; do not edit. -->
# Configuration & Architecture

This reference covers the technical runtime boundaries, data schemas, backup/rollback rules, and developer build workflow for **AI Usage Monitor v27.0.1**.

---

## System architecture

```mermaid
flowchart TD
    subgraph QML["Plasma 6 QML Frontend (package/)"]
        Compact["CompactRepresentation<br/>(Panel Widget)"]
        Full["FullRepresentation<br/>(Overview · History · Insights)"]
        Settings["Settings Pages<br/>(Sources · General · Budget · Alerts · History · Diagnostics)"]
    end

    subgraph Plugin["Compiled Native C++20 / Qt 6 Plugin (plugin/)"]
        Ready["SourceReadinessModel<br/>(25 sources: 18 APIs + 7 AI tools)"]
        Daily["DailyStateModel<br/>(Metric Contract v2 · Freshness · Quotas)"]
        Sched["RefreshScheduler & ProviderBackend<br/>(Single-flight · Backoff · Retry-After)"]
        Tools["Tool Monitors<br/>(Antigravity · Codex · Claude · Browser Sync)"]
        Pacing["BudgetPacing & QuotaRunway<br/>(budget-pacing-v2 · Theil-Sen)"]
        Sessions["LocalSessionImporter & SessionQuery<br/>(HMAC IDs · Bounded JSONL scan)"]
        Prom["LocalMetricsServer<br/>(Loopback Prometheus /metrics)"]
    end

    subgraph Stores["Local Persistence"]
        KWallet["KWallet<br/>(Secrets & Webhooks)"]
        SQLite["SQLite v9 (WAL)<br/>(usage_history.db)"]
        KConfig["Plasma KConfig<br/>(Preferences)"]
        Cat["Catalog v7<br/>(Provider & Subscription Evidence)"]
    end

    Compact --> Daily
    Full --> Daily
    Full --> Sessions
    Settings --> Ready
    Settings --> Pacing
    Ready --> Daily
    Sched --> Daily
    Tools --> Daily
    Daily --> SQLite
    Pacing <--> SQLite
    Sessions <--> SQLite
    Sched --> KWallet
    Settings <--> KConfig
    Ready --> Cat
    Daily --> Prom
```

---

## Core runtime contracts

### 1. Refresh lifecycle & coalescing
- `ProviderBackend::requestRefresh()` owns single-flight coalescing, cancellation, generation tracking, typed errors (`ProviderErrorKind`), backoff, `Retry-After`, and freshness.
- Replies from invalidated generations cannot mutate UI state or write history.
- External scheduled calls pause when the OS explicitly reports offline reachability; wake and reconnect events coalesce to one pending check per source. Manual refreshes, local file watchers, and loopback daemons stay available.

### 2. Provider Metric Contract v2
- Every metric carries explicit `kind`, nullable `value`, `unit`, `source`, `quality`, `scope`, `timeWindow`, `currency`, and optional `resetAt`.
- Missing values stay `null` (invalid `QVariant`); callers must check availability roles instead of coercing to zero.
- Metrics older than **15 minutes**, from the future, or past reset move to `lastKnownValue` and drop out of live aggregates.

### 3. Single-authority models
- **`SourceReadinessModel`:** Authoritative readiness state for all 18 providers + 7 local tools (`disabled`, `unavailable_locally`, `needs_configuration`, `ready_to_verify`, `verifying`, `waiting_for_activity`, `connected_connectivity_only`, `reporting_estimate`, `reporting_actual`, `degraded`, `failed`).
- **`DailyStateModel`:** Single projection shared across the Plasma panel, Overview, Source Detail, notifications, and Prometheus so every surface agrees on counts, severities, and freshness.

---

## Data & schema versions

| Store / Format | Current Schema | Compatibility & Scope |
| --- | --- | --- |
| **SQLite database** (`usage_history.db`) | **v9** | Provider observations, provenance, Budget Control policies, per-channel delivery receipts (`v8`), and isolated local coding-session tables (`v9`). Compatible across `v24.x–v27.x`. |
| **Portable config backup** | **v3** | JSON export/import of KConfig preferences + current applet's Budget Control policies (accepts legacy `v2` settings-only imports). |
| **Selected-series JSON export** | **v6** | Single/compared chart slice from **History → Usage**. |
| **Full-history JSON export** | **v7** | Full provider observations, guardrail transitions, policy events, and channel delivery receipts. |
| **Coding-session manual export** | **v1** | Filtered Codex/Claude Code JSON or CSV using export-local anonymous IDs. |
| **Provider & Subscription catalog** | **v7** | Reviewed descriptors with **30-day review SLO** (`stale`) and **90-day runtime hard expiry**. |

---

## Portable configuration schema v3

```json
{
  "schemaVersion": 3,
  "settings": {},
  "budgetPolicies": []
}
```

- **Transactional apply:** Importing a file in **Settings → Diagnostics** parses and validates all keys and policy objects into a transient window-owned draft. Clicking **Apply** replaces applet policies atomically in SQLite **before** writing KConfig. If SQLite fails, KConfig remains untouched and `ConfigApplyGuard` keeps the Settings window open for retry or discard.
- **Strict validation:** Rejects unknown keys, type mismatches, out-of-range settings, reversed warning/critical thresholds, and duplicate policy UUIDs.
- **Excluded items:** KWallet API keys, tokens, cookies, webhook URLs, `codexSessionHistoryEnabled`, `claudeCodeSessionHistoryEnabled`, imported session rows, project aliases, and HMAC keys are never exported into portable config backups.

### Budget policy record fields

| Field | Contract |
| --- | --- |
| `policyId` | Stable UUID (import/update identity) |
| `owner` | Stable applet instance ID (policies never leak between widgets) |
| `sourceId`, `sourceKind` | Catalog source ID and provider/tool class |
| `scopeMode` | `aggregate` or `scoped` |
| `scopeKind`, `scopeIdentity`, `scopeLabel` | Catalog dimension, local raw identity, safe label snapshot |
| `valueClass` | `actual` or `estimated` |
| `limitMinor`, `currency` | Positive integer minor units + checked ISO 4217 currency |
| `periodType`, `anchorDay`, `timeZoneId` | `calendar_day`, `iso_week`, `calendar_month`, `anchored_month` (`1–28`), or verified `provider_reset`; valid IANA zone |
| `warningPercent`, `criticalPercent` | `0 < warning ≤ critical ≤ 100` |

---

## Database migrations & rollback

- **Automatic pre-upgrade snapshots:** Transactional schema upgrades checkpoint the SQLite WAL and write a verified backup before altering tables (`.v18-backup` for v5→v6, `.v21-backup` for v7→v8, verified pre-v9 snapshot for v8→v9). Any migration error rolls back DDL and preserves existing data.
- **Rollback rules:**
  - Never open a newer SQLite schema (e.g., `v9`) with an older binary that only supports an earlier schema (e.g., `v23` / `v21`).
  - Before downgrading across schema boundaries, copy the current `usage_history.db`, `usage_history.db-wal`, and `usage_history.db-shm` aside to preserve them for a future re-upgrade, then restore from the matching pre-migration backup snapshot.
- See the upstream [`docs/configuration-reference.md`](https://github.com/loofiboss-bit/plasma-ai-usage-monitor/blob/main/docs/configuration-reference.md) and [`docs/architecture/reliability-core.md`](https://github.com/loofiboss-bit/plasma-ai-usage-monitor/blob/main/docs/architecture/reliability-core.md) for deep implementation notes.

---

## Developer & build workflow

The project uses **C++20**, **Qt 6**, **KDE Frameworks 6**, **QML**, **CMake** (`CMakePresets.json`), and a repo-owned [`Justfile`](https://github.com/loofiboss-bit/plasma-ai-usage-monitor/blob/main/Justfile):

```bash
git clone https://github.com/loofiboss-bit/plasma-ai-usage-monitor.git
cd plasma-ai-usage-monitor
just doctor          # Validate build & runtime prerequisites
just build-debug     # Configure and build Debug preset with unit tests
just test            # Run full CTest suite (Qt Test + Quick Test)
just qml-lint        # Lint all shipped QML files against built module
just check           # Run static, catalog, contract, policy & media checks
```

| Task | Command |
| --- | --- |
| Fast QML-only iteration (no sudo) | `just dev` *(installs user-local QML + reloads Plasma)* |
| Rebuild & install C++ plugin to `/usr` | `just install && just reload && just smoke` |
| Strict release qualification gate | `just release-check` |
| Regenerate provider capability matrix | `just generate-provider-docs` |
| Clean stale user-local widget overrides | `just clean-local` |

See [`CONTRIBUTING.md`](https://github.com/loofiboss-bit/plasma-ai-usage-monitor/blob/main/CONTRIBUTING.md) for commit conventions, clang-format/clang-tidy rules, and PR guidelines.

---

**Related pages:** [Privacy & Security](Privacy-and-Security) · [Provider Capabilities](Provider-Capabilities) · [Release History & Roadmap](Release-History)
