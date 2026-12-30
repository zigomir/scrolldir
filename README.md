# scrolldir

Automatically switch macOS scroll direction for non-Apple USB and Bluetooth mice.

- **First mouse connects** → normal scrolling for the wheel.
- **Last mouse disconnects** → natural scrolling for the trackpad or Magic Mouse.

The native watcher sleeps between IOKit connection events. No polling, input
monitoring, Accessibility permission, or third-party dependencies.

## Install

Install Xcode Command Line Tools and Blood (tested with 0.0.28). Make sure
`blood` is on your PATH, then run these commands in Terminal.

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

All application code is Blood. It calls CoreFoundation, IOKit and libSystem
directly through Blood's native bindings. Run `blood test` from `src/`.

The CLI and watcher use the `Platform` and `Observer` services. The native implementation in
`macos.blood` and `system.blood` handles typed native references and unsafe
pointer reads. Tests simulate preference and activation failures without
changing macOS settings.

Measured on an Apple M4 Pro running macOS 27.3.1. The original C build used
Apple Clang 21 (`-Os`, commit `66151a0`). The other builds used Blood 0.0.28
(`--release --opt s`). The hybrid used a C bridge. The first all-Blood build
predates the typed handles and Platform service.

| Metric | Original C | Hybrid | First all-Blood | Blood before scoped cleanup |
| --- | ---: | ---: | ---: | ---: |
| Executable size | 53,880 B | 139,254 B | 171,601 B | 171,623 B |
| Idle CPU (top) | 0.0% | 0.0% | 0.0% | 0.0% |
| Memory footprint (top) | 1,696 KiB | 1,680 KiB | 1,664 KiB | 1,696 KiB |
| Resident memory (ps) | 4,240 KiB | 4,304 KiB | 4,304 KiB | 4,336 KiB |
| Threads | 1 | 1 | 1 | 1 |
| Median status command | 4.25 ms | 4.48 ms | 4.55 ms | 4.49 ms |
| 95th percentile status command | 6.15 ms | 6.36 ms | 6.64 ms | 6.44 ms |

All four builds ran `preview` side by side for 16 samples at one-second
intervals. Preview uses the same event loop as `watch` and skips preference
writes, logging and activation. CPU values reflect the precision of `top`.
Command timings include process launch and output capture with Python's
`subprocess.check_output`, cycling through all 24 execution orders for
312 runs per build after 24 warmups each. Small differences in memory and
timing may vary between runs.

### Scoped native cleanup

Linear owners track CoreFoundation references, IOKit objects, matching queries
and the watcher subscription. Blood checks that each owner is consumed once.
The bindings still specify which returned handles are owned or borrowed, which
calls consume a query, and how to release each resource. Deferred cleanup runs
on structured exits, including failed observer setup. Abrupt process termination
relies on macOS to reclaim resources.

A separate paired run on the same Mac compared the previous Blood build
with scoped cleanup. Compare columns within this run because RSS and timings
vary between sessions.

| Metric | Before | Scoped cleanup |
| --- | ---: | ---: |
| Executable size | 171,623 B | 171,714 B |
| Idle CPU (top) | 0.0% | 0.0% |
| Memory footprint (top) | 1,696 KiB | 1,696 KiB |
| Resident memory (ps) | 2,960 KiB | 2,960 KiB |
| Threads | 1 | 1 |
| Median status command | 4.83 ms | 4.84 ms |
| 95th percentile status command | 6.77 ms | 6.55 ms |
| Median 500 mouse scans | 23.44 ms | 23.16 ms |

The paired run used the same preview sampling and status iteration counts,
alternating which build ran first. For the scan test, temporary builds ran
500 calls to `mouse_present()` per process instead of the CLI. Times include
launch, with 24 measured batches per build after two warmups. This measures
enumeration and cleanup, not physical connection latency or preference writes.

## Troubleshooting

Check `~/Library/Logs/scrolldir.log` for mode changes. Run
`bin/scrolldir doctor` to check Apple's private `activateSettings` tool,
which applies changes without logging out and may change in future macOS releases.

## License

[MIT](LICENSE)
