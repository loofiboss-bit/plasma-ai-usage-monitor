<!-- Generated from docs/user-guide/release-history.md by scripts/generate_wiki_docs.py; do not edit. -->
# Release History & Roadmap

Track shipped milestones, schema compatibility across upgrades, and what is planned next. For complete commit-level history, see [`CHANGELOG.md`](https://github.com/loofiboss-bit/plasma-ai-usage-monitor/blob/main/CHANGELOG.md) and [GitHub Releases](https://github.com/loofiboss-bit/plasma-ai-usage-monitor/releases).

---

## Schema & upgrade compatibility matrix

| Release Series | SQLite Schema | Config Backup Schema | Session Export Schema | Upgrade Notes |
| --- | :---: | :---: | :---: | --- |
| **v27.0.1** *(Current)* | v9 | v3 | v1 | Direct in-place upgrade from `v24.x–v27.0.0`; all settings, KWallet secrets, aliases, and session opt-ins preserved. |
| **v27.0.0** | v9 | v3 | v1 | Adds per-tool Alerts, Arch `PKGBUILD`, 30d/90d catalog SLO/expiry, C++ reliability hardening. |
| **v26.0.0** | v9 | v3 | v1 | AI Control Center: favorites, panel scroll cycling, completed-day cross-tool session comparisons. |
| **v25.0.x** | v9 | v3 | v1 | Searchable project & exact-model session filters, coverage-aware paging, KCMUtils RPM fix. |
| **v24.0–v24.2** | v9 | v3 | v1 | Introduced SQLite v9 (auto-migrated from v8), opt-in Codex & Claude Code session history, unified Sources UI. |

---

## Recent releases

### v27.0.1 — Visual Polish & Breeze UI Fixes *(2026-12-02)*
- Fixed duplicate text painting behind editable Breeze `ComboBox` controls in **Budget Control** (`Currency`) and **Sources** (`Model override`).
- Switched custom-header Insights cards to `Kirigami.AbstractCard` with clean bottom padding so chart X-axis labels stay inside card borders.
- Expanded `Support report` field height in **Native Plugin Recovery** so all 5 diagnostic lines display without clipping, and centered helper text.
- Hid `destinationLoader` during **Guided First Success** so onboarding uses full popup height with all source options and navigation buttons visible.
- Fixed full-width section dividers (`AI tools` / `API services`) in Sources, compact `Export` button, and right-aligned coverage labels in Coding Sessions.
- Recaptured and verified all 14 Wayland screenshots against the `v27.0.1` source tree; published Fedora 44/45 COPR builds, Arch `PKGBUILD`, and KDE Store update.

### v27.0.0 — Reliable Daily Monitoring *(2026-12-02)*
- **Panel & navigation:** Track selected favorite by stable source ID with context-menu cycling and tooltip naming; removed the 500 ms popup open delay; wrapped narrow quick-filter pills cleanly.
- **Notifications:** Direct click-through to exact source or budget policy across source, budget, quota-runway, and stale notices; per-window confirmed *Quota Reset Ready* notices resilient to DND/cooldown; added catalog-driven **Per-Tool Notifications** toggles in **Settings → Alerts**.
- **Cross-tool comparisons:** Resolved local project aliases in **All tools** session comparisons and added coverage-gated ratio annotations.
- **Catalog freshness:** Added 30-day review SLO (`stale`) and 90-day runtime hard expiry across provider and subscription catalogs.
- **Native C++ hardening:** Fixed LiteLLM single-currency spend double counting, `ProviderBackend` reply cancellation, `CODEX_HOME` handling, Chromium v130+ cookie decryption and `0700`/`0600` temp isolation, async Antigravity endpoint discovery with TLS cert caching, `QuotaRunwayQuery` latency, and SQL-aggregated `UsageDatabase::getHistoryCatalog()`.
- **Packaging:** Aligned Fedora 44/45 COPR builds and added version-checked Arch Linux `PKGBUILD` on GitHub Releases.

### v26.0.0 — AI Control Center & Smart Usage Experience *(2026-11-01)*
- Shared favorite sources across Overview and panel with quick filters (*All*, *Favorites*, *Needs attention*) and mouse-wheel cycling.
- Multi-window quota strips with relative countdowns + local clock times, keyboard navigation (`Alt+1..3`, `Escape`), and optional panel modes for today's local session tokens and session count.
- Completed-calendar-day session comparisons across *All tools*, projects, models, and days with token share (`sharePercent`) and cache hit efficiency (`cacheHitPercent`).

### v25.0.0 & v25.0.1 — Searchable Session History *(2026-10)*
- Case-insensitive searchable project and exact-model filters across sessions, daily views, analysis, and anonymized manual exports.
- Bounded oversized-record recovery, deletion baseline persistence for Codex, retryable query errors, and `v25.0.1` KCMUtils build dependency fix for clean RPM buildroots.

### v24.0.0 – v24.2.0 — Coding Sessions & Structured Usage
- Independently opt-in local session history for Codex and Claude Code (SQLite v9) with anonymous HMAC project identities and local aliases.
- Unified **Sources** settings combining API services and AI tools, structured **Overview** Daily Focus, and streamlined **Source Detail**.

---

## Upcoming roadmap: v28.0.0

Planned for the next major release — *Deeper Local Telemetry & Extensible Integrations* (subject to change; see [`ROADMAP.md`](https://github.com/loofiboss-bit/plasma-ai-usage-monitor/blob/main/ROADMAP.md)):

1. **New Local Coding Tools & SQLite v10:**
   - Opt-in local session parsers for **Gemini CLI** (`~/.gemini/tmp/*/chats/*.json`) and **OpenCode** (`~/.local/share/opencode/`).
   - Transactional SQLite v9 → v10 migration (with automatic `.v27-backup`) supporting extensible allow-listed `tool_id` values and new composite indexes for faster history/session queries.
2. **Direct Local Telemetry & Auth for Existing Tools:**
   - Direct read-only OAuth sync for **Claude Code** (`~/.claude/.credentials.json`) as a first-class alternative to Browser Sync.
   - Personal **GitHub Copilot** quota polling via `gh` CLI/OAuth.
   - Upgrade **Cursor** (`state.vscdb`), **Windsurf**, and **JetBrains AI** from file-mtime activity watchers to structured local telemetry.
3. **Opt-In Signed Catalog Feed in Settings:**
   - Explicit off-by-default Settings toggle connecting `CatalogUpdateManager` to the Ed25519-signed `catalog-feed` branch for pricing/subscription refreshes between package updates, with manual check and provenance display in Diagnostics.
4. **Observability & External Integrations:**
   - Low-cardinality local coding-session aggregates in Prometheus `/metrics`.
   - Lightweight `/health` JSON endpoint on `LocalMetricsServer`.
   - Generic custom HTTPS JSON webhook templates (allow-listed semantic fields) alongside Slack and Discord.

---

**Related pages:** [Home](Home) · [Installation](Installation) · [Configuration & Architecture](Configuration-and-Architecture)
