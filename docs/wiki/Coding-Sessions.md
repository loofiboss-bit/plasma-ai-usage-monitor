<!-- Generated from docs/user-guide/coding-sessions.md by scripts/generate_wiki_docs.py; do not edit. -->
# Coding Sessions & Projects

AI Usage Monitor can maintain a **local, searchable history of reported token usage** from **Codex** and **Claude Code** inside your SQLite v9 database.

> [!NOTE]
> Session history is **completely separate** from subscription quota cards. Recorded session tokens reflect what the local CLI logged on this machine — they are **not** a subscription percentage, vendor invoice, or productivity metric. You do not need any API key to use this feature.

---

## Try it with one tool

1. Open **Settings → History**, toggle on **Codex session data** or **Claude Code session data**, and click **Apply**.
2. Wait for the first background scan to complete (scan progress and imported event counts appear directly in History settings).
3. Open **History → Sessions** (`Alt+2` → **Sessions**), choose your tool, and start with **30 days** when inspecting existing logs.
4. Search the **project** or **model** chooser and select a result to apply the filter. *(Typing only filters chooser options; clicking an option updates the data filter.)*
5. Click any session or daily row to inspect token categories and coverage. Use **Export → Export JSON** or **Export CSV** for an anonymized filtered export.
6. Optional: give anonymous projects readable local names in **Settings → History → Project aliases**.

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/settings-history.png" alt="Settings History showing Coding Session History opt-ins, scan status, and Project aliases" width="760"><br>
  <i>Settings → History: independent Codex and Claude Code opt-ins, scan & coverage status, rescan/delete controls, and local Project aliases.</i>
</p>

---

## Independent opt-in & background scanning

- **Separate consent:** Codex and Claude Code each have their own off-by-default toggle in **Settings → History**. Consent takes effect only after clicking **Apply**.
- **Initial backfill & cadence:** First import scans supported local JSONL logs from up to the **last 30 calendar days** (bounded by your History retention setting). Enabled tools rescan every **60 seconds** in the background (at most one importer active at a time). The widget never installs hooks or launches either tool.
- **Transactional safety:** Failed SQLite writes roll back the entire file transaction (including counters and checkpoints) so the next scan retries cleanly.
- **Bounded resource limits:**
  - Max **50,000 files discovered** and **5,000 files processed** per scan
  - Max **256 MiB read** per scan; individual files over **100 MiB** are skipped
  - Oversized JSONL records are skipped in bounded chunks without halting later valid records or creating duplicate fragments on rescan
  - Unchanged completed files do not consume the per-scan file budget; new files get priority while pending files rotate fairly
- **Delete vs. Rescan:**
  - **Rescan local sessions** triggers immediate discovery (disabled while a scan is active).
  - **Delete session history** removes local session records and project aliases from the widget's database without touching original Codex/Claude logs. For Codex, existing sessions establish a fresh cumulative baseline so rescans and restarts never resurrect deleted totals; sessions proven via creation metadata to start after deletion count their first snapshot, otherwise the first snapshot is conservatively excluded with partial coverage.

---

## Anonymous project identities & local aliases

Raw filesystem paths are **never** persisted to the database, logs, diagnostics, or exports. Instead, projects receive a random user-local **HMAC identity**.

To display friendly project names:
1. Open **Settings → History → Project aliases** and click **Create project**.
2. Pick the project folder used by Codex or Claude Code and enter your preferred label.
3. The widget hashes the folder locally to match the anonymous identity and discards the path.
4. Rename or delete aliases at any time without affecting stored session history. Only aliases you create appear in the management list.

> [!TIP]
> **Cross-tool aliases in v27:** In **Insights → Coding sessions → All tools**, comparisons automatically resolve your local project aliases across both Codex and Claude Code so multi-tool work on the same repository lines up cleanly.

---

## Explore, search & filter sessions

Open **History → Sessions** to browse in three modes — **Sessions**, **By Day**, and **By Project** — or jump straight from the compact summary in **Source Detail**:

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/coding-sessions-detail.png" alt="Codex CLI Source Detail showing compact Coding sessions card" width="760"><br>
  <i>Source Detail provides a quick Coding sessions snapshot with a direct link to full session history.</i>
</p>

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/coding-sessions-history.png" alt="History Sessions view filtered by Codex, 7 days, and gpt-5-codex model" width="760"><br>
  <i>History → Sessions with searchable project/model choosers, active filter badge, compact Export action, and right-aligned coverage indicators.</i>
</p>

### Search & filter rules

- **Full-list case-insensitive search:** Both project and model choosers search across **every** matching project or reported model — even beyond the 100-row UI analysis cap. Your active selection stays pinned and visible even if it does not match the current search text.
- **Model filtering:** Choose **All models**, an exact reported model ID (e.g., `gpt-5-codex`), or **Unknown model**. For multi-model sessions, only events matching the chosen model contribute to token totals while each matching session counts once.
- **Filter transitions:** Changing the tool resets project, model, and chooser searches. Changing project or period keeps your model filter.
- **Periods & time zones:** **Today**, **7 days**, **30 days**, and **Custom** (inclusive local calendar dates within retention through today). Local midnight boundaries convert accurately to UTC intervals, including across DST transitions.
- **Drill-down & return:** Clicking a daily row or project/model analysis row opens filtered sessions while preserving other filters; returning restores the previous view, chooser searches, page, scroll position, and keyboard focus.
- **Pagination & error recovery:** Analysis lists cap display at **100 rows** (`Showing 100 of N`) while overall totals include every matching event. Database errors show a localized explanation with **Try again** (distinct from an empty filter match), and stale async results cannot overwrite newer selections.

---

## Compare completed periods (Insights)

Open **Insights → Coding sessions** (`Alt+3` → **Coding sessions**) to compare completed local calendar days without partial-day distortion:

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/coding-sessions-comparison.png" alt="Insights Coding sessions comparing 7 completed days against the previous 7 completed days" width="760"><br>
  <i>Previous-period comparison over 7 completed days showing session count, total, input, and output tokens with explicit reported/missing category counts.</i>
</p>

- **Periods:** Compare the last **7 completed days**, **30 completed days**, or a **Custom** completed range against the immediately preceding window of equal length. View **Today** separately for live in-progress activity.
- **Cross-tool & breakdown analysis:** Filter by **Codex**, **Claude Code**, or **All tools** (`By tool`, `By project`, `By model`, `By day`) with token share (`sharePercent`), cache hit efficiency (`cacheHitPercent`), and per-category coverage counts (`N reported · M missing`).
- **Strict comparability rules:**
  - **Cache is a subtotal of input:** Total tokens = `input + output` (cache read/write tokens are never double-counted on top of input).
  - **Coverage-gated ratios (`v27`):** Ratios and percentage changes require comparable coverage; incomplete imports, missing categories, or retention gaps keep observed totals visible while suppressing misleading derived percentages.
  - **Zero vs. empty:** An empty period does not prove zero usage. A recorded zero baseline yields an absolute delta (`+N`) without dividing by zero.
  - **30-day comparisons** require 60 days of retained history — enabling history does not backfill beyond the initial 30-day import ceiling.

---

## Token & coverage semantics

| Rule | Behavior |
| --- | --- |
| **Token categories** | `input`, `output`, `cache_read`, and `cache_write` stay separate. Unreported categories stay unavailable (`null`), never `0`. |
| **Codex deduplication** | Repeated cumulative snapshots never double-count. Counter resets or unverified fork/agent lineage start a safe baseline and mark coverage **partial**. |
| **Claude Code deduplication** | Deduplicated by message identity; a later complete record updates the entry instead of duplicating. Conflicting message IDs remain excluded until history is deleted. |
| **Coverage states** | Flags partial periods caused by retention boundaries, counter resets, unverified lineage, or unsupported/truncated/unreadable records. A clean latest scan never erases a historical gap. |

---

## Manual anonymized export (schema v1)

Click **Export** in **History → Sessions** or **Insights → Coding sessions** to export the exact active filter (tool, project, model, date boundaries) as **JSON** or **CSV** (session export schema v1):

- **Snapshot consistency:** Opening the export dialog locks the current filter and UTC window so background scans cannot mutate the exported slice.
- **Privacy by design:** Generates **export-local anonymous IDs** and omits project aliases, search text, filesystem paths, credentials, and raw tool/session identifiers. Unavailable JSON token categories remain `null`.
- **Atomic streaming:** Streams directly from SQLite to a private, atomically replaced file so large exports use minimal RAM and failures never corrupt an existing file.
- Session data, aliases, and private HMAC keys are **excluded** from configuration backups, scheduled provider exports, diagnostics, Prometheus, and webhooks.

---

## Upgrade & compatibility

`v27.0.1` uses the same **SQLite schema v9**, **configuration schema v3**, and **session export schema v1** introduced in `v24–v26`. Upgrading from any `v24.x`, `v25.x`, `v26.x`, or `v27.0.0` release retains all imported session history, local aliases, and independent tool opt-ins with zero reimport required.

---

**Next step:** [Budget Control & Runway](Runway-Guardrails) · [History, Insights & Integrations](History-and-Integrations) · [Privacy & Security](Privacy-and-Security#local-coding-session-history)
