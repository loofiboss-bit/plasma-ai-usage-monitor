<!-- Generated from docs/user-guide/understanding-data.md by scripts/generate_wiki_docs.py; do not edit. -->
# Understanding the Data

Different AI providers expose very different APIs. AI Usage Monitor refuses to fabricate missing numbers, convert currencies silently, or label connectivity checks as zero spend. Reading the source and quality labels ensures you interpret cards, charts, insights, and budgets accurately.

## How Overview prioritizes sources

```mermaid
flowchart LR
    A["1. Needs Attention<br/>(Critical / Warning / Error)"] --> B["2. Actual Data<br/>(Provider usage, spend, live quota)"]
    B --> C["3. Estimates & Balances<br/>(Local tool activity, account balance)"]
    C --> D["4. Connectivity Only<br/>(Key/model check, no usage API)"]
    D --> E["5. Unavailable / Waiting<br/>(Stale, expired, waiting for activity)"]
```

- **Daily focus** highlights the single most urgent source or action while separating live quota, next reset, actual spend, local estimates, and fixed fees.
- **Needs attention** filter narrows the visible list only; Daily focus, warning counts, and summary totals always reflect every enabled source.
- **Active sources** (shown in the panel and popup summary) counts only sources with verified actual data, an estimate, or a balance — connectivity-only checks and needs-attention items are counted separately.
- **Waiting for activity:** A detected local tool with zero observed local events is shown as waiting, **not** as an estimate or active usage.

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/attention-state.png" alt="Overview highlighting a critical Codex CLI quota requiring attention" width="760"><br>
  <i>Critical state: Daily focus immediately surfaces the exhausted live quota window with a direct recovery action.</i>
</p>

Click any row to open **Source Detail**, where freshness, quota windows, typed metrics, provenance, coverage, and compatible recent history remain visible together:

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/source-detail.png" alt="Source Detail view for OpenRouter showing budget pacing, quota window, usage summary, and expandable provenance sections" width="760"><br>
  <i>Source Detail exposes freshness, budget pacing warnings, provider-reported quota windows, and expandable Analysis, Data quality, and Technical metrics sections.</i>
</p>

---

## Monitoring levels

| Level | What the widget can establish | Examples |
| --- | --- | --- |
| **Actual usage and spend** | Provider reports account usage, billing, or both | OpenAI (Admin key), Anthropic (Admin key) |
| **Actual key usage** | Provider reports usage and limits attached to the configured API key | OpenRouter |
| **Gateway aggregate** | Proxy/gateway reports traffic and spend routed through it | LiteLLM Proxy |
| **Balance and connectivity** | Provider reports an account credit balance and confirms access | DeepSeek |
| **Connectivity only** | Read-only check confirms credentials or model discovery — **not** usage or spend | Gemini, Mistral, Groq, xAI, Azure, Bedrock, Cerebras, Fireworks, Perplexity, etc. |

See [Provider Capabilities](Provider-Capabilities) for the complete Catalog v7 contract across all 18 providers.

> [!NOTE]
> **Anthropic dual capabilities:** Anthropic can occupy two levels simultaneously — a standard API key verifies model connectivity while an optional Admin API key reads organization message usage and cost. Both retain independent availability and failure states. Cache-read and cache-creation input tokens stay explicit metric kinds, and Priority Tier usage never implies Priority Tier cost is available.

---

## Source labels

| Label | Meaning |
| --- | --- |
| **Actual API usage** | Returned directly by a provider usage endpoint |
| **Billing API** | Spend reported directly by a provider billing or cost endpoint |
| **Estimated pricing** | Observed tokens multiplied by the reviewed local pricing catalog (useful for trends, not an invoice) |
| **Response headers** | Live rate-limit metadata returned alongside a request |
| **Local tool data** | Observed from local coding-tool state files or counters |
| **Browser Sync Labs** | Retrieved from an authenticated local browser or CLI session (opt-in) |
| **Published documentation** | Static vendor plan description or cap — **never** live remaining quota |

---

## Unknown vs. zero & freshness rules

> [!IMPORTANT]
> **Unknown is never coerced to zero.** Unknown means the source did not supply a compatible value; `0` means the source explicitly reported zero. This distinction is preserved across the UI, SQLite database, JSON/CSV exports, notifications, and Prometheus `/metrics`.

- **15-minute freshness window:** Metrics older than 15 minutes, carrying a future timestamp, past their reset time, or missing an observation timestamp are excluded from live daily counts and quality classes. Source Detail retains expired values explicitly as **Last known** with their timestamp.
- **Remaining requests:** Shows an em dash (`—`) when no compatible metric exists, and `0 req` only when a source explicitly reports zero.
- **Strict spend separation:** Values combine only when currency, exact time bounds, measurement semantics, and actual/estimated quality all match. For example, `USD 10 this month`, `USD 5 today`, and `USD 100 all time` remain three separate rows. Tokens, requests, and credits keep their native units and are never formatted as money.
- **No currency conversion:** Observations stay in their reported ISO 4217 currency. The widget never adds USD and EUR together. Multi-currency LiteLLM logs keep each currency separate, and USD budget policies pause when observed spend uses another currency.

---

## Lowest live quota and next live reset

- **Lowest live quota** selects the smallest remaining percentage across compatible **provider-reported or synchronized** quota windows.
- **Next live reset** selects the earliest upcoming reset across those same live windows.
- **Independent dimensions:** A weekly window at `10%` remaining can drive *Lowest live quota* while a 5-hour window at `80%` remaining drives *Next live reset*.
- Published plan caps, locally configured activity targets, stale snapshots (> 15 min), and expired windows are withheld from live panel headlines until a fresh authenticated observation arrives.
- Reset countdowns tick on a shared presentation clock without making additional network requests.

---

## Insights (Analyst) sample requirements

Insights evaluates compatible observations over its requested UTC period and refuses to compute misleading early metrics when data is sparse:

| Metric / Insight | Minimum Requirement | Behavior When Unmet |
| --- | --- | --- |
| **Average daily spend** | 3 recorded days | Marked unavailable with observed vs. required counts |
| **Volatility & anomaly candidates** | 7 recorded days | Marked unavailable |
| **Week-over-week change** | Two complete 7-day windows + non-zero previous window | Marked unavailable |
| **Output / Input ratio** | 3 compatible days with positive input tokens | Marked unavailable (a reported zero output yields a valid `0.0`) |

- **Anomaly candidates** must exceed the period mean by at least **2 population standard deviations** *and* by at least **1 currency unit or 50% of baseline**. They are prompts for review, not causal diagnoses.
- **Mixed currencies** pause cost-derived Insights KPIs unless a single compatible currency is selected, while compatible token, request, and local-tool activity remains visible.
- **Output / Input Ratio** is purely descriptive — it is not a score of prompt quality or efficiency.

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/analyst-insufficient.png" alt="Insights view explaining why results are unavailable when only 1 of 30 days is recorded" width="760"><br>
  <i>When sample thresholds are not met, Insights explicitly reports the recorded coverage instead of printing misleading zeros.</i>
</p>

---

## Catalog review SLO & hard expiry

Provider pricing and subscription evidence are shipped with package updates and validated against two built-in freshness rules introduced in v27:

- **30-day review SLO (`stale` warning):** Surfaces in Diagnostics when supporting vendor documentation has not been reviewed within 30 days.
- **90-day runtime hard expiry:** Checked continuously during running sessions and after system wake. Once expired, **new local price estimates** pause with an explanation in Source Detail; **actual provider-reported billing and live authenticated quotas remain fully usable**. Historical observations keep their original catalog provenance immutably.

---

## Background traffic & retry behavior

- Scheduled provider requests are **read-only** and never execute inference. Manual inference tests are clearly labeled and opt-in.
- Refresh deadlines are scheduled from `lastSuccess` (completed request time).
- **Retryable errors** (network blips, HTTP 429, 5xx) wait using bounded exponential backoff with deterministic jitter and always respect provider `Retry-After` headers. Source Detail shows the next permitted retry time and disables manual refresh while the cooldown window is active.
- **User-action errors** (401, 403, invalid config) pause automatic polling until you repair credentials and explicitly verify the source.
- **Offline detection:** When the OS reports explicitly offline state, external scheduled polling pauses until reconnection (manual refresh, local watchers, and loopback daemons stay available). Recovery refreshes coalesce to one pending call per source after wake or reconnect.

---

**Next step:** [API Providers](Providers) · [Provider Capabilities](Provider-Capabilities) · [Budget Control & Runway](Runway-Guardrails)
