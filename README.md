# scrolldir

Flip macOS scroll direction from a hotkey or when a Bluetooth MX Master 3S connects or disconnects.

macOS has **one** global scroll-direction setting for every pointing device, so
a mouse and a trackpad can't disagree. Natural feels right on the trackpad and
backwards on a mouse. This flips the setting in place, fast enough to use as a
hotkey when you pick up the mouse.

Replaces Scroll Reverser, which installs an event tap and shows nonzero Energy
Impact in Activity Monitor. In hotkey mode nothing runs persistently — the script does its
work and exits.

Built and verified on macOS Tahoe 26.5.2. It should work on any macOS where
Shortcuts can bind a keyboard shortcut, but that's untested.

## Setup

**1.** Clone it anywhere, then print the line you'll paste into Shortcuts:

```
git clone https://github.com/zigomir/scrolldir.git
cd scrolldir && echo "$PWD/bin/scrolldir normal --notify"
```

**2.** In Shortcuts → Settings → Advanced, enable **Allow Running Scripts**.
Without it the script action is blocked and fails silently.

**3.** New shortcut → **Run Shell Script**, shell `zsh`. Paste the line from
step 1 as the body and name it `scrolldir normal`. Duplicate it as
`scrolldir natural`, changing the word `normal` to `natural`.

The path has to be absolute: Shortcuts runs with a bare environment, so nothing
convenient is on `PATH`.

**4.** Select each shortcut → **Details** pane (ⓘ, right sidebar) → **Add
Keyboard Shortcut**, and press the combo. Those hotkeys are global.

That's it. Optionally, to use it from a terminal too — from the repo root:

```
ln -sfn "$PWD/bin/scrolldir" ~/.local/bin/scrolldir
```

## Usage

```
scrolldir natural     # trackpad mode
scrolldir normal      # mouse mode
scrolldir toggle      # default if no argument
scrolldir status      # prints natural|normal
scrolldir doctor      # health check, nonzero if something is broken
```

Flags: `-n`/`--notify` posts a banner, `-v`/`--verbose` mirrors the log line to
stderr. They don't cluster — `-v -n`, not `-vn`.

Setting the mode you're already in is a no-op. Every run appends to
`~/Library/Logs/scrolldir.log`, which is how you tell "hotkey never fired" from
"fired and failed".

`--notify` fires on every outcome, including no-ops, because the point is
confirming the hotkey landed. Banners come from `osascript`, so macOS attributes
them to Script Editor — if none appear, allow Script Editor in System Settings →
Notifications.

## Automatic switching (optional)

From the repo root, with the Xcode Command Line Tools installed:

```
bin/scrolldir-auto install    # start now and at login
bin/scrolldir-auto status     # launchd job details
bin/scrolldir-auto uninstall  # stop and remove, leaving the current direction
```

The helper checks at startup and on IOKit arrival and removal notifications
for the Bluetooth MX Master 3S (046d:b034). Connected selects `normal`.
Disconnected selects `natural` for the trackpad and Magic Mouse. The setting
is global. If you leave the MX connected and reach for the trackpad, use
the hotkey. A manual override lasts until the next connection change or
helper restart. A Bolt receiver may expose different IDs or stay present.

The per-user LaunchAgent runs `scrolldir-mouse-watcher`, which sleeps between events.
It never opens input devices, monitors pointer activity or polls. It runs
the existing script once at startup and once per presence change. Reinstall
after updating the repo to refresh the copies in
`~/Library/Application Support/scrolldir`.

To preview without installing or changing preferences, run the following
and switch the mouse off and on. Press Ctrl-C to stop.

```
clang -Os src/scrolldir-mouse-watcher.c -framework IOKit -framework CoreFoundation -o ./scrolldir-mouse-watcher
./scrolldir-mouse-watcher
```

## How it works

- `com.apple.swipescrolldirection` in `NSGlobalDomain` is the setting, `1` =
  natural. `defaults read -g com.apple.swipescrolldirection` is ground truth.
- `defaults write` alone only changes the stored value — input behavior lags
  until logout. `activateSettings -u` from the private
  SystemAdministration.framework applies it live.
- Deliberately **not** UI-scripting System Settings. It's been SwiftUI since
  Ventura and the accessibility selectors break every point release. No
  Accessibility permission needed.

## Known fragility

`activateSettings` is a private Apple binary and could vanish in a future macOS.
The fallback is `setSwipeScrollDirection`, exported from PreferencePanesSupport
(also private, reachable from python3 `ctypes`). Both are unsupported APIs — if
one breaks, verify on the current OS before trusting a workaround found online.

## Conventions

zsh, not bash. macOS-only, no portability shims. No third-party dependencies.

Prefer explicit `natural`/`normal` over `toggle` in anything automated — a blind
toggle desyncs the moment the setting is changed by hand. The hotkeys are the
exception: you see the result and can press again.

## License

MIT — see [LICENSE](LICENSE).
