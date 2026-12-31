# Phone UI: our own shell

Status 2026-12-30: step 1a passed (square follows the finger, 90 fps with no late frame). Step 1b passed (`ui/src/shell.rs`: one Slint screen, FemtoVG into a GLES texture, Slint 1.19.1 public API; orientation, text, touch and coordinates checked by eye). `sh ui/build.sh` (needs fontconfig-dev in the sysroot). Step 2 built (`ui/src/wayland.rs`: xdg-shell fullscreen toplevels, popups, shm + dmabuf, touch; swipe up from the bottom 80 px goes home; apps at scale 3): kgx starts and stays running with no GPU fault; screen and gesture not yet checked by eye. Status bar (clock, battery; 132 px, #2e2e32) on home and over apps, apps start below it; colour is fixed, TZ comes from the environment (ui.sh on the phone: <+07>-7). Step 3: OpenRC service `lynx-ui` (dev/rootfs/etc/init.d, conf.d) runs it as user `lynx` (groups seat video render input), starts at boot (checked with one reboot); install the binary as /usr/local/bin/lynx-ui. Autostart, Terminal as that user and home gesture checked by eye. Screen off on the power key and after 60 s without a touch (DRM clear; touches ignored while off), checked by eye. Keyboard (2026-12-31): ui/src/keyboard.rs, toggled by the ABC button in the status bar, 900 px, typing and layout checked by hand; test with `rustc --edition 2024 --test ui/src/keyboard.rs`. Status bar shows a bolt while charging and a plug when the cable only powers the phone (checked by unplugging). Not done: auto-show on text fields, Vietnamese input. Launcher (2026-12-31): grid from .desktop files (ui/src/apps.rs, same kind of test), each app in its own dbus session, checked by hand. Lock screen (2026-12-31): swipe up to unlock, locks at start and whenever the screen goes off, checked by hand; PIN later. Step 4 done. This file is the reference
while the shell is written; change it when a decision changes.

## Decisions
- Our own shell and UX, in Rust. Phosh is only a yardstick (touch, keyboard,
  smoothness); we do not adapt it.
- Write our own code. cheetah-shell is reading material, not a fork.
- Smithay (compositor) + Slint (UI). Built on the PC for aarch64-musl, never
  compiled on the phone.
- Runs on Alpine + OpenRC, system Mesa (docs/gpu.md).

## Main reference: cheetah-shell
https://github.com/okhsunrog/cheetah-shell, read at 7d5845e. Smithay + Slint
for the Pixel 7 Pro on mainline (same SoC and GPU). GPL-3.0-or-later.
Read so far: README and parts of docs/, not the code.

Ideas to take (their doc numbers):
- One process for compositor and shell UI; the compositor owns gestures and
  never waits on IPC or a new client buffer to animate (0005).
- Blocking service calls stay off the frame loop (0005).
- Render only on damage, pace from page-flip completion; no timer when idle
  (0007).
- Decide gesture ownership at press time; hit-test what is on screen (0013).
- Start with GLES + FemtoVG. Their Vulkan + Skia path halves shell CPU time at
  about the same touch latency (vulkan-composition.md); Skia is likely hard to
  build for musl. Later, maybe.
- KMS card by /dev/dri/by-path, not by card number (0003).

Not ours: NetworkManager, PipeWire/PulseAudio, systemd user units, NixOS
packaging, 1440x3120/120 Hz assumptions. We have wpa_supplicant, no audio yet,
1080x2400 at 60/90 Hz.

They pin Slint master and patch Slint and Smithay (patches/). We start with
released versions and look at a patch only when we hit its bug.

Their kernel ("linux-cheetah 7.4") may help with haptics and fingerprint;
not looked at.

## Other projects seen
- pShell (AGPL): draws on the CPU, own Wayland server.
- Flick (GPL-3): targets libhybris phones; last commit 2026-01.
- tarot (MIT/Apache): Smithay + egui for PinePhone Pro, early.

## Licence
Reading for ideas is fine; copying GPL code would make our shell GPL-3.0.
Slint: GPL-3.0, or its royalty-free licence (phones allowed, embedded systems
not). Our licence for the shell: not decided.

## Steps
1. Minimal compositor: DRM + libseat + libinput through Smithay, one Slint
   screen, touch moves something. Run by hand.
2. Wayland apps (one full-screen toplevel), home gesture.
3. OpenRC service `lynx-ui`, not as root.
4. Status bar, launcher, keyboard, lock screen: order to be decided.

Quick panel (2026-12-31): pull down from the status bar, swipe up to close. Brightness slider,
Wi-Fi and Bluetooth state (read only), power off and restart (tap twice). Needs on the phone:
`apk add doas`, `dev/rootfs/etc/doas.d/lynx-ui.conf` (mode 600) and
`dev/rootfs/etc/udev/rules.d/90-lynx-backlight.rules`. Any app of user lynx can use both rights.

Vietnamese (2026-12-31): VI/EN button left of the camera, only over apps, EN at start. Telex is
ours (`ui/src/telex.rs`): the shell follows the word and sends BackSpace plus the new letters; the
67 Vietnamese letters are extra keys (evdev 600 up) in the keymap it hands to apps. No input
method protocol, so apps need no support, but a field that completes text by itself may garble it.

## Material 3 Expressive (first pass)

The interim UI is being replaced by one in Google's Material 3 Expressive
style, as our own components on Slint. Tokens (dark colours, type, shapes,
motion) and components are in `ui/src/m3.slint`; screens are in
`ui/src/shell.rs`. Layout is in logical px (2.625 panel px, Android's dp here).
English is the base language; localisation comes later. The approved mockups:
home, quick panel, lock screen, keyboard.

Font: Google Sans Flex (OFL, from `google/fonts`, `ofl/googlesansflex`), not
in git. On the phone: `/usr/share/fonts/google-sans-flex/` plus `fc-cache -f`.
It has all Vietnamese letters; without it the UI uses the system font.

Soak of the first Material 3 pass, 2026-12-31 07:39-07:55: passed (same UI process, no panic, GPU or kernel errors, max 45 C, UI RSS 64 MB flat; light use, the screen woke only 4 times).

## Notifications

lynx-ui starts one session bus (`$XDG_RUNTIME_DIR/bus`) and serves the standard
`org.freedesktop.Notifications` on it (`ui/src/notify.rs`, the list itself in
`ui/src/notes.rs`, which tests on the PC). Apps share that bus. The quick panel
lists the newest five, a tap dismisses one, and the status bar shows a dot until
the panel is opened. Programs run in a terminal (`Terminal=true`) keep a private
bus: on the shared one kgx hands them to an already open Terminal and exits.

Try it from Terminal: `notify-send -a Test "Title" "Text"`.
