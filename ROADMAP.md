# Roadmap

**Current release:** 27.0.1, Reliable Daily Monitoring

**Last updated:** 2026-12-02

## Current release

### 27.0.1 Reliable Daily Monitoring — Visual & Breeze UI Polish

- Fix duplicate text rendering in editable Breeze `ComboBox` controls (`Budget Control` currency and `Provider Settings` model override), Insights `Spend trend` card border overlap, `DependencyBootstrap` support report clipping, Guided First Success height, Sources section dividers, and session history alignment.
- Builds on `27.0.0` (Reliable Daily Monitoring):
  - Keep the selected panel favorite through changes to source ordering and provide keyboard-accessible cycling.
  - Open the exact source or budget policy from each notification, confirm quota resets against fresh observations of the same window (resilient to temporary DND/cooldown), and make unavailable-source banners dismissible.
  - Show consistent recovery actions, open the popup immediately without a 500 ms delay, wrap narrow filter bars cleanly, expose per-tool Alerts toggles, and report cross-tool project aliases and comparable coverage.
  - Refresh packaged catalog evidence with a 30-day review SLO (`stale` warning), 90-day runtime hard expiry, and wall-clock-independent PR/CTest checks.
  - Harden native C++ reliability and responsiveness (LiteLLM single-currency spend, safe reply cancellation, `CODEX_HOME`, `TRANSLATION_DOMAIN`, Chromium v130+ cookie decryption/security, async Antigravity discovery, `QuotaRunwayQuery`, `DailyStateModel` coalescing, SQLite read optimization) and align packaging on Fedora 44/45 plus Arch Linux `PKGBUILD`.

See the [v27 plan](docs/plans/PLASMA_AI_USAGE_MONITOR_V27_PLAN.md) and
[release notes](docs/release/v27.0.1-notes.md).

## Next milestone

### 28.0.0 Roadmap — Deeper Local Telemetry & Extensible Integrations

Planned for the next major release after `v27.0.0` stabilizes:

1. **New Local Coding Tools & SQLite v10:** Add opt-in local session parsers for Gemini CLI (`~/.gemini/tmp/*/chats/*.json`) and OpenCode (`~/.local/share/opencode/`), migrate SQLite v9 to v10 (with automatic `.v27-backup`) to support extensible allow-listed `tool_id` values, and add composite indexes (`idx_observations_provider_corr`, `idx_local_events_observed_at`).
2. **Direct Local Telemetry & Auth for Existing Tools:** Add direct read-only OAuth sync for Claude Code (`~/.claude/.credentials.json`) as a first-class alternative to Browser Sync, personal GitHub Copilot quota polling via `gh` CLI/OAuth, and upgrade Cursor (`state.vscdb`), Windsurf, and JetBrains AI from file-mtime activity stubs to structured local telemetry.
3. **Opt-in Signed Catalog Feed in Settings:** Expose an explicit off-by-default Settings toggle connecting `CatalogUpdateManager` to the Ed25519-signed `catalog-feed` branch for pricing/subscription refreshes between package releases, with manual check and provenance visibility in Diagnostics.
4. **Observability & External Integrations:** Export low-cardinality local coding-session aggregates in Prometheus `/metrics`, add a lightweight `/health` JSON endpoint to `LocalMetricsServer`, and support generic custom HTTPS JSON webhook templates (allow-listed semantic fields) alongside Slack and Discord.

## Previous releases

### 26.0.0 AI Control Center & Smart Usage Experience

- Unified quota overview with shared favorite sources, quick filter pills (*All*, *Favorites*, *Needs attention*), and multi-window quota strips with reset countdowns + local clock times for Codex, Claude Code, Antigravity and API providers.
- Actionable Daily Focus, keyboard navigation (`Alt+1..3`, `Escape`), bounded panel labels/tooltips with global warnings, and mouse-wheel cycling across favorite sources on the Plasma panel.
- Source-scoped panel metrics and optional reported session totals for today.
- Completed-calendar-day session comparisons across *All tools* (`By tool`), projects, models and days with token share (`sharePercent`), cache efficiency (`cacheHitPercent`), category coverage and local insights.
- Actionable notifications with *Quota Reset Ready* (`quotaReset`), clickable *Open Source Details* actions, relative + clock reset times, and optional *Favorites only for warnings* (critical alerts always pass).
- Consolidated hot-path performance optimizations and stability improvements (PRs #93–#105).
- Preserve SQLite v9, configuration schema v3, session export v1 and independent consent.

See the [v26 plan](docs/plans/PLASMA_AI_USAGE_MONITOR_V26_PLAN.md),
[release notes](docs/release/v26.0.0-notes.md) and
[qualification checklist](docs/release/v26.0.0-checklist.md).

### 25.0.1 RPM Build Dependency Correction

Declare the KCMUtils dependency needed by History settings QML tests in clean
Fedora RPM buildroots, correcting the V25.0.0 COPR Fedora 43 `%check` failure.
Dedicated Fedora 43 RPM CI coverage complements Fedora 45 package checks;
both run without the global development override. V25's session features,
privacy boundaries and persisted schemas are unchanged.
The frontend and native plugin both use 25.0.1 and must be installed together.
See the [release notes](docs/release/v25.0.1-notes.md) and
[qualification checklist](docs/release/v25.0.1-checklist.md) for this patch's
scope and publication evidence. The published V25.0.0 tag remains unchanged.

### 25.0.0 Searchable Session History

Searchable project choices and exact model filters across sessions, daily
totals, details, analysis and manual exports. Retryable query errors,
understandable coverage, complete breakdown counts and correct paging make
retained local history easier to trust. SQLite schema v9 and existing privacy
boundaries remain unchanged. Pre-release work also preserves deleted Codex
totals across rescans, recovers past oversized records, rejects old Overview
responses and improves filter reset and verification status. See the
[session user guide](docs/user-guide/coding-sessions.md) and
[qualification checklist](docs/release/v25.0.0-checklist.md).

### 24.2.0 Structured Usage & Sources

Overview brings current status and actions forward, Sources unifies API
services and AI tools, and History makes usage, sessions, filters, exports,
and project aliases easier to navigate. Session context is preserved when
opening History from a summary. See the
[qualification checklist](docs/release/v24.2.0-checklist.md).

### 24.1.0 Readable Usage Monitor

Clearer usage cards, responsive navigation, unified session exploration in History,
and streamlined source details, Insights, panel labels, and advanced diagnostics.
See the [qualification checklist](docs/release/v24.1.0-checklist.md).

### 24.0.1 Coding Sessions Layout Hotfix

The authorized V24.0.1 patch removes the fixed height from Source Detail's
coding-session panel, keeping Runway and following content below its summaries
in the scrollable detail view. See the
[qualification checklist](docs/release/v24.0.1-checklist.md).

### 24.0.0 Coding Sessions & Projects

Built on published V23.0.0 with independently
opt-in local session analysis for Codex and Claude Code, with anonymous project
filters, local aliases, shared token semantics and explicit redacted exports.
The [qualification checklist](docs/release/v24.0.0-checklist.md) records
implementation, publication evidence, and remaining manual qualification.

- Import at most the latest 30 calendar days, limited by configured retention,
  with resumable background discovery and parser-coverage status.
- Store allow-listed metadata only, using user-local HMAC identities for
  projects and sessions; keep aliases and session consent out of portable
  configuration and automated exports.
- Add daily/session/model/project views to Source Detail, History and Analyst,
  plus independent schema-v1 JSON/CSV export.
- Migrate SQLite v8 to v9 atomically while preserving quota and budget policy
  data and the established history/configuration export schemas.

### 23.0.0 Clearer and More Reliable Daily Use

Published on 2026-10-06 as [v23.0.0](https://github.com/loofiboss-bit/plasma-ai-usage-monitor/releases/tag/v23.0.0).
See the [qualification checklist](docs/release/v23.0.0-checklist.md) for the
release evidence and remaining manual checks.

- Group spend only when currency, period, semantics and actual/estimated
  quality match; show each source's own units, period and data quality.
- Cancel in-flight local-tool sync on disable, use allowlisted selected-series
  exports, and enforce catalog expiry throughout a Plasma session.
- Schedule refreshes from a single per-source deadline with retry guidance,
  and pause external automatic calls while explicitly offline.
- Add source search and capability guidance, overview filtering, and visible
  Prometheus and webhook runtime results.

### 22.0.0 Reliable Everyday Control

Published on GitHub, Fedora COPR (43/44), KDE Store and the generated wiki on
2026-10-03. Canonical CI, package signatures and public artifacts are verified.
Fedora package lifecycle and isolated database rollback passed. Physical Plasma
navigation and manual screen-reader qualification remain unverified; see the
release checklist for the complete publication evidence.

- Stage configuration imports until Apply; preserve saved values on Cancel or
  policy transaction failure and prevent native OK from hiding that failure.
- Resume active setup verification with a fresh timeout and distinguish actual
  tool quotas, local estimates, waiting for activity, and connection checks.
- Establish local-watch baselines before counting activity; use bounded
  background scans, debounce, cancellation, and incomplete-watch diagnostics.
- Inspect database/WAL storage, prune expired rows, and export asynchronously
  with visible results and the latest scheduled-export outcome.
- Persist KDE, Slack, and Discord budget delivery separately, with bounded
  retries, Retry-After, independent policy/channel cooldown, and safe export.
- Migrate real SQLite schema v7 to v8 with pre-migration `.v21-backup`;
  full-history export schema v7 remains separate from config schema v3.

See the [implementation plan](docs/plans/PLASMA_AI_USAGE_MONITOR_V22_PLAN.md)
and [qualification checklist](docs/release/v22.0.0-checklist.md).

### 21.0.1 Codex Sign-in Diagnostics

Patch release for [swills' PR #65](https://github.com/loofiboss-bit/plasma-ai-usage-monitor/pull/65).
Local Codex quota HTTP 401/403 now leads to `Run codex login` in the card and
a sign-in action in Source Health. Credential changes still clear the retry
latch; explicit Browser Sync retains its browser-cookie fallback. The release
is distributed through [GitHub Releases](https://github.com/loofiboss-bit/plasma-ai-usage-monitor/releases/tag/v21.0.1),
[Fedora COPR](https://copr.fedorainfracloud.org/coprs/loofitheboss/plasma-ai-usage-monitor/),
and the [KDE Store](https://store.kde.org/p/2353976/).

### 21.0.0 Source Health & Data Quality

Released on 2026-09-24 from tag `v21.0.0` at commit
`050a50ab0825fe076b619a2ceb2cdbc19aec9a35`. The release is available from
[GitHub Releases](https://github.com/loofiboss-bit/plasma-ai-usage-monitor/releases/tag/v21.0.0),
[Fedora COPR](https://copr.fedorainfracloud.org/coprs/loofitheboss/plasma-ai-usage-monitor/build/11029770/),
and the [KDE Store](https://store.kde.org/p/2353976/).

- Distinguish a detected local tool waiting for first activity from a source
  reporting an estimate.
- Exclude stale, expired, future-dated, and undated metrics from daily
  availability and aggregates while retaining timestamped last-known values.
- Add capability-aware source health with attempt, successful-check,
  Retry-After, and scheduled-refresh context.
- Remove the mixed monthly exposure metric and export actual spend, estimated
  burn, and fixed subscription fees separately by known currency.
- Release qualification passed: tests, package checks, and Fedora lifecycle
  controls.

### 20.1.1 Codex Local-Auth Recovery

- Recover automatic Codex quota sync after `codex login` rotates credentials
  without requiring a Plasma restart.
- Ignore missing, malformed, incomplete, or in-flight auth snapshots when
  deciding whether to reset the automatic retry latch.
- Keep browser-based Codex fallback on its explicit sync path.

### 20.1.0 Quota Observability & Platform Flexibility

- Refresh Codex quotas from the user's local CLI login independently of browser sync.
- Add an automatic update check privacy control to gate external release checks and stop periodic polling.
- Export live tool quota remaining and reset timestamps to Prometheus and allow opt-in all-IPv4 network listening.
- Provide platform-aware recovery and version check guidance for Fedora, FreeBSD, and generic Linux.

### 20.0.0 Reliable Daily Quotas

Released on 2026-09-07 and superseded by 20.1.1. Quota observation
freshness, independently selected reset times, normalized tooltip presentation,
and subscription evidence lifecycle were the focus. See the versioned release
checklist for its evidence.

### 19.0.1 Catalog Drift Reliability

- Separate expected lifecycle, unavailable-pricing, and transient network
  review states from actionable catalog drift.
- Refresh Catalog v7 evidence and current Gemini pricing without enabling
  runtime scraping or automatic price activation.
- Keep the native Google backend default aligned with an active catalog model.

### 19.0.0 Verified Cost Intelligence

- Replace runtime input/output price copies with one exact-match Cost Engine v2.
- Ship Catalog v7 metadata for cache reads/writes, context tiers, service tiers,
  lifecycle, evidence, sequence, and hard expiry.
- Persist estimate provenance in snapshots, normalized observations, and exports.
- Verify signed remote catalogs before atomic activation and reject rollback,
  expiry, schema, and digest failures.
- Explain estimates in Source Detail and surface review, conflict, unknown-price,
  and retirement-watch states in the existing provider surfaces.
- Qualify the exact release commit before GitHub, COPR, and KDE Store publication.

The implementation plan is
[`docs/plans/PLASMA_AI_USAGE_MONITOR_V19_CODEX_PLAN.md`](docs/plans/PLASMA_AI_USAGE_MONITOR_V19_CODEX_PLAN.md).

### 18.0.0 Budget Control

- Replace fixed runtime budgets with validated aggregate or scoped policies.
- Add schema v6, config schema v3, calendar/time-zone-aware billing cycles and
  deterministic minor-unit pacing.
- Show safe today, remaining daily allowance, projection, previous period and
  `Unattributed` scope reconciliation.
- Persist warning, critical, exceeded, recovery and reset transitions before
  delivery, with restart deduplication and period snooze.
- Keep external payloads allow-listed and Prometheus labels low-cardinality.
- Preserve exact v17/v18 popup evidence, Fedora lifecycle, reproducible
  artifacts and public readback as release-blocking proof.

## Previous release

### 17.0.0 Runway Guardrails

- Make OpenAI usage and daily/monthly cost pagination bounded, cursor-complete,
  and failure-safe before forecasts consume totals.
- Add Forecast Contract v1, transactional schema v5, deterministic quota runway,
  and completed-UTC-day monthly budget pacing.
- Show provider-reported model, project, workspace, service-tier, and line-item
  detail without inferring dimensions or double counting aggregates.
- Integrate guardrails into Daily Focus, Source Detail, Analyst, and Settings
  without a fourth primary tab.
- Add opt-in, transition-only, restart-deduplicated notifications and
  aggregate-only Prometheus guardrail metrics.
- Preserve v16 configuration, KWallet secrets, observation history, package
  identity, actual/estimated separation, and currency boundaries.

The implementation plan is
[`docs/plans/PLASMA_AI_USAGE_MONITOR_V18_CODEX_PLAN.md`](docs/plans/PLASMA_AI_USAGE_MONITOR_V18_CODEX_PLAN.md).
Phases 0 through 6 and local Phase 7 qualification are complete. Public
publication requires exact-tag artifacts and readback from every named surface.

## Current priorities

### Protect daily truth

- Keep unavailable values distinct from real numeric zeroes.
- Keep lowest-quota and next-reset modes limited to synchronized or provider-reported windows.
- Keep actual spend, estimates, balances, and fixed fees separate by currency.
- Keep deterministic recovery actions ahead of secondary dashboard detail.

### Useful retained history

- Preserve disabled-source history and explicit chart gaps.
- Compare only compatible units, semantics, scopes, windows, and currencies.
- Keep Analyst methodology, coverage, and sample requirements visible.
- Keep History and Analyst queries asynchronous and bounded at 100k observations.

### Reliable Fedora delivery

- Keep COPR as the supported Fedora package.
- Test clean install, update, rollback, removal, and user-data preservation.
- Detect mixed user-local and system versions before they cause QML plugin failures.
- Keep the native-plugin requirement before every KDE Store install action.

### Useful local integrations

- Improve scheduled exports and low-cardinality Prometheus labels while keeping
  loopback as the secure default and all-IPv4 listening as an explicit,
  unauthenticated opt-in.
- Keep webhook payloads small and explicit.
- Improve Browser Sync diagnostics while treating the feature as Labs.

## Released foundations

| Release | Result |
| --- | --- |
| 18.0.0 Budget Control | Typed local policies, billing-cycle-aware pacing, scoped cost reconciliation, staged editing, persistent transitions, schema v6 and catalog v6 |
| 17.0.0 Runway Guardrails | Complete OpenAI pagination, deterministic quota and budget forecasts, provider-reported scope detail, schema v5, and private restart-safe integrations |
| 16.0.1 Control Loop | Restore localized Settings and widget text and add a release-blocking QML localization contract |
| 16.0.0 Control Loop | Daily Focus, Source Detail, responsive History and Analyst, exact UTC periods, optional Anthropic Admin reporting, and reproducible release evidence |
| 15.0.0 Daily Control | Shared daily source state, action-first Overview, truthful compact modes, retained History, evidence-bound Analyst, unified notifications, and performance/accessibility gates |
| 14.0.0 First Successful Use | Dependency-safe startup, Guided first success, source-focused Settings, outcome-first Overview, and native Diagnostics |
| 13.0.0 Provider Intelligence | Read-only scheduled monitoring, nullable metric contract, SQLite schema v4, Catalog v5 adapters, LiteLLM, Cerebras, Fireworks, and Perplexity |
| 12.0.x Reliability Core | Typed refresh lifecycle, source-aware history, catalog-driven models, KWallet caching, correct Fedora plugin packaging |
| 11.0.0 Distribution and Catalog Truth | COPR-first installation, reviewed catalogs, release validation |
| 10.0.x Accuracy | Billing parsing, source labels, unknown-value handling, onboarding and diagnostics |
| 9.0.0 Confidence | Config portability, catalog trust, plugin-path diagnostics |
| 8.0.x Source of Truth | Local provider and subscription catalogs |
| 7.0.0 and earlier | Fedora/Plasma reliability, Analyst view, local tool tracking, alerts, history, and budget features |

Detailed release history lives in [CHANGELOG.md](CHANGELOG.md).

## Non-goals

- hosted account or team service
- cloud database or cross-machine aggregation
- server-side telemetry
- runtime scraping of provider pricing pages
- automatic currency conversion
- a frontend-only package presented as a complete native installation
- non-Linux Browser Sync without a tested platform target
