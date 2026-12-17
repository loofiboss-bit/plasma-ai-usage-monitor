<!-- Generated from docs/user-guide/provider-capabilities.md by scripts/generate_wiki_docs.py; do not edit. -->
# Provider Capabilities (Catalog v7)

This reference mirrors the shipped **Catalog v7** runtime contract used by AI Usage Monitor `v27.0.1`.

> [!IMPORTANT]
> - **All scheduled requests are strictly read-only** and **never** run billable inference.
> - **Connectivity never implies usage or spend:** Providers without a read-only billing/usage API remain clearly labeled as *Connectivity/model discovery only*.
> - Missing values remain unavailable (`null`) across QML, SQLite, exports, alerts, and Prometheus — never coerced to zero.

---

## Complete API provider matrix (18 providers)

| Provider | Monitoring Level | Scheduled Read-Only Call(s) | Scope | Max Request Budget | Billable Background Call |
| --- | --- | --- | --- | ---: | --- |
| **OpenAI** | Actual account usage & spend | `GET /organization/usage/completions`; `GET /organization/costs` | credential / account | 18 | No |
| **Anthropic** | Actual account usage & spend | `GET /models`; `GET /organizations/usage_report/messages`; `GET /organizations/cost_report` | credential / account | 64 | No |
| **OpenRouter** | Actual key usage & balance | `GET /key` | credential / account | 1 | No |
| **LiteLLM Proxy** | Gateway aggregate usage & spend | `GET /spend/logs` | gateway | 1 | No |
| **DeepSeek** | Balance & connectivity | `GET /models`; `GET /user/balance` | credential / account | 2 | No |
| **Google Gemini** | Connectivity / model discovery only | `GET /models` | credential / account | 20 | No |
| **Mistral AI** | Connectivity / model discovery only | `GET /models` | credential / account | 1 | No |
| **Groq** | Connectivity / model discovery only | `GET /models` | credential / account | 1 | No |
| **xAI / Grok** | Connectivity / model discovery only | `GET /models` | credential / account | 1 | No |
| **Ollama Cloud** | Connectivity / model discovery only | `GET /models` | credential / account | 1 | No |
| **Together AI** | Connectivity / model discovery only | `GET /models` | credential / account | 1 | No |
| **Cohere** | Connectivity / model discovery only | `GET /models` | credential / account | 1 | No |
| **Google Veo** | Connectivity / model discovery only | `GET /models/{model}` | credential / account | 1 | No |
| **Azure OpenAI** | Connectivity / model discovery only | `GET /openai/models?api-version={api_version}` | credential / account | 1 | No |
| **AWS Bedrock** | Connectivity / model discovery only | `GET /foundation-models` | credential / account | 1 | No |
| **Cerebras Inference** | Connectivity / model discovery only | `GET /models` | credential / account | 1 | No |
| **Fireworks AI** | Connectivity / model discovery only | `GET /models` | credential / account | 3 | No |
| **Perplexity API** | Connectivity / model discovery only | `GET /v1/models` | public | 1 | No |

---

## Local & subscription AI tools matrix (7 tools)

| Tool | Live Synchronized Quota | Local Activity Watcher | Local Coding-Session Token History | Plan Detection |
| --- | --- | --- | --- | --- |
| **Google Antigravity 2.x** | Yes — loopback pinned-TLS daemon (`GetUserStatus`, `RetrieveUserQuotaSummary`) | — | — | Automatic |
| **Codex CLI** | Yes — automatic local `codex login` auth (5 h & weekly); optional Browser Sync fallback | Yes (fallback) | Yes — opt-in (**Settings → History**) | Configurable |
| **Claude Code** | Optional — Browser Sync Labs | Yes | Yes — opt-in (**Settings → History**) | Configurable |
| **GitHub Copilot** | Optional — GitHub token for org seat metrics | Yes | — | Configurable |
| **Cursor** | — | Yes | — | Configurable |
| **Windsurf** | — | Yes | — | Configurable |
| **JetBrains AI** | — | Yes | — | Configurable |

---

## Capability & scope rules

- **Cursor-complete pagination (OpenAI & Anthropic):** A partial pagination failure never publishes an incomplete total; the prior complete snapshot stays visibly stale or unavailable.
- **Scoped detail without double-counting:**
  - **OpenAI:** Usage groups by `model` and `project`; cost groups by `project` and `line item` *(model-level OpenAI cost is never inferred)*.
  - **Anthropic:** Usage groups by `model`, `workspace`, and `service tier`; cost retains Admin API `line item` detail.
  - Aggregate rows drive daily status and runway; scoped rows stay detail-only and are never re-added into aggregate totals.
- **Currencies & credits:** `creditBalance` and spend values are never summed across currencies or converted.
- **Rate limits vs. published caps:** `rateLimits` represents a live limit/remaining pair; static vendor docs stay labeled as published documentation and never drive *Lowest live quota* or *Next live reset*.

---

## Provider-specific setup guides

### Google Gemini Developer API
1. Create an API key in [Google AI Studio](https://aistudio.google.com/apikey).
2. Open **Settings → Sources → Google Gemini**, enable it, enter the key, and click **Apply**.
3. Keep the default base URL unless routing through a trusted compatible gateway. Select a catalog model or type a custom model ID if a newly released model is not yet listed.
- **Scheduled traffic:** Read-only `GET /models` cached for **24 hours**; confirms key access without reporting spend or live quota. An explicit token-count diagnostic is available separately on demand.
- **Common errors:** `400` invalid model/parameter/custom URL; `401/403` restricted or invalid key; `429` project rate limit.

### LiteLLM Proxy
1. Open **Settings → Sources → LiteLLM Proxy** and enable it.
2. Enter your proxy **Base URL** (HTTPS for remote hosts; plain HTTP allowed on loopback `127.0.0.1` / `localhost` / `::1`).
3. Enter a gateway key permitted to read `GET /spend/logs`, click **Apply**, and click **Verify**.
- **Scheduled traffic:** Reads aggregate spend logs directly from the proxy without calling upstream model providers or running inference. Multiple currencies stay strictly separate.
- **Common errors:** `401/403` key lacks spend-log permission; `404` wrong base URL or spend endpoint disabled; empty data when no spend logs match the range/key. Check LiteLLM RBAC before granting a broader admin key.

### Cerebras Inference
1. Generate an API key in the Cerebras Cloud console.
2. Open **Settings → Sources → Cerebras Inference**, enable it, save the key with the default base URL, click **Apply**, and **Verify**.
- **Scheduled traffic:** Read-only `GET /models` confirms connectivity; spend/usage remain `Unknown`. The shipped fallback model list helps display models when discovery fails, but never counts as connectivity evidence.

### Fireworks AI
1. Create an API key in Fireworks AI account settings.
2. Open **Settings → Sources → Fireworks AI**, enable it, enter your key, and set the required **account-scoped base URL** (Fireworks has no default endpoint):
   ```text
   https://api.fireworks.ai/v1/accounts/{account_id}
   ```
3. Click **Apply** and **Verify**.
- **Scheduled traffic:** Read-only model discovery. Fireworks billing remains disabled until a deterministic read-only billing fixture is verified.

### Perplexity API
1. Open **Settings → Sources → Perplexity API** and enable it (leave custom base URL empty).
2. Because `GET /v1/models` is public, scheduled connectivity checks confirm endpoint reachability even without an API key (never infers account usage or balance).
3. Any explicit manual inference test requires valid credentials and may consume quota or money.

### Azure OpenAI & AWS Bedrock
- **Azure OpenAI:** Enter your Azure resource endpoint, deployment name, API key, and compatible `api-version` query parameter (`GET /openai/models?api-version={api_version}`).
- **AWS Bedrock:** Enter your AWS Access Key ID, Secret Access Key, optional Session Token, AWS Region, and model ID (`GET /foundation-models`).

---

**Related pages:** [API Providers](Providers) · [Subscription & AI Tools](Subscription-Tools) · [Understanding the Data](Understanding-the-Data)
