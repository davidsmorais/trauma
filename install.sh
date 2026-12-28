#!/bin/sh
# Copies Trauma to ~/.local/opt/trauma and adds it to the applications menu. No root needed.
# To remove it, delete that folder, ~/.local/bin/trauma and the .desktop file named below.
# Your meetings and models are in ~/.local/share/trauma.
set -eu
if [ "$(id -u)" = 0 ] && [ -n "${SUDO_USER:-}" ]; then
    echo "Run install.sh without sudo. It installs into your own home folder." >&2
    exit 1
fi
here=$(cd "$(dirname "$0")" && pwd)
[ -x "$here/trauma" ] || here=$here/dist
[ -x "$here/trauma" ] || { echo "Build it first, with ./build.sh" >&2; exit 1; }

missing=""
for need in parecord setpriv curl tar bzip2 sha256sum xdg-open; do
    command -v "$need" >/dev/null 2>&1 || missing="$missing $need"
done
if [ -n "$missing" ]; then
    echo "Missing:$missing" >&2
    echo "  Garuda/Arch:  sudo pacman -S --needed libpulse util-linux curl bzip2 xdg-utils" >&2
    echo "  Pop!_OS:      sudo apt install pulseaudio-utils util-linux curl bzip2 xdg-utils" >&2
    exit 1
fi
if ldd "$here/trauma" "$here/trauma-engine" | grep 'not found'; then
    echo "The libraries above are missing. See \"Needs\" in the README." >&2
    exit 1
fi

to=$HOME/.local/opt/trauma
menu=${XDG_DATA_HOME:-$HOME/.local/share}/applications
mkdir -p "$HOME/.local/opt" "$HOME/.local/bin" "$menu"
rm -rf "$to.new"
cp -rL "$here" "$to.new"
rm -rf "$to"
mv "$to.new" "$to"
ln -sfn "$to/trauma" "$HOME/.local/bin/trauma"
cat > "$menu/trauma.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=Trauma
Comment=Records, transcribes and summarises meetings on this computer
Exec="$to/trauma"
Icon=$to/trauma.png
Categories=AudioVideo;Office;
EOF
echo "Installed. Look for Trauma in your applications, or run: trauma"
