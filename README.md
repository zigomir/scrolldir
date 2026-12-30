# scrolldir

Automatically switch macOS scroll direction for non-Apple USB and Bluetooth
mice. No configuration required.

| External non-Apple mice | Scroll direction |
| --- | --- |
| One or more connected | `normal` for the mouse wheel |
| None connected | `natural` for the trackpad or Magic Mouse |

macOS uses one setting for all pointing devices. If a mouse stays connected
while you use the trackpad, you can override the direction with
[optional keyboard shortcuts](#optional-keyboard-shortcuts). The override
lasts until the first non-Apple mouse connects, the last one disconnects,
or the watcher restarts.

## Set up automatic switching

With the Xcode Command Line Tools installed, run the following in Terminal.

```sh
git clone https://github.com/zigomir/scrolldir.git
cd scrolldir
bin/scrolldir-auto install
```

The installer builds one native C executable for both automatic switching
and manual overrides. A per-user LaunchAgent starts it immediately and at
login. Look for `scrolldir-mouse-watcher` in Activity Monitor.

The watcher checks the current connection at startup, then sleeps between
IOKit notifications. It never polls or monitors pointer activity.

To test it, disconnect all non-Apple mice and run `bin/scrolldir status`.
You should see `natural`. Connect a mouse and run the command again.
You should see `normal`.

### Which devices count?

The watcher looks for HID devices with a primary usage of Mouse on the
Generic Desktop page. It skips built-in devices and Apple's USB and Bluetooth
vendor IDs. A Magic Mouse or Magic Trackpad won't trigger a change.

A USB receiver may stay visible after you switch off its mouse. Unplug the
receiver to test disconnection. Virtual devices, keyboards, and third-party
trackpads that expose a mouse interface can also count as mice.

### Idle resource usage

In a test of the original MX Master 3S watcher on one Apple silicon Mac,
after 35 minutes and 47 seconds the process had
used 0.02 seconds of CPU time (about 0.001% of one core on average).

| Metric | Observed over 11 seconds |
| --- | ---: |
| CPU usage | 0.0% |
| Memory footprint (`top` MEM) | 2.0 MiB |
| Resident memory (`ps` RSS) | 3.4 MiB |

The watcher was asleep at both checks. The memory figures measure the
same process in different ways and shouldn't be added together. This
idle sample excludes the short bursts of work when the mouse connects
or disconnects.

### Manage the login agent

From the repository directory, run any of these commands.

```sh
bin/scrolldir-auto status     # show launchd job details
bin/scrolldir-auto install    # refresh the binary and restart the agent after updating the repo
bin/scrolldir-auto uninstall  # stop and remove, leaving the current direction
```

Both `build` and `install` create one executable at
`~/Library/Application Support/scrolldir/scrolldir-mouse-watcher`.
The repository's `bin/scrolldir` is a symlink to that executable, so existing
shortcuts keep working. Upgrading removes the old link in Application Support.

`build` leaves the login agent alone. Use `install` to start or restart it.
`uninstall` removes the agent, executable, and repository symlink. Run
`build` again to restore manual commands without starting the watcher.

### Preview without starting the login agent

From the repository directory, build the executable and watch the modes
it would select. Turn the mouse off and on, then press Ctrl-C to stop.
Preview leaves your settings alone.

```sh
bin/scrolldir-auto build
bin/scrolldir preview
```

## Optional keyboard shortcuts

Use hotkeys alongside automatic switching or on their own. For hotkeys
alone, clone the repository and run `bin/scrolldir-auto build` instead of
installing the agent. Existing shortcuts that point to `bin/scrolldir`
continue to work after building. Keep the repository in place.

**1.** From the repository directory, print the command to paste into Shortcuts.

```sh
printf '"%s/bin/scrolldir" normal --notify\n' "$PWD"
```

**2.** In Shortcuts → Settings → Advanced, enable **Allow Running Scripts**.
Without it the script action is blocked and fails silently.

**3.** New shortcut → **Run Shell Script**, shell `zsh`. Paste the line from
step 1 as the body and name it `scrolldir normal`. Duplicate it as
`scrolldir natural`, changing the word `normal` to `natural`.

**4.** Select each shortcut → **Details** pane (ⓘ, right sidebar) → **Add
Keyboard Shortcut**, and press the combo. Those hotkeys are global.

## Optional command-line usage

To run `scrolldir` from anywhere, add the repository's `bin` directory to
your `PATH`. From the repository directory, run this for the current shell.

```sh
export PATH="$PWD/bin:$PATH"
```

```
scrolldir natural     # trackpad mode
scrolldir normal      # mouse mode
scrolldir toggle      # default if no argument
scrolldir status      # prints natural|normal
scrolldir doctor      # show mode and check for activateSettings
```

Flags: `-n`/`--notify` posts a banner, `-v`/`--verbose` mirrors the log line to
stderr. They don't cluster — `-v -n`, not `-vn`.

Setting the mode you're already in is a no-op. Mode changes and no-ops are logged to
`~/Library/Logs/scrolldir.log`, which is how you tell "hotkey never fired" from
"fired and failed".

`--notify` fires on every outcome, including no-ops, because the point is
confirming the hotkey landed. Banners come from `osascript`, so macOS attributes
them to Script Editor — if none appear, allow Script Editor in System Settings →
Notifications.

## How it works

The same executable handles `watch`, `preview`, and the manual commands.
It reads and writes the current user's global
`com.apple.swipescrolldirection` preference through Core Foundation.
The watcher refreshes the preference on connection changes so it sees
manual overrides. It runs Apple's `activateSettings -u` only when the
direction changes, applying the preference without logging out.

`activateSettings` is part of Apple's private SystemAdministration framework
and could change in a future macOS release. Run `bin/scrolldir doctor` to
check that the tool is executable.

The installer uses zsh. Automatic switching needs no shell, Accessibility
permission, or third-party dependencies. Manual notifications use
`osascript` only when requested.

## License

MIT — see [LICENSE](LICENSE).
