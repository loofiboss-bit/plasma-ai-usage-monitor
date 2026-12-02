<!-- Generated from docs/user-guide/getting-started.md by scripts/generate_wiki_docs.py; do not edit. -->
# First successful source

Use **Guided first success** to configure and verify one provider or detected local tool. The final screen tells you whether the result is provider-reported usage or spend, gateway data, a balance, a local estimate, or connectivity only.

## Add the widget

1. Right-click the panel or desktop.
2. Choose **Add Widgets**.
3. Search for **AI Usage Monitor**.
4. Add it to the panel or desktop.
5. Open the widget. The guided setup starts on a new installation.

If setup was skipped earlier, reopen the widget and choose **Resume setup**.
An active verification resumes with a new 30-second timeout. If no check is
still active, setup returns to configuration and asks you to verify again;
it does not leave an interrupted check waiting forever. Full controls remain
available in Settings.

## Complete Guided first success

1. Choose what you want to track first: a local coding tool, provider usage or spend, or a gateway or provider connection.
2. Search and choose one source. Sources that can return useful reporting data appear before connectivity-only checks, and each choice summarizes the kind of data it can report.
3. Review the monitoring level and expected result.
4. Enter only the required credential and endpoint fields. Provider credentials are saved in KWallet when you choose **Save and verify**.
5. Run the verification. Provider verification uses the scheduled read-only request and never sends inference. Local-tool verification checks the detected activity path.
6. Read the result quality before opening the dashboard.

Connectivity-only verification is a successful connection test, not proof of
token usage or spend. A detected local tool with no observed activity completes
setup as **Waiting for local activity** and is not counted as reporting an
estimate. Local activity becomes an estimate only after it is observed, unless
an authenticated source reports a live quota window. That result is labeled
**Actual provider-reported quota**, not a local activity estimate or billing
history.

## Add another source in Settings

Open **Settings → Sources**. Search or filter **AI tools** and **API services**, then select a source to open its detail pane. The pane shows what it reports, its required permission, enable control, credentials, and explicit verification or refresh actions.

Apply pending changes before choosing **Verify**. Cancelling Settings discards staged configuration and credential changes. Applying writes or removes staged KWallet values; a failed write stays available for another Apply attempt.

The global **Advanced settings** switch is in **Settings → General**. When it is on, provider- and tool-specific options appear in expandable sections beside the selected source. Leave it off for a first setup unless a source needs a custom endpoint.

## Read Overview

Overview starts with one **Daily focus**. It shows at most one concrete action
and keeps live quota, live reset, actual spend, local estimates, and fixed fees
as separate compact facts.

Sources follow in priority order: attention, provider-reported data, local
estimates or balances, connectivity-only checks, and unavailable sources. Open
a source row to inspect freshness, quota windows, typed metrics, provenance,
coverage, and compatible recent history. **Back** returns keyboard focus to the
source row you opened. Source Detail also links to that source's settings and
preselected History.

The header counts actual data, estimates, balances, connection checks, and sources that need attention separately. It does not count a connection check as reported usage. A tool-only setup is valid: synchronized tool quota and clearly labeled local estimates appear without requiring an API provider.

## Choose a panel display

Open **Settings → General → Compact display** and choose:

- **Attention** for the most urgent source
- **Lowest quota** for the smallest synchronized or provider-reported remaining quota
- **Next reset** for the nearest live reset
- **Actual spend** for provider-reported spend, separated by currency
- **Active sources** for sources with useful data
- **Icon only** for a severity badge without text

After upgrading from v14, **Provider count** maps to **Active sources**,
**Critical** maps to **Attention**, and **Cost** maps to **Actual spend**.
In automatic source scope, scroll on the applet or use **Next favorite** and
**Previous favorite** in its context menu. The tooltip identifies the active
favorite. If that favorite becomes unavailable to cycle, the panel returns to
automatic selection. Global critical warnings remain visible.

Legacy daily-cost and remaining-request modes remain readable only when a
compatible metric exists. Published plan limits and local configured caps never
drive **Lowest quota** or **Next reset**.

## Check Diagnostics

Open **Settings → Diagnostics** after the first setup. Confirm:

- the frontend and native-plugin versions match
- the frontend and plugin come from the expected install layers
- the history database is healthy or not created yet
- no enabled source unexpectedly needs recovery
- detected local tools waiting for first activity are reported as waiting, not as estimates
- KWallet and both catalogs are available

Diagnostics can copy the relevant repair command, version check, capability report, or redacted support report. Use the source-readiness action to select a provider that needs repair.

## Add safeguards later

After the first source works:

- set provider budgets only for compatible USD spend data
- enable notifications with a cooldown
- turn on history if you want trends
- enable exports, Prometheus, or webhooks only if you use them
