# scrolldir

Automatically switch macOS scroll direction when your Bluetooth MX Master 3S
connects or disconnects.

| MX Master 3S | Scroll direction |
| --- | --- |
| Connected | `normal` for the mouse wheel |
| Disconnected | `natural` for the trackpad or Magic Mouse |

macOS uses one setting for all pointing devices. If the MX stays connected
while you use the trackpad, you can override the direction with
[optional keyboard shortcuts](#optional-keyboard-shortcuts). The override
lasts until the MX connects or disconnects, or the helper restarts.

## Set up automatic switching

With the Xcode Command Line Tools installed, run the following in Terminal.

```sh
git clone https://github.com/zigomir/scrolldir.git
cd scrolldir
bin/scrolldir-auto install
```

The installer builds `scrolldir-mouse-watcher` and starts it immediately and
at each login. It checks the current connection at startup, then sleeps
between IOKit notifications. It never polls or monitors pointer activity.

To test it, turn the MX off and run `bin/scrolldir status`. You should see
`natural`. Turn it back on, wait for it to reconnect, and run the command
again. You should see `normal`.

The watcher matches the Bluetooth MX Master 3S (`046d:b034`). A Logi Bolt
receiver may expose different IDs or stay connected when the mouse is off.

### Manage the login agent

From the repository directory, run any of these commands.

```sh
bin/scrolldir-auto status     # show launchd job details
bin/scrolldir-auto install    # refresh installed copies after updating the repo
bin/scrolldir-auto uninstall  # stop and remove, leaving the current direction
```

The installer copies the helper and script to
`~/Library/Application Support/scrolldir`.

### Preview without installing

To preview without installing or changing preferences, run the following
and switch the mouse off and on. Press Ctrl-C to stop.

```
clang -Os src/scrolldir-mouse-watcher.c -framework IOKit -framework CoreFoundation -o ./scrolldir-mouse-watcher
./scrolldir-mouse-watcher
```

## Optional keyboard shortcuts

Use hotkeys alongside automatic switching or on their own. For hotkeys
alone, clone the repository and skip `bin/scrolldir-auto install`.
Keep the repository in place because Shortcuts uses the script's absolute path.

**1.** From the repository directory, print the command to paste into Shortcuts.

```sh
echo "$PWD/bin/scrolldir normal --notify"
```

**2.** In Shortcuts → Settings → Advanced, enable **Allow Running Scripts**.
Without it the script action is blocked and fails silently.

**3.** New shortcut → **Run Shell Script**, shell `zsh`. Paste the line from
step 1 as the body and name it `scrolldir normal`. Duplicate it as
`scrolldir natural`, changing the word `normal` to `natural`.

**4.** Select each shortcut → **Details** pane (ⓘ, right sidebar) → **Add
Keyboard Shortcut**, and press the combo. Those hotkeys are global.

## Optional command-line usage

To run `scrolldir` from anywhere, ensure `~/.local/bin` is on your `PATH`
and run these commands from the repository directory.

```sh
mkdir -p ~/.local/bin
ln -sfn "$PWD/bin/scrolldir" ~/.local/bin/scrolldir
```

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
