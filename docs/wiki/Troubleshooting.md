<!-- Generated from docs/user-guide/troubleshooting.md by scripts/generate_wiki_docs.py; do not edit. -->
# Troubleshooting

Always check the **in-widget recovery screen** or **Settings → Diagnostics** before deleting configuration or reinstalling. Most issues stem from mixed install layers, locked KWallet, or missing provider Admin permissions.

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/settings-diagnostics.png" alt="Settings Diagnostics showing source status and Data trust catalog evidence" width="760"><br>
  <i>Start in Settings → Diagnostics to inspect versions, install layers, KWallet, database health, source readiness, and catalog status.</i>
</p>

## Quick jump

- [Installation & plugin version issues](#installation--plugin-version-issues)
- [KWallet & API provider errors](#kwallet--api-provider-errors)
- [Local tools, Antigravity, Codex & Browser Sync](#local-tools-antigravity-codex--browser-sync)
- [History, Coding Sessions, Budgets & Alerts](#history-coding-sessions-budgets--alerts)
- [Collecting logs & safe support reports](#collecting-logs--safe-support-reports)

---

## Installation & plugin version issues

### Widget is missing after installation
Log out and back in, or reload Plasma in the current session:

```bash
./scripts/reload_plasma.sh
```

Verify Plasma detects the applet package:

```bash
kpackagetool6 --type Plasma/Applet --show com.github.loofi.aiusagemonitor
```

### Widget shows an old version (mixed install layers)
A user-local plasmoid (`~/.local/share/plasma/plasmoids/`) shadows the system package in `/usr`. Check installed layers from a checkout:

```bash
./scripts/show_installed_versions.sh
./scripts/smoke_test_plasmoid.sh
```

If Diagnostics or `show_installed_versions.sh` confirms a stale user-local override, remove **only** the user-local copy and log out and back in:

```bash
kpackagetool6 --type Plasma/Applet --remove com.github.loofi.aiusagemonitor
```

### QML plugin cannot be loaded / Frontend and plugin versions differ

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/plugin-recovery.png" alt="Native plugin recovery screen displaying version mismatch and bootstrap support report" width="760"><br>
  <i>When the compiled native plugin is missing or mismatched, this recovery screen shows both detected versions and a safe bootstrap support report.</i>
</p>

The QML widget frontend and compiled native Qt plugin **must match exactly** (e.g., both `27.0.1`).

- **On Fedora (COPR):**
  ```bash
  sudo dnf reinstall plasma-ai-usage-monitor
  ```
- **On Arch Linux:** Rebuild and install from the matching release `PKGBUILD` (see [Installation](Installation#arch-linux-pkgbuild)).
- **Other distros / KDE Store users:** Follow the [guided source install](Installation#guided-source-install) so the compiled plugin matches the Store frontend version.
- **Always restart Plasma or log out and back in** after repairing — the QML engine caches a failed module import for the current session.

---

## KWallet & API provider errors

### KWallet does not open / cannot edit credentials
1. Open **System Settings → KDE Wallet** and confirm the wallet subsystem is enabled.
2. Unlock your default wallet.
3. Reopen AI Usage Monitor Settings and check **Diagnostics → Wallet & Secrets**.

> [!NOTE]
> By design, there is **no plaintext fallback** for API keys or webhook URLs.

### Provider returns HTTP 401 or 403
- Re-enter the API key, click **Apply**, then click **Verify**.
- Clear any **Custom base URL** and retry the default endpoint.
- Confirm the key belongs to the selected provider and has the required role:
  - **OpenAI** account usage/cost requires an **Admin API key** (standard project keys return `403`).
  - **Anthropic** organization usage/cost requires an **Admin API key** in the Admin key slot.
  - **LiteLLM** requires a key authorized for `GET /spend/logs`.
  - **Azure OpenAI / AWS Bedrock** require matching resource/region, deployment, API version, and IAM permissions.

### Provider is connected, but usage / spend shows Unknown
This is expected for **Connectivity only** providers (such as Gemini, Mistral, Groq, xAI, Ollama Cloud, Together, Cohere, Cerebras, Fireworks, Perplexity, Azure, Bedrock, Veo) whose read-only endpoints expose model discovery rather than account billing. Verify the provider's monitoring level in [Provider Capabilities](Provider-Capabilities).

---

## Local tools, Antigravity, Codex & Browser Sync

### Codex local quota says `Run codex login`
The local Codex quota endpoint rejected the saved credentials (`401`/`403`). The widget pauses automatic retries until credentials change:
1. Run `codex login` in a terminal and complete sign-in.
2. Click **Refresh** on the Codex CLI card.
*(Explicit Browser Sync can still act as a fallback if enabled.)*

### Antigravity quota is unavailable
- Ensure you are on a build supporting the Antigravity 2.x `resources/bin/language_server` layout (`v27.0.1` supports both 2.x and legacy extension layouts).
- Keep the **Antigravity desktop app running and signed in**, then click **Refresh quota** in **Settings → Sources**.
- Restart Antigravity after an Antigravity app update so its loopback daemon and bundled TLS certificate match.
- Confirm **Diagnostics** shows Antigravity as installed and sourced from **Antigravity local**.
- Remember: `gemini.google.com` web usage is separate and not part of the Antigravity card.

### Browser Sync Labs fails
- Sign in again inside the selected browser.
- Choose the exact browser profile instead of relying on auto-detection.
- Open the AI service once and close/reopen the browser so its cookie database is flushed to disk.
- Confirm **KWallet** or **libsecret** is available for Chromium-family cookie decryption.
- Check **Browser Sync readiness** in **Settings → Diagnostics**.
- Vendors occasionally change undocumented web endpoints; local activity tracking and automatic Codex local-auth continue unaffected.

### Local activity is waiting or reports incomplete watch
- Detected local tools establish a baseline first — pre-existing files do not count as new activity. Use the tool normally and wait for fresh activity.
- Out-of-thread filesystem watchers are capped at **4,000 entries per watched root**. An `incomplete-watch` source-health warning indicates either that cap was hit or a directory watch could not be installed (not proof of zero usage). Check directory permissions.

---

## History, Coding Sessions, Budgets & Alerts

### History is empty
- Confirm **Enable history** is toggled on in **Settings → History** and saved with **Apply**.
- Wait for an enabled source to complete a refresh with a **compatible numeric metric** (connectivity-only checks never create fake usage rows).
- Check retention period and DB size in **Settings → History**.

### Local coding sessions are empty or incomplete
- Session history is an **independent opt-in** in **Settings → History** (**Codex session data** / **Claude Code session data**) — enable and click **Apply**.
- In **History → Sessions**, choose the tool, pick **30 days**, and click **Clear filters**. Remember that typing in the project/model chooser narrows options without changing the active filter until you select an item.
- Check per-tool scan status and coverage in **Settings → History**. Click **Rescan local sessions** after fixing file permissions, or **Try again** on a query error.
- **Do not click Delete session history to troubleshoot a filter or query error** — deletion also wipes local project aliases. See [Coding Sessions & Projects](Coding-Sessions).

### Budget policy or runway forecast is unavailable
Open **Source Detail** or **Insights** and read the exact typed unavailable reason, sample count, and coverage:
- **Quota runway:** Needs ≥ 4 compatible samples spanning ≥ 15 min, newest sample ≤ 15 min old, and unchanged reset/limit/unit/window.
- **Budget pacing:** Needs minimum completed compatible UTC-day samples and coverage; check **Settings → Budget Control** for valid limit, ISO currency, period, time zone, value class, and catalog-supported scope, then **Apply**.
- Keep actual and estimated values separate, match the observed ISO currency, and note that provider resets must be authenticated, stable, and catalog-declared.
- Remember: **Unavailable does not mean zero or safe.**

### Guardrail or webhook notification did not arrive
- Check global alerts (**Settings → Alerts**), per-policy notification toggle (**Settings → Budget Control**), per-provider / per-tool switches, DND window, cooldown, and whether the policy is **snoozed** until reset.
- Unchanged risky states are intentionally deduplicated across refreshes and restarts; `risky → unavailable` and `unavailable → safe` never emit recovery notices.
- Inspect **Settings → Alerts → Recent budget delivery** (and **Recent direct delivery** for ordinary webhooks) for `accepted`, `retry-pending`, `suppressed`, or `action-required`. After 3 failed attempts or permanent URL/auth errors, repair the webhook destination.

### Configuration import did not apply / History maintenance failed
- Selecting a backup file in **Settings → Diagnostics** only prepares a staged draft — click **Apply** to commit (or **Discard pending import**). Invalid JSON, schema violations, or duplicate policy UUIDs keep saved values untouched.
- For export/pruning errors, verify write permissions on `~/.local/share/plasma-ai-usage-monitor/` and your chosen export directory. Avoid overlapping clicks while an export is running.
- For database rollback guidance (pre-migration `.v21-backup` / `.v27-backup`), see [Configuration & Architecture](Configuration-and-Architecture#database-migrations--rollback).

---

## Collecting logs & safe support reports

Follow live Plasma logs while reproducing an issue:

```bash
journalctl --user -f | grep -i -E 'plasma|aiusage|qml'
```

Gather version details (or click **Diagnostics → Copy version check**):

```bash
plasmashell --version
rpm -q plasma-ai-usage-monitor   # Fedora COPR
```

> [!TIP]
> When opening a [GitHub Issue](https://github.com/loofiboss-bit/plasma-ai-usage-monitor/issues), attach the output of **Settings → Diagnostics → Copy support report**. It is assembled natively in C++ from an allowlist and omits credentials, cookies, webhook URLs, endpoint hosts, account/project IDs, and KWallet values. Still review any manual log excerpts before posting publicly.

---

**Related pages:** [FAQ](FAQ) · [Installation](Installation) · [Privacy & Security](Privacy-and-Security)
