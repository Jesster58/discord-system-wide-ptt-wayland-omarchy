#!/bin/sh
set -eu

for command in g++ make pkg-config systemctl; do
    command -v "$command" >/dev/null 2>&1 || {
        printf 'Missing required command: %s\n' "$command" >&2
        exit 1
    }
done

pkg-config --exists libevdev x11 xtst || {
    printf '%s\n' 'Missing development packages. On Omarchy run:' >&2
    printf '%s\n' '  sudo pacman -S --needed gcc make pkgconf libevdev libxi libxtst' >&2
    exit 1
}

make
install -Dm0755 discord-ptt-forwarder-bin "$HOME/.local/lib/discord-ptt/discord-ptt-forwarder-bin"
install -Dm0755 bin/discord-ptt-forwarder "$HOME/.local/bin/discord-ptt-forwarder"
install -Dm0644 systemd/discord-ptt-forwarder.service "$HOME/.config/systemd/user/discord-ptt-forwarder.service"
install -Dm0644 desktop/discord.desktop "$HOME/.local/share/applications/discord.desktop"

if [ ! -f "$HOME/.config/discord-ptt.env" ]; then
    install -Dm0644 config/discord-ptt.env "$HOME/.config/discord-ptt.env"
fi

systemctl --user daemon-reload
systemctl --user enable --now discord-ptt-forwarder.service

printf '%s\n' 'Installed Discord system-wide PTT for Omarchy.'
printf '%s\n' 'Restart Discord from the app launcher and bind Push to Talk to F13.'
