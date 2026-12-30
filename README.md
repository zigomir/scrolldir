# scrolldir

Automatically switch macOS scroll direction for non-Apple USB and Bluetooth mice.

- **First mouse connects** → normal scrolling for the wheel.
- **Last mouse disconnects** → natural scrolling for the trackpad or Magic Mouse.

The native watcher sleeps between IOKit connection events. No polling, input
monitoring, Accessibility permission, or third-party dependencies.

## Install

With Xcode Command Line Tools installed, run these commands in Terminal.

```sh
git clone https://github.com/zigomir/scrolldir.git
cd scrolldir
bin/scrolldir-auto install
```

The watcher starts immediately and at login. Run `bin/scrolldir status`
with the mouse connected and again after disconnecting it to verify the switch.

```sh
bin/scrolldir-auto status     # check the login agent
bin/scrolldir-auto install    # rebuild and restart after updates
bin/scrolldir-auto uninstall  # remove the agent, binary, and CLI symlink
```

To try it without starting the agent, run `bin/scrolldir-auto build` followed
by `bin/scrolldir preview`. Press Ctrl-C to stop. Preview leaves settings alone.

## When does it switch?

macOS applies one direction to all devices. Switching to the trackpad while
a mouse stays connected won't trigger a change. Use a manual override below.

The watcher counts external devices that identify as HID mice, excluding
Apple vendor IDs. Some USB receivers stay connected when the mouse is off.
Try unplugging the receiver. Virtual devices, keyboards, and third-party
trackpads can also expose a mouse interface.

## Manual overrides

```sh
bin/scrolldir natural
bin/scrolldir normal
bin/scrolldir toggle
```

Overrides last until the first mouse connects, the last disconnects, or the
watcher restarts. Add `--notify` for a banner or `--verbose` for terminal output.

### Optional keyboard shortcuts

For shortcuts alone, run `bin/scrolldir-auto build` instead of installing.

1. In Shortcuts → Settings → Advanced, enable **Allow Running Scripts**.
2. From the repository, run `printf '"%s/bin/scrolldir" toggle --notify\n' "$PWD"`.
3. Paste the output into a **Run Shell Script** action using zsh.
4. In **Details**, choose **Add Keyboard Shortcut**.

For separate hotkeys, replace `toggle` with `natural` or `normal`. Keep the
repository in place so Shortcuts can find the `bin/scrolldir` symlink.

## Resource usage

In an 11-second idle sample on one Apple silicon Mac, `scrolldir-mouse-watcher`
used **0.0% CPU** and **2.0 MiB of memory** (`top` footprint). Resident memory
was 5.1 MiB (`ps` RSS).

## Troubleshooting

Check `~/Library/Logs/scrolldir.log` for mode changes. Run
`bin/scrolldir doctor` to check Apple's private `activateSettings` tool,
which applies changes without logging out and may change in future macOS releases.

## License

[MIT](LICENSE)
