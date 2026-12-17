<!-- Generated from docs/user-guide/providers.md by scripts/generate_wiki_docs.py; do not edit. -->
# API Providers

Open **Settings → Sources** to configure all 18 API services and 7 AI tools in one searchable master-detail list. Filter by **All sources**, **Enabled**, or **Detected tools**; active sources appear first within **AI tools** and **API services**. Click **Clear search and filters** to restore the full list without modifying enabled sources or staged edits.

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/provider-settings.png" alt="Settings Sources view listing AI tools and API services" width="760"><br>
  <i>Settings → Sources unifies all 7 AI tools and 18 API services with search, capability summary, and explicit verification.</i>
</p>

## Staged editing & verification rules

Every source detail pane follows the same consistent order: source name and status, enable toggle, connection and data source, plan or pricing tier, quota alerts, verification, and advanced overrides.

> [!IMPORTANT]
> **Apply before Verify:** Credentials and source settings are staged locally until you click **Apply**. The **Verify** button remains disabled while edits are pending. **Cancel** discards all staged changes; if a KWallet write fails, staged values stay available for another Apply attempt.

- **Common fields:**
  - **API key:** Stored exclusively in **KWallet** (never written to Plasma config files).
  - **Model / Model override:** Used for model-specific pricing estimates or optional manual tests.
  - **Custom base URL:** Intended for a trusted gateway or proxy. Remote URLs **must use HTTPS**; plain HTTP is permitted only for loopback addresses (`127.0.0.1`, `localhost`, `::1`).
  - **Refresh interval:** Controlled globally in **Settings → General**, with optional per-source overrides when **Advanced settings** is enabled (catalog minimums still apply).
- **Verification states:** Distinguishes confirmed reporting or connectivity from waiting for activity, disabled sources, missing local tools, and configuration errors. Degraded data is shown as a warning, failed checks as errors, and unknown status prompts re-verification rather than claiming success.
- **Browser Sync:** Lives in its own collapsible **Browser sync** section at the bottom of Sources. It is off by default; browser, profile, and refresh edits stage alongside other settings and require **Apply** before testing.

---

## API services with account usage, spend, or balance

### OpenAI
- **Monitoring level:** Actual account usage and spend.
- **Required credential:** **Admin API key** (standard project keys return `403` on organization usage/cost endpoints even if they work for inference). Optional **Project ID** scopes usage to one project.
- **Pagination & completeness:** Follows cursors within a fixed ceiling of **6 pages / 18 attempts** (max 31 buckets for daily usage, max 180 buckets for cost). A new total is published **only after all pages complete**; partial failures keep the prior complete snapshot visibly stale or mark the metric unavailable.
- **Detail scopes:** Usage grouping exposes **model** and **project** detail; cost grouping exposes **project** and **line item** only. The widget **never infers model-level OpenAI cost**.

### Anthropic
- **Monitoring level:** Dual capability — standard connectivity + optional organization usage & cost.
- **Dual credentials:** Configure a **standard API key** (verifies model access), an **Admin API key** (reads read-only organization message-usage and cost reports), or both independently. Adding an Admin key never overwrites the standard key.
- **Refresh bounds:** Startup, manual verification, and credential changes backfill at most **31 UTC daily buckets**; normal refreshes cover current and previous UTC days at most once every 5 minutes.
- **Precision & scoping:** Cost is parsed as integer **micro-USD**. Usage and cost succeed or fail independently; partial failures preserve prior complete values as stale rather than zeroing them. Model, workspace, service-tier, and cost line-item rows stay attached to detail views without double-counting aggregates.

### OpenRouter
- **Monitoring level:** Actual key usage and remaining limit.
- **Scheduled call:** `GET /key` — reports spend and remaining limit for the **configured API key** (which may differ from account-wide totals across multiple keys).

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/source-detail.png" alt="OpenRouter Source Detail showing budget pacing warning, quota window, and daily spend" width="760"><br>
  <i>Source Detail for OpenRouter showing provider-reported quota window, daily cost, budget pacing, and provenance sections.</i>
</p>

### LiteLLM Proxy
- **Monitoring level:** Gateway aggregate usage and spend.
- **Setup:** Enter the proxy **base URL** (HTTPS remotely, HTTP allowed on loopback) and a key permitted to read `GET /spend/logs`.
- **Multi-currency safety:** Preserves each returned currency separately; single-currency spend double-counting is prevented in `v27.0.0+`. Never contacts upstream model providers directly.

### DeepSeek
- **Monitoring level:** Balance and connectivity.
- **Scheduled calls:** `GET /models` and `GET /user/balance`. Account balance represents remaining credit and is kept strictly separate from historical spend.

---

## Connectivity-only API providers

The following 13 providers currently expose model discovery or credential checks without a read-only account usage/billing endpoint:

- **Google Gemini** — create a key in [Google AI Studio](https://aistudio.google.com/apikey); read-only `GET /models` is cached for 24 h. Published tier caps stay documentation-only.
- **Mistral AI**, **Groq**, **xAI / Grok**, **Ollama Cloud**, **Together AI**, **Cohere**, **Cerebras Inference** — read-only `GET /models` connectivity check.
- **Fireworks AI** — requires an account-scoped base URL: `https://api.fireworks.ai/v1/accounts/{account_id}` (no default endpoint). Billing remains disabled pending a validated read-only billing fixture.
- **Perplexity API** — `GET /v1/models` is public and confirms endpoint availability without an API key (never infers account usage).
- **Azure OpenAI** — provide resource endpoint, deployment name, API key, and compatible `api-version`.
- **AWS Bedrock** — provide Access Key ID, Secret Access Key, optional Session Token, AWS Region, and model ID (`GET /foundation-models`).
- **Google Veo** — `GET /models/{model}`; published limits stay separate from live remaining quota.

> [!TIP]
> For the full 18-provider endpoint table, request budgets, scope rules, and step-by-step setup notes for Gemini, LiteLLM, Cerebras, Fireworks, and Perplexity, see [Provider Capabilities](Provider-Capabilities).

---

## Common HTTP & connection errors

| Error | Likely Cause | Action |
| --- | --- | --- |
| **HTTP 401** | Missing, expired, or revoked key, or wrong endpoint | Re-enter the API key, click **Apply**, and **Verify**. |
| **HTTP 403** | Key lacks organization/admin permission | OpenAI and Anthropic usage/cost require **Admin** API keys; LiteLLM requires spend-log read permission. |
| **HTTP 404** | Wrong base URL, API version, deployment, or Fireworks `{account_id}` | Remove custom base URL to test default endpoint, or verify Azure/Fireworks URL fields. |
| **HTTP 429** | Provider rate limit hit | Wait — the scheduler automatically honors `Retry-After` and backs off. |
| **TLS / Host error** | Invalid custom gateway URL or certificate | Clear custom base URL and retry the default HTTPS endpoint. |

Open **Settings → Diagnostics** to inspect typed source-readiness errors and jump directly to any affected source.

---

**Next step:** [Provider Capabilities](Provider-Capabilities) · [Subscription & AI Tools](Subscription-Tools) · [Budget Control & Runway](Runway-Guardrails)
