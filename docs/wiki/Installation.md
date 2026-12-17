<!-- Generated from docs/user-guide/installation.md by scripts/generate_wiki_docs.py; do not edit. -->
# Installation

AI Usage Monitor requires **two matching components**:

1. The **KDE Plasma 6 QML widget** (`com.github.loofi.aiusagemonitor`)
2. The **compiled native C++/Qt 6 plugin** (`libaiusagemonitorplugin.so`)

The Fedora COPR package, Arch Linux `PKGBUILD`, and source build install **both** parts together. The KDE Store `.plasmoid` package contains the **frontend only**.

> [!WARNING]
> **KDE Plasma 6 is required.** Plasma 5 and the legacy Flatpak scaffold are not supported because the native QML plugin is not packaged there.

## Choose an installation route

| System | Recommended Route | Included | Notes |
| --- | --- | --- | --- |
| **Fedora 44 / 45** (KDE Plasma 6) | [Fedora COPR](#fedora-copr-recommended-on-fedora) | Widget + native plugin | Easiest route; automatic updates via `dnf` |
| **Arch Linux & derivatives** | [Arch Linux PKGBUILD](#arch-linux-pkgbuild) | Widget + native plugin | Official SHA-256 verified release recipe |
| **Other Plasma 6 Linux distros** | [Guided source install](#guided-source-install) | Widget + native plugin | Builds & installs both parts to `/usr` |
| **KDE Store / Get New Widgets** | [KDE Store package](#kde-store-package) | Widget **only** | Requires matching native plugin installed first |

> [!TIP]
> You do **not** need an API key to install or use the widget. Local Codex/Claude Code session history and supported local AI tools work completely standalone.

---

## Fedora COPR (recommended on Fedora)

Check [available Fedora builds](https://copr.fedorainfracloud.org/coprs/loofitheboss/plasma-ai-usage-monitor/) for your release. Fedora 44 and Fedora 45 are supported release targets (Fedora 43 may also be built on COPR).

### Install

```bash
sudo dnf copr enable loofitheboss/plasma-ai-usage-monitor
sudo dnf install plasma-ai-usage-monitor
```

Log out and back in after the first install so Plasma loads the newly installed native Qt plugin. Then:

1. Right-click the Plasma panel or desktop and choose **Add Widgets**.
2. Search for **AI Usage Monitor** and add it.
3. Click the widget to open **Guided first success** — see [Getting Started](Getting-Started).

### Update

```bash
sudo dnf upgrade --refresh plasma-ai-usage-monitor
```

Log out and back in after updating so Plasma loads the new native plugin binary. Confirm matching frontend and native-plugin versions in **Settings → Diagnostics** or with:

```bash
rpm -q plasma-ai-usage-monitor
```

> [!NOTE]
> Upgrading from `v24.x`, `v25.x`, `v26.x`, or `v27.0.0` to `v27.0.1` preserves all settings, KWallet secrets, SQLite v9 history, local project aliases, and independent session opt-ins. No manual migration or reimport is needed.

### Uninstall

```bash
sudo dnf remove plasma-ai-usage-monitor
sudo dnf copr remove loofitheboss/plasma-ai-usage-monitor
```

Removing the package leaves your KWallet entries, Plasma configuration, and local SQLite history intact. See [Privacy & Security](Privacy-and-Security#removing-local-data) to wipe local data.

---

## Arch Linux PKGBUILD

Arch Linux and Plasma 6 derivative users can build and install both the widget and compiled native plugin from the official release [`PKGBUILD`](https://github.com/loofiboss-bit/plasma-ai-usage-monitor/releases/download/v27.0.1/PKGBUILD), which verifies the `v27.0.1` source archive checksum before building.

Run as a regular user with Arch's `base-devel` group installed:

```bash
mkdir -p plasma-ai-usage-monitor-build
cd plasma-ai-usage-monitor-build
curl -fLO https://github.com/loofiboss-bit/plasma-ai-usage-monitor/releases/download/v27.0.1/PKGBUILD
makepkg -si
```

Log out and back in after installing or updating so Plasma loads the compiled plugin.

---

## Guided source install

Use this route on any supported KDE Plasma 6 distribution (Debian, Ubuntu/Kubuntu, openSUSE, NixOS-adjacent setups, etc.) when not using COPR or the Arch `PKGBUILD`:

```bash
git clone --branch v27.0.1 --depth 1 https://github.com/loofiboss-bit/plasma-ai-usage-monitor.git
cd plasma-ai-usage-monitor
./scripts/install_bootstrap.sh --method source
```

Using `--branch v27.0.1` selects the verified release tag rather than an in-progress development branch. The bootstrap script checks dependencies, builds both components, asks before installing system-wide to `/usr` with `sudo`, and offers to reload Plasma.

On Fedora, the bootstrap script can also install missing build dependencies automatically:

```bash
./scripts/install_bootstrap.sh --method source --install-missing
```

### Build requirements

| Category | Required packages / components |
| --- | --- |
| Toolchain | CMake, C++20 compiler (`g++` or `clang++`), Extra CMake Modules (ECM) |
| Qt 6 | Qt 6 Core, Quick, Network, Sql (`QSQLITE` driver), Widgets |
| KDE Frameworks 6 | Plasma 6 development files (`libplasma`), KWallet, KI18n, KNotifications, KCMUtils |
| Libraries | OpenSSL, Protobuf compiler & development files |

---

## Manual source build

From a `v27.0.1` checkout, after installing your distribution's development headers:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build --parallel
sudo cmake --install build
```

Then reload Plasma or log out and back in:

```bash
./scripts/reload_plasma.sh
```

---

## KDE Store package

The [KDE Store listing](https://store.kde.org/p/2353976) is also accessible via Plasma's **Get New Widgets** dialog.

> [!IMPORTANT]
> - **Fedora COPR users do NOT need the KDE Store download.** Installing the Store package on top of COPR creates a user-local override that can shadow system updates.
> - **All other users** must install the matching `27.0.1` compiled native plugin first (via source build or `PKGBUILD`), then keep both versions in sync.

### Native plugin recovery screen

If the compiled plugin is missing or its version does not match the QML frontend, the widget opens a dedicated recovery screen instead of a blank or broken popup:

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/plugin-recovery.png" alt="Native plugin recovery screen showing version mismatch and redacted bootstrap support report" width="760"><br>
  <i>In-widget recovery screen displaying detected frontend vs. native plugin versions, source-install guidance, and a redacted bootstrap support report.</i>
</p>

After installing or updating the matching plugin, **restart Plasma or log out and back in** — the QML engine caches a failed module import for the lifetime of the running `plasmashell` session.

---

## Verify installation & check for mixed versions

A stale user-local plasmoid (`~/.local/share/plasma/plasmoids/com.github.loofi.aiusagemonitor`) takes precedence over the system-wide package in `/usr`. If the panel still shows an older version or fails to load after upgrading, run from a checkout:

```bash
./scripts/show_installed_versions.sh
./scripts/smoke_test_plasmoid.sh
```

Or open **Settings → Diagnostics** to inspect your install layers, loaded plugin path, source readiness, and catalog status directly in the UI:

<p align="center">
  <img src="https://raw.githubusercontent.com/wiki/loofiboss-bit/plasma-ai-usage-monitor/images/settings-diagnostics.png" alt="Settings Diagnostics tab showing source status and data trust evidence" width="760"><br>
  <i>Settings → Diagnostics inspects install layers, version alignment, KWallet, database health, and catalog evidence.</i>
</p>

If a stale user-local copy is shadowing the system package, remove only the user-local override and log out and back in:

```bash
kpackagetool6 --type Plasma/Applet --remove com.github.loofi.aiusagemonitor
```

---

**Next step:** [Getting Started](Getting-Started) · or jump directly to [Coding Sessions & Projects](Coding-Sessions#try-it-with-one-tool) if you only want local Codex / Claude Code token history · [Troubleshooting](Troubleshooting)
