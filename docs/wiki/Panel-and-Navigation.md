<!-- Generated from docs/user-guide/panel-and-navigation.md by scripts/generate_wiki_docs.py; do not edit. -->
# Panel & Navigation

AI Usage Monitor is built to behave like a native KDE Plasma 6 control center — fast keyboard navigation, zero popup open delay (`v27.0.0+`), persistent favorites across panel and popup, and direct click-through from desktop notifications.

---

## Compact Plasma 6 panel

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/panel-lowest-quota-strip.png" alt="KDE Plasma 6 taskbar showing AI Usage Monitor compact widget displaying 28% Codex CLI" width="880"><br>
  <i>Compact Plasma 6 panel in <b>Lowest live quota</b> mode. Supports both horizontal and vertical panels cleanly.</i>
</p>

Configure the panel widget under **Settings → General → Panel Display**:

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/settings-general.png" alt="Settings General Panel Display options" width="760"><br>
  <i>Settings → General: choose any of the 8 display modes and configure which sources feed the panel.</i>
</p>

### Panel display modes (8 modes)

| Display Mode | What It Shows in the Panel | Notes |
| --- | --- | --- |
| **Icon only** | Branded widget icon + severity badge dot (`!` for warning/critical) | Minimal taskbar footprint |
| **Highest-priority source** | Most urgent source needing attention *(maps legacy "Critical")* | Ideal for incident-first workflows |
| **Lowest live quota** | Smallest remaining percentage across live synchronized quota windows | Never driven by static published caps |
| **Next live reset** | Nearest upcoming reset countdown across live quota windows | Ticks on a shared clock with zero extra API calls |
| **Actual provider spend** | Provider-reported spend *(maps legacy "Cost")* | Currencies stay strictly separate |
| **Active sources** | Count of sources with useful data *(maps legacy "Provider count")* | Connectivity-only checks are not counted as usage |
| **Local tokens today** | Today's locally recorded coding-session tokens | Respects Codex & Claude Code opt-ins in History |
| **Local sessions today** | Today's count of active local coding sessions | Respects Codex & Claude Code opt-ins in History |

> [!NOTE]
> Even in compact text modes, **global critical warnings remain visible** with a clear severity indicator so an issue on a non-selected source is never silently hidden.

---

## Favorites & panel source scope

Star any source in **Overview** or **Source Detail** to mark it as a favorite. Favorites are shared seamlessly between the popup and panel:

1. **Panel sources scope** (**Settings → General → Panel sources**):
   - **Automatic (favorites, otherwise all):** Displays your starred favorites when configured, or falls back to all enabled sources if none are starred.
   - **All sources:** Aggregates across every enabled source regardless of favorites.
   - **One source:** Pins the panel to a single chosen provider or AI tool. (If disabled or lacking usable data, it remains explicitly unavailable rather than silently switching.)
2. **Cycling favorites (`v27.0.0+`):**
   - **Mouse wheel:** Scroll up or down directly over the panel widget in *Automatic* scope to step through your favorite sources.
   - **Context menu:** Right-click the panel widget and choose **Next favorite** or **Previous favorite** (keyboard-accessible).
   - **Stable identity:** The active favorite is remembered by stable **source ID** (surviving source list re-ordering) and clearly named in the panel tooltip. If the pinned favorite becomes unavailable to cycle, the panel cleanly returns to automatic selection.

---

## Keyboard shortcuts & accessibility

| Context | Shortcut / Input | Action |
| --- | --- | --- |
| **Popup (anywhere)** | `Alt+1` | Switch to **Overview** |
| **Popup (anywhere)** | `Alt+2` | Switch to **History** |
| **Popup (anywhere)** | `Alt+3` | Switch to **Insights** |
| **Source Detail** | `Escape` | Close Source Detail and restore keyboard focus to the exact source row |
| **Panel widget** | `Space` or `Enter` | Open / toggle the popup |
| **Panel widget** | `Mouse wheel` | Cycle favorite sources (*Automatic* scope) |
| **Source / Policy lists** | `Up` / `Down` arrows | Move selection through Sources or Budget Control policies |

- **Preserved navigation context:** Navigating from Overview → Source Detail → History (or Insights → History) and pressing **Back** restores your previous tab, search text, active filters, page number, scroll offset, and keyboard focus.
- **Responsive narrow layouts:** Quick filter pills (**All**, **Favorites**, **Needs attention**) wrap gracefully inside narrow popups, and Source Detail quota strips adapt cleanly without horizontal overflow.

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/overview-popup.png" alt="Overview popup showing quick filter pills and favorite stars" width="520"><br>
  <i>Overview quick filters (All, Favorites, Needs attention) and per-row favorite stars in a narrow Plasma popup.</i>
</p>

---

## Actionable desktop notifications

KDE notifications generated by AI Usage Monitor include direct deep-link actions (`v27.0.0+`):

- **Source, quota-runway, stale & quota-reset alerts:** Clicking the notification action opens the widget directly to that **exact source's Source Detail** view.
- **Budget policy alerts:** Clicking the notification opens **Settings → Budget Control** with the specific **budget policy pre-selected**.
- **Quota reset confirmation:** *Quota Reset Ready* (`quotaReset`) notices confirm resets against fresh per-window observations (including both relative countdowns and local clock times) and survive temporary DND/cooldown suppression without duplicating.
- **Unavailable-source banners:** If a notification points to a source that was later disabled or removed, Overview displays a dismissible notice instead of failing silently.

---

**Next step:** [Budget Control & Runway](Runway-Guardrails) · [History, Insights & Integrations](History-and-Integrations) · [Visual Gallery](Gallery)
