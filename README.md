# scrolldir

Flip macOS scroll direction from a hotkey.

macOS has **one** global scroll-direction setting for every pointing device, so
a mouse and a trackpad can't disagree. Natural feels right on the trackpad and
backwards on a mouse. This flips the setting in place, fast enough to use as a
hotkey when you pick up the mouse.

Replaces Scroll Reverser, which installs an event tap and shows nonzero Energy
Impact in Activity Monitor. Nothing here runs persistently — the script does its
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

## Why it's a hotkey and not automatic

There's no "switch when the mouse connects" automation, and adding one is harder
than it looks:

- **Shortcuts' Bluetooth trigger can't see the mouse.** That trigger only
  enumerates *Classic* Bluetooth devices, so a Bluetooth Low Energy peripheral
  never appears in the picker — which covers most modern mice and keyboards,
  including the MX Master 3S this was built for. Check your own device with:

  ```
  system_profiler SPBluetoothDataType   # Services: 0x400000 < BLE >  -> affected
  ioreg -c IOBluetoothDevice            # absent -> not on the Classic stack
  ioreg -c IOHIDDevice                  # present -> macOS does see it, just not there
  ```

  The 3S is BLE-only, so no pairing mode fixes it. A Logi Bolt receiver is worse
  — USB HID, still invisible to a Bluetooth trigger.
- **launchd can start a job on device *arrival* (`com.apple.iokit.matching`) but
  has no matching event for removal.** Connect is free; disconnect always costs a
  watcher process, which is the thing this repo exists to avoid.

If automatic switching ever becomes worth it, the option to revive is a small
Swift helper against `IOHIDManager`, blocked on a mach port and waking only on
attach/detach — resident, but genuinely 0.0 Energy Impact, unlike a scroll-event
tap. `swiftc` ships with the Xcode CLI tools. (`pyobjc` is *not* in system
python3, so the Python route means raw `ctypes`.)

Also rejected: **Logi Options+** can set mouse scroll direction independently and
is the simplest fix, but it's a persistent agent. **A `StartInterval` LaunchAgent**
polling `ioreg` works and is the only option for a wired or receiver-based mouse,
but it reintroduces the cost this was meant to remove.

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
