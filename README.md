# qmk_modules

Community modules for [QMK Firmware](https://github.com/qmk/qmk_firmware),
authored by [@schuay](https://github.com/schuay).

## Modules

| Path | What it does |
|---|---|
| [`native_mouse/`](native_mouse/) | Routes host-side mouse events through the QMK action pipeline via the daemon below. Companion to the `MOUSE_MAP_ENABLE` core feature. Killer scenario: shift-click on a held home-row mod with no `TAPPING_TERM` wait. |

## Daemon

[`daemon/`](daemon/) -- Linux host-side daemon that grabs evdev mouse
devices and forwards their events over Raw HID to any QMK keyboard
with a compatible module installed. Currently the only consumer is
the `native_mouse` module; the daemon would serve future
mouse-routing modules too.

## Using a module

In your keymap's `keymap.json`:

```json
{
    "modules": ["schuay/native_mouse"]
}
```

QMK's build system finds modules under `~/qmk_userspace/modules/` or
`~/qmk_firmware/modules/`. Add this repo as a submodule of your
userspace (matches the convention used by getreuer's modules):

```sh
cd ~/qmk_userspace
git submodule add https://github.com/schuay/qmk_modules.git modules/schuay
git submodule update --init --recursive
```

See each module's README for the rest of its setup.
