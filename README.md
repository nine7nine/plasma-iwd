# plasma-iwd

A native **Plasma 6** system-tray widget for [iwd (iNet Wireless Daemon)](https://iwd.wiki.kernel.org/).
It is a from-scratch, Qt/QML re-implementation of what [iwgtk](https://github.com/J-Lentz/iwgtk)
does — feature-for-feature — but built as a proper Plasma applet with a C++/QtDBus
backend, and engineered to avoid the crash/leak classes that affect the GTK original.

![widget](screenshot/placeholder.png)

## Features

Everything iwgtk offers, surfaced through a themed Plasma popup:

- **Station mode** — scan, view available networks with live signal strength, connect / disconnect.
- **Authentication agent** — passphrase, WPA-Enterprise (username + password), username-known
  password, and private-key passphrase prompts, shown inline in the popup.
- **Known networks** — list, forget, toggle auto-connect, and see the last-connected time.
- **Hidden networks** — connect by typing the SSID.
- **Hotspot / AP mode** — switch the adapter to access-point mode and start/stop a hotspot.
- **Interface & adapter control** — power the device or the whole adapter on/off, switch mode.
- **Diagnostics** — dump `StationDiagnostic` / `AccessPointDiagnostic` key/value data.
- **Live tray icon** — signal-strength icon driven by iwd's `SignalLevelAgent`, with tooltip,
  plus AP/disabled/hardware-disabled states.
- Multi-device aware; reacts to adapters/devices appearing and disappearing at runtime.

## How it improves on iwgtk

iwgtk reads D-Bus properties straight from per-proxy caches and dereferences the result
with no NULL check, and tracks a single pending agent invocation that can be answered
twice. This codebase removes those failure modes by construction:

| iwgtk issue | here |
| --- | --- |
| Unchecked `g_dbus_proxy_get_cached_property()` → NULL deref crashes | All properties flow through one `ObjectManager` cache; reads return a safe (possibly invalid) `QVariant`, never a dangling pointer. |
| Auth-agent invocation answered twice (submit + window-close) → crash | Each request has a unique id; the reply is sent exactly once and removed atomically. A late submit or duplicate cancel is a no-op. |
| Object-path (`'o'`) properties mishandled | Object paths are normalised to strings at cache-ingest, so every consumer reads them uniformly. |
| Manual GTK widget ref-counting / coupling bookkeeping | Qt parent-ownership + `QAbstractListModel`s; the device/station/AP tree is rebuilt from `InterfacesAdded`/`InterfacesRemoved`. |

The backend is verified clean under AddressSanitizer + UBSan (see below): no
use-after-free, no buffer overflow, no UB, and no leaks attributable to this code.

## Architecture

```
package/                         Plasma applet (QML)
  contents/ui/main.qml             root PlasmoidItem, tray icon + tooltip + agent routing
  contents/ui/CompactRepresentation.qml   panel icon
  contents/ui/FullRepresentation.qml      popup: header, network list, footer nav
  contents/ui/*View.qml / *Panel.qml      networks / known / hotspot / details / credentials
plugin/                          C++ backend, exposed to QML as io.github.iwd.backend
  objectmanager.*                  cached org.freedesktop.DBus.ObjectManager view (the robustness layer)
  iwdmanager.*                     top-level controller: devices, known networks, agents
  iwddevice / iwdstation / iwdaccesspoint   typed wrappers over iwd interfaces
  networkmodel / knownnetworkmodel  QAbstractListModels for the lists
  agent.*                          net.connman.iwd.Agent (credential prompts)
  signallevelagent.*               net.connman.iwd.SignalLevelAgent (live tray signal)
```

The QML imports the backend as a C++ QML module; the manager owns one `ObjectManager`
talking to iwd on the **system** bus and registers the auth + signal-level agents.

## Requirements

- iwd ≥ 1.29, running, with your user in the `netdev` (or `wheel`) group
- iwd must be the **only** controller of the interface — see
  [Running without NetworkManager](#running-without-networkmanager)
- Plasma 6, KDE Frameworks 6, Qt 6 (Core, DBus, Qml, Quick)
- Build: CMake ≥ 3.16, extra-cmake-modules, `KF6::I18n`, libplasma

## Running without NetworkManager

If NetworkManager runs with `wifi.backend=iwd` and manages the same device, it reacts
to every network switch made from this widget with its own Disconnect/Connect in the
middle of the handshake. On some drivers (seen with iwlwifi) iwd then logs
`connect-failed, status: 1` and *"Unexpected connection related event -- is another
supplicant running?"* and stays stuck until `systemctl restart iwd`. The widget shows a
warning when it detects this setup.

Let iwd handle addressing itself instead. In `/etc/iwd/main.conf` (use
`NameResolvingService=systemd` instead if you run systemd-resolved):

```ini
[General]
EnableNetworkConfiguration=true

[Network]
NameResolvingService=resolvconf
```

Then stop NetworkManager (or mark the interface unmanaged in it) and restart iwd:

```sh
sudo systemctl disable --now NetworkManager NetworkManager-wait-online NetworkManager-dispatcher
sudo systemctl restart iwd
sudo resolvconf -u   # openresolv only: take over the resolv.conf NetworkManager left behind
```

Without that last step openresolv refuses to touch `/etc/resolv.conf`
("signature mismatch") and DNS stays frozen at NetworkManager's last values. Networks
whose passwords only NetworkManager knew need to be entered once in the widget.

## Build & install

```sh
cmake -B build -DCMAKE_INSTALL_PREFIX=~/.local
cmake --build build
cmake --install build
```

Installing to `~/.local` requires `~/.local/lib/qml` to be on the QML import path and
`~/.local/share` on `XDG_DATA_DIRS` (or install to `/usr`). Then add the widget from
*Add Widgets…* in Plasma, or test it standalone:

```sh
QML_IMPORT_PATH=~/.local/lib/qml XDG_DATA_DIRS=~/.local/share:$XDG_DATA_DIRS \
  plasmawindowed io.github.iwd
```

## Sanitizers

A sanitized build of the backend is available for leak / use-after-free auditing:

```sh
cmake -B build-asan -DENABLE_ASAN=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-asan
cmake --install build-asan --prefix /tmp/iwd-asan
```

Since the QML host binary isn't sanitized, preload the ASan runtime when exercising it:

```sh
LD_PRELOAD=$(gcc -print-file-name=libasan.so) \
ASAN_OPTIONS=detect_leaks=1:verify_asan_link_order=0 \
QT_QPA_PLATFORM=offscreen \
  qml6 -I /tmp/iwd-asan/lib/qml test/harness.qml
```

The only leaks reported trace to fontconfig / the QML engine host, never to this codebase.

## License

GPL-3.0-or-later. iwgtk is © 2020–2025 Jesse Lentz and contributors; this is an
independent re-implementation of its feature set for Plasma.
