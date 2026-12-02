<!-- Generated from docs/user-guide/getting-started.md by scripts/generate_wiki_docs.py; do not edit. -->
# Getting Started

Use **Guided first success** to configure and verify one provider or detected local tool before expanding to budgets, alerts, or integrations. The final step explicitly tells you whether your source provides actual usage/spend, gateway data, an account balance, a local estimate, or connectivity only.

## 1. Add the widget to Plasma

1. Right-click your Plasma panel or desktop and choose **Add Widgets**.
2. Search for **AI Usage Monitor**.
3. Drag or click to add it to your panel or desktop.
4. Click the widget icon to open the popup. **Guided first success** starts automatically on a new installation.

> [!TIP]
> If you skipped onboarding earlier, reopen the widget and click **Resume setup**. An active verification resumes with a fresh 30-second timeout; if no check is active, setup returns cleanly to configuration so an interrupted check never hangs indefinitely.

## 2. Complete Guided first success

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/guided-first-success.png" alt="Guided first success source selection step" width="760"><br>
  <i>Step 2 of 5 in Guided first success — sources are ranked so reporting sources and detected local tools appear ahead of connectivity-only checks.</i>
</p>

1. **Pick your starting goal:** Choose a local coding tool, provider usage/spend, or a gateway/provider connection.
2. **Search and select one source:** Detected local tools and usage/spend providers appear first, with a plain-language summary of what each source can prove.
3. **Review the monitoring level:** Confirm what data the source reports and what permission is required (for example, an Admin API key for OpenAI or Anthropic organization reporting).
4. **Enter only required fields:** Provider credentials are stored securely in **KWallet** when you choose **Save and verify**.
5. **Run read-only verification:** Provider checks use the scheduled read-only endpoint and **never** run inference. Local-tool verification checks the detected tool state path.
6. **Inspect the result quality** before opening the dashboard:
   - **Actual provider-reported quota / usage / spend:** Confirmed live reporting from the provider or authenticated tool.
   - **Waiting for local activity:** Detected local tool with no activity observed yet — not counted as an estimate until activity occurs.
   - **Connectivity only:** Confirms credentials or endpoint reachability, not token usage or spend.

## 3. Read the Overview dashboard

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/overview-popup.png" alt="Overview popup showing Daily focus and categorized sources" width="520"><br>
  <i>Overview in a narrow Plasma popup: Daily focus at the top, quick filter pills, and sources separated into AI tools and API services.</i>
</p>

Overview is organized so urgent actions appear first without mixing incompatible numbers:

1. **Daily focus:** Shows the single most important status or action, keeping live quota, next reset, actual spend, local estimates, and fixed fees as separate facts.
2. **Search & quick filters:** Search by source name, ID, quality, or next action, or toggle **All**, **Favorites**, and **Needs attention**. Filters narrow the visible list while global warning counts stay truthful across all enabled sources.
3. **Priority-ordered source rows:** Attention items first, followed by provider-reported data, local estimates/balances, connectivity-only checks, and unavailable sources.
4. **Source Detail drill-down:** Click any source row to inspect freshness, quota windows, typed metrics, provenance, coverage, and compatible recent history. Press **Back** or `Escape` to return keyboard focus to the exact row you opened.

> [!NOTE]
> A **tool-only setup** (without any API keys) is a complete, first-class daily monitor. Live synchronized tool quotas and clearly labeled local estimates work out of the box.

## 4. Add more sources in Settings

Open **Settings → Sources** to manage all 7 AI tools and 18 API services from one unified, searchable master-detail screen:

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/provider-settings.png" alt="Settings Sources view with unified AI tools and API services list" width="760"><br>
  <i>Settings → Sources lists AI tools and API services together with search, filters, and a single focused detail pane.</i>
</p>

> [!IMPORTANT]
> **Staged editing:** Configuration and credential edits are staged until you click **Apply**. **Verify** stays disabled while changes are pending. Clicking **Cancel** discards all staged edits without touching saved settings or KWallet. If a KWallet write fails, staged credentials stay available for another Apply attempt.

To expose provider-specific scheduling or custom endpoint overrides, enable **Advanced settings** under **Settings → General**. Leave it off during initial setup unless you use a proxy or custom gateway.

## 5. Customize your Plasma panel display

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/panel-lowest-quota-strip.png" alt="Plasma 6 panel displaying 28% Codex CLI in Lowest live quota mode" width="820"><br>
  <i>Plasma 6 panel in <b>Lowest live quota</b> mode. Scroll on the widget to cycle favorites.</i>
</p>

Open **Settings → General → Panel Display** to choose what sits next to the icon in your Plasma panel:

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/settings-general.png" alt="Settings General showing default refresh interval and Panel Display options" width="760"><br>
  <i>Settings → General controls default refresh interval, panel display mode, panel source scope, and advanced scheduling.</i>
</p>

| Panel mode | Displays |
| --- | --- |
| **Icon only** | Branded icon with compact severity indicator badge (`!` for warning/critical) |
| **Highest-priority source** | Most urgent source needing attention (legacy *Critical* maps here) |
| **Lowest live quota** | Smallest remaining percentage among authenticated/synchronized quota windows |
| **Next live reset** | Earliest upcoming reset countdown across live quota windows |
| **Actual provider spend** | Provider-reported spend, keeping currencies separate (legacy *Cost* maps here) |
| **Active sources** | Count of sources returning useful data (legacy *Provider count* maps here) |
| **Local tokens today** | Today's locally reported coding-session tokens (respects per-tool session opt-ins) |
| **Local sessions today** | Today's count of active local coding sessions |

Choose **Panel sources** scope: **Automatic (favorites, otherwise all)**, **All sources**, or **One source**. Star sources in Overview or Source Detail to share favorites with the panel — use the **mouse wheel** or **Next favorite / Previous favorite** in the widget context menu to cycle favorites by stable source ID. See [Panel & Navigation](Panel-and-Navigation) for full details and keyboard shortcuts.

> [!NOTE]
> Published plan limits and locally configured activity caps **never** drive **Lowest live quota** or **Next live reset** in the panel.

## 6. Run a quick Diagnostics check

After verifying your first source, open **Settings → Diagnostics** and confirm:

- Frontend and native-plugin versions match (`27.0.1`)
- Install layers match your chosen installation method (no stale user-local override)
- History database is healthy (or not yet created)
- KWallet and both catalogs (provider & subscription) are available
- No enabled source unexpectedly needs recovery

## 7. Add safeguards when ready

Once your first source reports cleanly, add optional layers one at a time:

1. **Local session tracking:** Enable Codex or Claude Code session history in **Settings → History** → [Coding Sessions & Projects](Coding-Sessions)
2. **Budgets & pacing:** Add typed spend policies for compatible USD/ISO-currency sources → [Budget Control & Runway](Runway-Guardrails)
3. **Alerts & webhooks:** Tune thresholds, per-tool toggles, cooldowns, Do Not Disturb, and Slack/Discord → [History, Insights & Integrations](History-and-Integrations#alerts-slack--discord-webhooks)
4. **Telemetry & exports:** Enable scheduled JSON/CSV exports or the loopback Prometheus endpoint → [History, Insights & Integrations](History-and-Integrations#prometheus--grafana)

---

**Next step:** [Understanding the Data](Understanding-the-Data) · [API Providers](Providers) · [Subscription & AI Tools](Subscription-Tools)
