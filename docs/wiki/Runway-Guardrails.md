<!-- Generated from docs/user-guide/runway-guardrails.md by scripts/generate_wiki_docs.py; do not edit. -->
# Budget Control & Runway Guardrails

**Budget Control** turns compatible local spend observations into deterministic policy alerts and pacing forecasts. **Quota runway** projects whether live synchronized request/token windows are on track to exhaust before reset.

> [!IMPORTANT]
> Both systems are strictly **informational and read-only**. They run locally on SQLite history and never call an LLM, run inference, convert currencies, switch models, or mutate any provider account or remote budget.

---

## Create & stage a budget policy

Open **Settings → Budget Control**, click **Create** (or pick a template), configure your policy fields, and click **Apply**.

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/budget-control.png" alt="Settings Budget Control policy editor showing OpenAI monthly policy and live threshold preview" width="760"><br>
  <i>Settings → Budget Control: searchable policy list, capability-driven scope pills, IANA time zone selector, snooze control, and interactive threshold preview.</i>
</p>

> [!NOTE]
> **Atomic staged writes:** Switching fields, leaving Settings, or clicking **Cancel** never modifies saved policies. Clicking **Apply** validates and writes all policy changes atomically in a single SQLite transaction.

### Policy fields

| Field | Contract |
| --- | --- |
| **Source** | One catalog-supported provider with compatible spend data (connectivity-only providers cannot produce budget guidance). |
| **Scope** | **Aggregate** (compatible account/gateway total) or **Scoped** (one catalog-declared dimension such as project, workspace, model, service tier, or line item). |
| **Value class** | **Actual provider cost** (billing/usage endpoints only) or **Estimated** (local pricing-catalog estimates only) — never mixed. |
| **Currency & Limit** | Checked ISO 4217 currency stored in integer minor units (e.g., cents). No FX conversion; unknown currency precision becomes unavailable. |
| **Period** | `Calendar day`, `ISO week` (Monday start), `Calendar month`, `Anchored month` (reset day `1–28`), or verified `Provider reset` (requires authenticated stable reset + catalog contract). |
| **Time zone** | Saved IANA zone (e.g., `Europe/Stockholm`) for calendar policies. Local boundaries map to exact UTC half-open intervals `[start, end)`, handling 23- and 25-hour DST transitions cleanly. *(Legacy migrated v17 budgets preserve UTC.)* |
| **Warning / Critical** | Must satisfy `0 < warning ≤ critical ≤ 100` (defaults to `80% / 90%`). |
| **Actions** | Policies can be **duplicated**, **disabled** without deletion, **deleted** with confirmation, or **snoozed** until the next period start. |

---

## Supported scopes & `Unattributed` spend

Catalog v7 determines which dimensions each provider exposes:

| Provider | Supported Policy Scopes |
| --- | --- |
| **OpenAI** | Aggregate, `project` cost, `line item` cost *(model-level cost is never inferred)* |
| **Anthropic** | Aggregate, `workspace`, `model`, `service tier`, and Admin API reported cost line items |
| **OpenRouter** | Aggregate |
| **LiteLLM Proxy** | Aggregate *(plus validated gateway scopes if explicitly declared by catalog contract)* |

- Source Detail initially renders up to **8 scope rows**; click **Show all** to expand remaining scopes on demand. Deleted or renamed upstream objects retain a safe local label snapshot.
- **`Unattributed`:** When compatible scoped totals are lower than the aggregate total, the remainder appears as **Unattributed** (within minor-unit rounding). If scoped totals exceed aggregate, the mismatch becomes **unavailable** rather than displaying negative attribution. Scoped rows are **never** added back into aggregate totals.

---

## Pacing engine (`budget-pacing-v2`)

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/analyst-sufficient.png" alt="Insights view showing Budget pacing warning card with Spent, Remaining, Safe today, Evidence, and Spend trend" width="760"><br>
  <i>Budget pacing in Insights displaying Spent, Remaining, Safe today, projected overrun timestamp, previous-period delta, evidence grade, and method.</i>
</p>

Each policy evaluation outputs:

- Current period start/end, **Spent**, **Remaining**, and percentage consumed
- **Projected spend** at period end and **predicted overrun time** (when evidence supports it)
- **Safe today:** `max(0, min(remaining_budget, today_remaining_pro_rata_room))` — never negative
- **Remaining daily allowance:** Remaining budget divided by remaining local calendar days (including today)
- **Evidence grade:** Sample count, coverage percentage, and method (`budget-pacing-v2`)
- **Previous-period comparison:** Strictly same policy, scope, currency, and value class
- **Typed unavailable reason** whenever calculation cannot be safely grounded

> [!NOTE]
> Forecast baselines use **completed compatible UTC days** and exclude the current incomplete UTC day. Missing days are **never** filled with zero (explicitly recorded zeros remain valid). Forecasts are computed at runtime and never written back into observation history as provider facts.

---

## Deterministic risk order & state transitions

```mermaid
flowchart TD
    Check{"Required contract &<br/>evidence present?"}
    Check -->|"No"| Unavail["Unavailable (0)<br/>Typed reason shown; never 'Safe'"]
    Check -->|"Yes"| Limit{"Spend >= 100%<br/>of limit?"}
    Limit -->|"Yes"| Exceeded["Exceeded (4)"]
    Limit -->|"No"| Crit{"Spend >= Critical %?"}
    Crit -->|"Yes"| Critical["Critical (3)"]
    Crit -->|"No"| Warn{"Spend >= Warning % OR<br/>Projected period overrun?"}
    Warn -->|"Yes"| Warning["Warning (2)"]
    Warn -->|"No"| Safe["Safe (1)"]
```

- **Priority:** Current incidents always rank ahead of future projected risk in Overview.
- **No false recovery:** A risky policy (`Warning`/`Critical`/`Exceeded`) that becomes `Unavailable` is **never** reported as healthy or recovered, and `Unavailable → Safe` does not trigger a recovery alert.
- **Common unavailable reasons:** `no-data`, `insufficient-samples`, `mixed-value-class`, `mixed-currency`, `scope-unavailable`, `unstable-reset`, `invalid-policy`, `unknown-currency`, and `query-failed`.

---

## Quota runway (synchronized rate limits & tool quotas)

Quota runway answers one question: *will remaining requests or tokens hit zero before the reported reset?*

- **Required evidence:** At least **4 compatible samples** spanning **≥ 15 minutes**, latest sample **≤ 15 minutes old**, consistent source/unit/limit/scope/window/reset, and sufficient coverage.
- **Algorithm:** Uses a bounded deterministic **Theil–Sen median slope** to project exhaustion time (flat compatible usage evaluates as **Safe**).
- **Thresholds:**
  - **Warning:** Projected exhaustion precedes the window reset.
  - **Critical:** Projected exhaustion is within `max(60 minutes, 25% of remaining window)`.
- Changed reset timestamps, non-monotonic jumps, stale snapshots, or missing contracts cleanly evaluate as **Unavailable**.

---

## Persist-before-delivery notifications & snooze

Enable notifications per policy in **Settings → Budget Control** and globally in **Settings → Alerts**.

- **Exactly five event types:** `warning`, `critical`, `exceeded`, `recovered` (only real risky → safe), and `period reset` (at most once per policy and period).
- **Crash-safe deduplication:** State transitions and events commit atomically to SQLite **before** KDE/webhook delivery. DND, cooldown, or transient delivery errors leave pending/suppressed delivery rows instead of dropping or duplicating events across restarts.
- **Click-to-policy routing (`v27`):** Clicking a KDE budget notification opens **Budget Control** directly with that policy selected.
- **Snooze:** Silences policy alerts until the next period begins, then automatically expires at period reset.

---

## Webhooks, Prometheus & privacy boundary

- **Slack & Discord:** Allow-listed payload contains only provider display name, risk state, coarse percentage class, period, and local link text. Raw policy IDs, scope IDs, project/workspace names, and credentials are never sent.
- **Prometheus:** Fixed low-cardinality labels (`source`, `risk`, `value_class`) — policy IDs and raw scopes are forbidden. `ai_usage_guardrail_risk_state` maps to `0=unavailable`, `1=safe`, `2=warning`, `3=critical`, `4=exceeded`.
- **Backups:** Explicit schema-v3 configuration backups retain policy scope identities so policies restore accurately — treat backup files as sensitive local data.

---

**Next step:** [History, Insights & Integrations](History-and-Integrations) · [Configuration & Architecture](Configuration-and-Architecture) · [Troubleshooting](Troubleshooting#budget-policy-or-runway-forecast-is-unavailable)
