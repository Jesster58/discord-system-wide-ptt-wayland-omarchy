# Discord System-Wide Push-to-Talk for Omarchy

Focus-neutral push-to-talk for the official Discord client on Omarchy/Hyprland.

This listens to a physical key through evdev and injects the exact XInput2 scan
code expected by Discord. It preserves Discord's real hold-to-talk behavior; it
does not toggle microphone mute.

## Why another forwarder?

Discord's Linux native input module listens for XInput2 raw events and stores
the numeric X scan code. Existing Wayland PTT helpers inject an X11 keysym such
as `F13`. On current Omarchy Xwayland keymaps, `F13` is not mapped, so libxdo
temporarily assigns it to scratch keycode 8. Discord registered physical F13 as
scan code 191 and ignores the injected scan code 8.

This forwarder injects scan code 191 directly. Xwayland's evdev driver maps a
Linux key code to X scan code `key + 8`: `KEY_F13` is 183, therefore F13 is 191.

## Requirements

```sh
sudo pacman -S --needed discord gcc make pkgconf libevdev libxi libxtst
sudo usermod -aG input "$USER"
```

Log out and back in after joining the `input` group.

## Install

```sh
./install.sh
```

Restart Discord from the app launcher. In **Settings > Keybinds**, configure
**Push to Talk** as F13 by pressing the pedal once while Discord is focused.
The pedal will then work while native Wayland games and applications are
focused.

## Configuration

Edit `~/.config/discord-ptt.env`:

```sh
PTT_DEVICE=/dev/input/by-id/usb-PCsensor_FootSwitch-event-kbd
PTT_EVDEV_KEY=KEY_F13
PTT_X_KEYCODE=191
```

For another keyboard key, its usual Xwayland scan code is the Linux evdev code
plus 8. Restart after configuration changes:

```sh
systemctl --user restart discord-ptt-forwarder.service
```

## Verify

```sh
systemctl --user status discord-ptt-forwarder.service
journalctl --user -u discord-ptt-forwarder.service -f
```

## Uninstall

```sh
./uninstall.sh
```

## Security

Membership in the `input` group permits reading keyboard devices. Restrict
`PTT_DEVICE` to the intended pedal instead of monitoring every keyboard.
