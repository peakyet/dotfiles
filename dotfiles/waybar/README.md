# Waybar

Two bars for niri in the light Pixel Shelf style. `install.sh` links this whole
directory to `~/.config/waybar` and builds the custom CFFI modules.

The top bar uses one pale strip inset from the screen edges. The Google menu,
workspace pips, and Pomodoro sit on the left; the active window title stays
centred. On the right, the system tray and music sit beside a soft status
capsule that includes the Shanghai clock. The Dock uses an opaque, rounded
shelf with a pale blue tile and a blue indicator on the focused app.

The status group keeps Bluetooth, network, volume, battery, and system stats.
The separate keyboard-state and idle/lock
indicators are omitted to reduce clutter. To hide only Fcitx's keyboard tray
icon, `autostart/org.fcitx.Fcitx5.desktop` starts it with
`fcitx5 --disable=notificationitem`; input methods and the candidate UI remain
enabled, as do other apps' tray icons. This overrides the system XDG autostart
entry, so niri does not start a second Fcitx instance. `install.sh` links this
entry individually without replacing other apps' autostart files.
Lock remains in the Apple menu and on `Super+Alt+L`; display brightness stays
on the brightness keys, and deliberately has no bar indicator: the module's
periodic `actual_brightness` reader deadlocks NVIDIA's suspend path on this
machine. Music shows only playback state and artist, without
shuffle/repeat/consume/single-mode flags.

## Layout

```text
waybar/
├── config                       # Both bars, module order, actions and paths
├── style.css                    # Layout, typography and state styling
├── build.sh                     # Build the CFFI modules and popup helpers
├── bluetooth.cpp                # Standalone GTK Bluetooth popup
├── control-center.cpp           # Standalone GTK System Status popup
├── pi-roam.cpp                  # On-demand GTK server controls
├── pi-roam-watch.cpp            # Lightweight Waybar status stream
├── pi-roam-monitor.hpp          # Shared socket, process and switch monitoring
├── status-panel.hpp             # Shared GTK popup layout and dismissal
├── wifi.cpp                     # Standalone GTK Wi-Fi popup
├── README.md
├── modules/
│   ├── grouped-taskbar.cpp       # Grouped Dock with Aqua Lens hover sizing
│   ├── pi-roam.cpp              # Status badge and panel anchor
│   ├── pomodoro.cpp             # Persistent click-controlled focus/break timer
│   └── workspace-pips.cpp       # Workspace size and opacity falloff
├── scripts/
│   ├── trello.py                # Shanghai clock and cached Trello Doing cards
│   └── control-center.sh        # On-demand system stats
├── themes/
│   ├── quick-panel.css          # Shared Material cards, controls and typography
│   ├── macos-light.css          # Active palette, imported by style.css
│   └── {frappe,latte,macchiato,mocha}.css  # Saved Catppuccin palettes
├── menus/
│   └── apple-menu.xml           # Apple menu structure; actions are in config
├── legacy/
│   └── waybar-default/          # Unmodified stock config and stylesheet
└── build/                      # Generated libraries and helpers, ignored by Git
    ├── bluetooth
    ├── control-center
    ├── pi-roam
    ├── pi-roam-watch
    ├── grouped-taskbar.so
    ├── pi-roam.so
    ├── pomodoro.so
    ├── workspace-pips.so
    └── wifi
```

Edit `config` to change module order or actions, `style.css` for styling, and
`themes/macos-light.css` for colours. The saved Catppuccin palettes use different
colour names; changing the import alone does not replace the active macOS theme.
The stock files in `legacy/` are references and are not loaded by the active bars.

Fonts: Cantarell for text, FontAwesome and Maple Mono NF CN for icons.

## Volume

The top bar groups the WirePlumber speaker icon with a compact
horizontal `pulseaudio/slider`. Both follow the default PipeWire output through
WirePlumber and PipeWire's PulseAudio compatibility service. The blue fill shows
the volume from 0–100%; click or drag the bar to adjust it. Hover over the icon
for the exact percentage. The muted icon indicates mute while retaining the saved
volume. Click the icon to open `pwvucontrol`, or scroll over it to adjust volume.
The track is styled in `#pulseaudio-slider` in `style.css`.

## Wi-Fi

Left-click the network icon for a Wi-Fi-only popup with the current network,
nearby networks, and a Rescan button. **Disconnect** drops the current connection
without forgetting it or switching off Wi-Fi; choose a network to reconnect that
adapter. **Turn off** switches off Wi-Fi on this computer, and **Turn on** restores
it from the same popup. Click outside to dismiss it. Right-click requests a scan
without opening the popup. Hover still shows the connection
stats. The standalone C++ helper uses GTK 3, gtk-layer-shell, and NetworkManager
via libnm. It can join open and personal WPA networks directly; enterprise Wi-Fi
needs an existing NetworkManager profile. The popup shares the bar's palette through
`themes/wifi.css`.

## Bluetooth

Left-click the Bluetooth icon to open the Bluetooth popup. Click outside it
on the same screen to dismiss it without activating the bar or app underneath.
Use **Scan** to discover nearby devices for up to 20 seconds. The popup lists
connected devices, paired devices and nearby unpaired devices separately.
Use **Disconnect**, **Connect** or **Pair** on the corresponding row. If BlueZ
asks for confirmation or a PIN during pairing, respond in the popup; closing
it cancels an in-progress pairing. After pairing, use **Connect** if needed.

The helper uses BlueZ's system D-Bus API via GIO. Opening the popup never
changes power or starts discovery. Use **Turn on** or **Turn off** explicitly;
the helper can reuse Arch's TLP `bluetooth` command to clear a soft radio block.

## Build and Reload

Arch build dependencies: `base-devel`, `gtk3`, `gtk-layer-shell`, `jsoncpp`,
and `libnm`. `build.sh` works from any working directory and replaces each
build output only after its compilation succeeds.

After editing CFFI sources or moving module files, rebuild and restart Waybar:

```sh
sh ~/dotfiles/dotfiles/waybar/build.sh
systemctl --user restart waybar.service
```

If only a popup helper changed, the next time you open the popup it uses the
rebuilt helper without restarting Waybar.

A reload may retain an old shared library. For config-only changes, reload with:

```sh
systemctl --user kill --signal=SIGUSR2 --kill-whom=main waybar.service
```

`module_path` is relative to `$HOME`, the working directory of the user service.
When launching Waybar manually, run it from `$HOME` too. The existing directory
symlink exposes all subfolders; no extra symlinks are needed.

## Grouped Dock

`modules/grouped-taskbar.cpp` shows one icon per app per workspace. Icons come
from desktop entries and the current icon theme. A badge shows the window count
when an app has more than one window on that workspace.

Icons sit in workspace order, matching the workspace band on the top bar. Inside
one workspace they follow the layout itself: left to right across the tile
columns, top to bottom down a single column, and floating windows after the tiled
ones. An icon takes the place of its leftmost, topmost window. Windows of one app
stack under a single icon only while they share a workspace, so an app open on two
workspaces gets an icon in each of them, and the badge never counts windows from
another workspace. Hovering a grouped icon names the workspace, because two icons
of one app differ only by it. The dock reorders itself whenever a window opens,
closes, changes workspace, or moves in the layout — positions arrive on niri's
separate `WindowLayoutsChanged` event — and windows niri has not laid out yet sort
last. The window-title menu lists the app's windows on that workspace in layout
order.

A thin vertical hairline marks each workspace boundary, so the dock reads as
groups even when no workspace is named. It sits only between icons of different
workspaces, is shorter than the icons, and disappears with the last window of a
workspace. Colour and size are in `#taskbar .dock-separator` in `style.css`.

- Left-click a single-window app to focus it immediately.
- Left-click a grouped app to open a window-title menu, then select a window.
- The menu closes after selection, on Escape, or an outside click.
- Hover does not expand the group. Middle/right click does not close windows.

The Dock contains running apps only. Icons rest at 32px. The icon
under the pointer grows to 42px and rises above the shelf; its immediate
visible neighbours grow to 35px, even across a workspace divider. The shelf
is inset within the layer so resting icons are centered without losing the
space needed for the lift. The buttons and window-count badges stay put
within the 64px bar. A dot shows a running app; a pale tile and a longer blue
mark show the focused app independently of hover. Icons settle while the window
picker is open. When GTK animations are disabled the lens switches sizes
immediately.
The bottom-anchored bar's negative `margin-top` trims its automatic exclusive
zone by 8px, bringing windows closer without moving the tray or changing niri's
general window spacing.

The module follows niri's event stream, so opening, closing, renaming, and
focusing windows updates the dock without polling.

The focus regression check replays tray-open and ordinary focus events against
the GTK widgets and checks that hover leaves focus and button dimensions alone.
Run it from the repository root in a graphical session:

```sh
c++ -std=c++17 -Wall -Wextra dotfiles/waybar/tests/test_grouped_taskbar.cpp \
    -o /tmp/test-grouped-taskbar \
    $(pkg-config --cflags --libs gtk+-3.0 gtk-layer-shell-0 gio-unix-2.0 jsoncpp)
/tmp/test-grouped-taskbar
rm /tmp/test-grouped-taskbar
```

## Workspace Indicator

`modules/workspace-pips.cpp` draws a Tonal Rail for the niri workspaces. The
focused workspace is a pale blue pill that widens to fit its Roman numeral
(`I`, `II`, `IV`, …). Inactive workspaces use filled dots when occupied and
hollow dots when empty, with a slight fade at a distance. A small red badge
marks urgency without hiding occupancy.

Geometry lives in the C++ module. `style.css` sets the rail colours and
positions the band. Left-clicking an indicator focuses its workspace;
Mod+wheel workspace switching is handled separately by niri.

The module follows niri's workspace, focus, urgency, and active-window events
rather than polling. Workspaces from every output appear in one band;
per-output filtering is not implemented.

## Pi Roam

Click the Pi Roam logo just left of the app tray. Its badge shows running
(green), stopped (hollow), changing (blue), or unavailable (red !). The CFFI
module measures the icon at click time so the panel opens centered below it
even when the tray or music changes width. Hover over uptime for the exact
local start time.

Use the switch to start or stop the default server. Stopping disconnects live
sessions. **Open** opens the Pi Roam web view (`http://127.0.0.1:<port>/`) in
the default browser while the server runs. **Log in** runs
`pi-roam login --link` and opens the fresh one-time sign-in link (valid for 10
minutes, starting the server if needed) in the same browser. Escape or an
outside click dismisses the panel without interrupting an action. The helper verifies the current state before acting, limits the
command to 20 seconds plus a 2-second kill grace period, and reports failures
through desktop notifications. Starts use a separate systemd user scope so
restarting Waybar leaves Pi up.

The resident C++17 watcher does not load GTK. It queries `pi-roam status` on
startup, then sleeps until Linux reports a socket or switch change (`inotify`)
or the server exits (`pidfd`). Before first launch it watches the nearest
existing parent directory. If monitoring fails it retries after a minute.
The GTK panel reads only the displayed fields from the watcher's private
`$XDG_RUNTIME_DIR/waybar-pi-roam.status` file and follows updates without
launching Node. If no watcher holds the file lock, the panel monitors Pi
directly until dismissed.

## Control Center

Left-click the sliders icon to open the **System Status** popup. Home disk shows
used space, capacity, and percent used for the filesystem containing Home. Click
the close button or anywhere else on the same output to dismiss without
activating the bar or app underneath. This icon has no hover tooltip or Mako
notification.

Each detected GPU gets a full-width card showing its model, utilization,
temperature, and dedicated VRAM used/total where supported. Missing readings
show `Unavailable` instead of zeros. A runtime-suspended GPU shows
`Suspended · metrics not sampled`, and `nvidia-smi` is skipped whenever any
NVIDIA GPU is asleep so opening the popup cannot wake a suspended discrete GPU.
The snapshot still runs only once when the popup opens, with no background
poller, leaving the existing NVIDIA suspend path untouched. Contract checks for
the snapshot fixtures live in `tests/test_control_center.py` and run with
`python -B -m unittest discover -s dotfiles/waybar/tests`.

Waybar’s native `cpu` module samples every five seconds without starting a shell. The
icon stays green below 50%, orange from 50%, and red from 80%. The native GTK
helper runs `scripts/control-center.sh` once when opened and exits when dismissed.
The popup samples a shorter interval, so the two CPU readings can differ.

## Pomodoro Timer

`modules/pomodoro.cpp` runs inside Waybar as `cffi/pomodoro`, with no Python
process or per-second state-file writes. A GLib timer updates the countdown
once a second while running; ready and paused states need no timer. Clicks
update immediately, and file notifications synchronize other monitors.
An inactive timer shows only the phase icon; starting shows the countdown,
pausing keeps the remaining time visible, and resetting collapses it again.

- Left-click: start, pause, or resume.
- Right-click: reset to a fresh 25-minute focus session and clear the count.
- Hover: see the phase, completed focus sessions, and controls.

Focus sessions last 25 minutes, short breaks 5 minutes, and every fourth focus
session earns a 15-minute break. Each new phase waits for a click. Mako sends a
notification and plays `mako/sounds/tri-tone.oga` when a phase finishes, via its
`[app-name=Pomodoro]` rule. Focus uses a red clock icon, breaks use a blue coffee
icon, and pause uses a muted pause icon.

State lives in `$XDG_RUNTIME_DIR/waybar-pomodoro/`, shared across monitors and
preserved through Waybar reloads. The C++ module reads the existing Python JSON
format, so switching implementations preserves the session and completed count.
State is written atomically under a shared file lock on clicks and phase changes;
only the instance that commits a phase transition sends its notification.
It clears on logout or reboot. Countdown time uses `CLOCK_BOOTTIME`, including
suspend and ignoring wall-clock adjustments. Durations are defined in `duration()`
in the module.

## Trello Clock and Apple Menu

`scripts/trello.py` keeps the clock in `Asia/Shanghai`. Hover to see cards from
the `03 · Doing (limit 2)` lists across the four personal boards, grouped by
board and ordered as in Trello. List IDs and board names live in `LISTS` in the
script. Cards without a due date and cards marked complete remain visible as
long as they are in Doing; archived cards are excluded. Due dates are converted
to Shanghai time. At most 12 cards are shown, with an overflow count. Click the
clock to open Trello. Only Python's standard library is required.

For automatic read-only syncing, run this **on the machine running Waybar**:

```sh copy Copy Trello Setup
python ~/.config/waybar/scripts/trello.py --setup
```

The setup prompts for a Trello API key (from https://trello.com/app-key;
create a Power-Up at https://trello.com/power-ups/admin if needed), prints an
authorization URL restricted to `scope=read`, and prompts for the resulting
token. Both inputs are hidden. The token has no expiry; revoke it from your
Trello account settings when no longer needed. Nothing creates or edits cards.

Credentials and card snapshots are saved with permissions `600` in
`~/.local/state/waybar/trello/` (or `$XDG_STATE_HOME/waybar/trello/` when set),
outside Git. Never paste credentials into chat. The API uses authorization
headers rather than putting the token in a URL. Amp's Trello connection cannot
be used by Waybar; local authorization is needed even if Amp can read cards.

The clock updates every minute and refreshes all four lists every five minutes.
Offline, the last complete snapshot survives restarts and reboots; failures
display `Sync failed · cached` with the last sync time and retry next minute.
The cache is replaced only after all four lists are fetched successfully.
An initial snapshot obtained through Amp may be displayed before local setup,
but is clearly labelled `Setup needed` and does not refresh automatically.
The old Google Calendar script and its Python dependencies are no longer used;
any old private feed/cache files are left untouched outside the repository.

Run the Trello contract checks from the repository root with
`python -B -m unittest discover -s dotfiles/waybar/tests` (no network or token
required).

`menus/apple-menu.xml` defines menu entries. Their commands live in
`custom/apple.menu-actions` in `config`, including the app launcher, terminal,
files, lock, suspend, restart, and shutdown actions.
