#!/bin/sh
set -eu

systemctl --user disable --now discord-ptt-forwarder.service 2>/dev/null || true
rm -f "$HOME/.config/systemd/user/discord-ptt-forwarder.service"
rm -f "$HOME/.local/bin/discord-ptt-forwarder"
rm -f "$HOME/.local/lib/discord-ptt/discord-ptt-forwarder-bin"
rm -f "$HOME/.local/share/applications/discord.desktop"
systemctl --user daemon-reload

printf '%s\n' 'Uninstalled Discord system-wide PTT. Configuration remains at ~/.config/discord-ptt.env.'
