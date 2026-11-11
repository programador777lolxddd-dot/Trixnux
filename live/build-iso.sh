#!/bin/bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="$ROOT/Trixnux-UI-QML-2.0.0-amd64.iso"
STAGE="$ROOT/.iso-qml"
mkdir -p "$STAGE/boot/grub" /opt/trixnux/ui-qml /home/user
cp "$ROOT/ui-qml/"{Main.qml,main.py,backend.py} /opt/trixnux/ui-qml/
cat > /init <<'INIT'
#!/bin/sh
export PATH=/usr/sbin:/usr/bin:/sbin:/bin
mount -t proc proc /proc
mount -t sysfs sysfs /sys
mount -t devtmpfs devtmpfs /dev
mkdir -p /run /tmp /home/user /var/log /var/run/dbus
mount -t tmpfs tmpfs /run
mount -t tmpfs tmpfs /tmp
mount -t tmpfs tmpfs /home
mkdir -p /home/user /var/run/dbus
hostname trixnux
[ -e /etc/machine-id ] || cat /proc/sys/kernel/random/uuid > /etc/machine-id
[ -x /usr/bin/udevadm ] && /usr/bin/udevadm trigger --action=add 2>/dev/null || true
[ -x /usr/bin/dbus-daemon ] && /usr/bin/dbus-daemon --system --fork 2>/dev/null || true
[ -x /usr/sbin/NetworkManager ] && /usr/sbin/NetworkManager --no-daemon >/var/log/networkmanager.log 2>&1 &
export HOME=/home/user
export DISPLAY=:0
export QT_QPA_PLATFORM=xcb
export QT_QUICK_BACKEND=software
export QT_QUICK_CONTROLS_STYLE=Fusion
/usr/lib/xorg/Xorg :0 -nolisten tcp -noreset vt1 >/var/log/Xorg.0.log 2>&1 &
sleep 5
while true; do
  /usr/bin/python3 /opt/trixnux/ui-qml/main.py >>/var/log/trixnux-ui.log 2>&1
  echo 'Reintentando Trixnux UI...' >/dev/console
  sleep 3
done
INIT
chmod +x /init
export QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software
set +e
timeout 9s /usr/bin/python3 "$ROOT/ui-qml/main.py" >/tmp/trixnux-qml-test.log 2>&1
code=$?
set -e
if [ "$code" != "124" ]; then cat /tmp/trixnux-qml-test.log; exit 1; fi
if grep -E 'QQmlApplicationEngine failed|module .* is not installed|Type .* unavailable|Error loading QML' /tmp/trixnux-qml-test.log; then exit 1; fi
VMLINUX="$(find /boot -maxdepth 1 -name 'vmlinuz-*' | sort -V | tail -1)"
test -s "$VMLINUX"
cp "$VMLINUX" "$STAGE/boot/vmlinuz"
cat > "$STAGE/boot/grub/grub.cfg" <<'GRUB'
set timeout=3
set default=0
menuentry "Trixnux UI 2.0 — QML (Linux Live)" {
    linux /boot/vmlinuz quiet loglevel=3 rdinit=/init
    initrd /boot/trixnux-rootfs.cpio.zst
}
GRUB
cd /
{
    printf 'init\ndev\nproc\nsys\nrun\ntmp\n'
    for d in bin sbin lib lib64 usr etc var opt home; do
        test -e "$d" || continue
        find "$d" \
          \( -path 'usr/share/doc' -o -path 'usr/share/man' -o -path 'usr/share/locale' \
             -o -path 'var/lib/apt/lists' -o -path 'var/cache/apt/archives' \
             -o -path 'var/log' -o -path 'var/cache' -o -path 'var/tmp' \) -prune -o -print
    done
    for d in dev/console dev/null dev/tty dev/zero; do test -e "$d" && printf '%s\n' "$d"; done
} | cpio --quiet --create --format=newc --owner=0:0 | zstd -T2 -3 -o "$STAGE/boot/trixnux-rootfs.cpio.zst"
cd "$ROOT"
grub-mkrescue -o "$OUT" "$STAGE"
test -s "$OUT"
sha256sum "$OUT" > "$OUT.sha256"
ls -lh "$OUT"
