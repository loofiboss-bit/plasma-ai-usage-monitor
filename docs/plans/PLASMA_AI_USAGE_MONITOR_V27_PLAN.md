# V27 — Reliable Daily Monitoring

- **Target release:** `27.0.0`
- **Base:** `20fd9478d2589063fb2618af202eead921d88679` (main)
- **Performance baseline:** published `v26.0.0`

## Delivery

1. Ship `v27.0.0` directly to close catalog drift issue `#107`. Keep the 30-day
   maintainer review SLO (`stale` provenance state + 14-day daily / 7-day
   candidate & release drift warnings), extend runtime hard expiry to 90 days,
   decouple PR/CTest catalog checks (`--structural-only`) from wall-clock
   expiry, and isolate unit tests with fixture catalogs and relative dates.
2. Bind activation to each KDE notification (`sourceId` across source, budget,
   runway guardrail, and stale notices; `policyId` for budget-pacing policies).
   Confirm quota resets from newer actual observations of the same window after
   the prior reset without losing resets during temporary DND/cooldown.
3. Keep panel favorites by source ID, expose keyboard cycling, share source
   recovery status across Daily Focus, Overview, and Source Detail, make the
   unavailable-source notice dismissible, remove the 500 ms popup load delay,
   wrap quick filter buttons cleanly, stabilize Settings category routing, and
   surface catalog-driven per-tool notifications in Alerts.
4. Fix C++ backend correctness, safety, and GUI-thread responsiveness: set
   `TRANSLATION_DOMAIN`, prevent iterator invalidation in
   `ProviderBackend::cancelRefresh()`/`beginRefresh()`, fix LiteLLM
   single-currency double-counted spend, align `DailyStateModel::Role` with
   `kRoleNames`, honor `CODEX_HOME`, normalize session tool keys in SQL, fix
   Chromium v130+ / `expires_utc` / private temp-dir / cache isolation in
   `BrowserCookieExtractor`, optimize `QuotaRunwayQuery`, move
   `AntigravityMonitor` endpoint discovery off the GUI thread, coalesce
   `DailyStateModel::rebuild()`, and optimize `UsageDatabase::getHistoryCatalog()`.
5. Align CI and COPR on Fedora 44 and 45, trigger Sanitizers on `main` pushes,
   publish a `PKGBUILD` generated from the version-checked Arch recipe template
   and the packaged source's SHA-256, and validate with Debug,
   ASan/UBSan, QML lint, Release performance, and strict release checks.

SQLite v9, configuration schema v3, session exports v1, KWallet and independent
source consent are compatibility requirements.
