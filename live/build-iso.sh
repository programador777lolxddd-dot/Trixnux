#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
WORK="$ROOT/.build-trixnux-ui"
mkdir -p "$WORK"
cd "$WORK"
lb config --distribution bookworm --architectures amd64 --binary-images iso-hybrid --debian-installer false --archive-areas "main contrib non-free-firmware" --apt-recommends false --linux-flavours amd64 --iso-volume TRIXNUX_UI_QML --bootappend-live "boot=live components username=user hostname=trixnux"
mkdir -p config/package-lists config/includes.chroot/opt/trixnux/ui-qml config/includes.chroot/usr/local/bin config/includes.chroot/usr/share/xsessions config/includes.chroot/etc/lightdm/lightdm.conf.d
cat > config/package-lists/trixnux-ui.list.chroot <<'PACKAGES'
live-boot
live-config
systemd-sysv
xserver-xorg
xserver-xorg-input-libinput
xserver-xorg-video-all
xinit
xterm
lightdm
lightdm-gtk-greeter
dbus-x11
network-manager
python3
python3-pyqt6
python3-pyqt6.qtqml
python3-pyqt6.qtquick
qml6-module-qtquick
qml6-module-qtquick-controls
qml6-module-qtquick-layouts
qml6-module-qtquick-window
qml6-module-qtqml-workerscript
qml6-module-qtquick-templates
qml6-module-qtquick-dialogs
firefox-esr
xdg-utils
fonts-dejavu-core
ca-certificates
PACKAGES
cp "$ROOT/ui-qml/"{Main.qml,main.py,backend.py} config/includes.chroot/opt/trixnux/ui-qml/
cat > config/includes.chroot/usr/local/bin/trixnux-ui <<'EXEC'
#!/bin/sh
export QT_QUICK_BACKEND=software
cd /opt/trixnux/ui-qml
exec /usr/bin/python3 main.py
EXEC
chmod +x config/includes.chroot/usr/local/bin/trixnux-ui
cat > config/includes.chroot/usr/share/xsessions/trixnux.desktop <<'SESSION'
[Desktop Entry]
Name=Trixnux UI QML
Exec=/usr/local/bin/trixnux-ui
TryExec=/usr/local/bin/trixnux-ui
Type=Application
DesktopNames=Trixnux
SESSION
cat > config/includes.chroot/etc/lightdm/lightdm.conf.d/80-trixnux.conf <<'LIGHTDM'
[Seat:*]
autologin-user=user
autologin-user-timeout=0
user-session=trixnux
greeter-session=lightdm-gtk-greeter
LIGHTDM
lb build
ISO="$(find . -maxdepth 1 -name '*.hybrid.iso' -o -name 'live-image-*.iso' | head -1)"
test -s "$ISO"
cp "$ISO" "$ROOT/Trixnux-UI-QML-2.0.0-amd64.iso"
sha256sum "$ROOT/Trixnux-UI-QML-2.0.0-amd64.iso" > "$ROOT/Trixnux-UI-QML-2.0.0-amd64.iso.sha256"
