#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="$ROOT/Trixnux-UI-QML-2.1.1-i386-v86.iso"
STAGE="$ROOT/.trixnux-qml-v86"
test "$(dpkg --print-architecture)" = "i386" || { echo "ERROR: se requiere contenedor i386"; exit 1; }
mkdir -p "$STAGE/boot/grub" /opt/trixnux/ui-qml /etc/X11/xorg.conf.d /home/user
cp "$ROOT/ui-qml/"{Main.qml,main.py,backend.py} /opt/trixnux/ui-qml/
install -m 755 "$ROOT/live/init-i386-v86" /init
install -m 644 "$ROOT/live/20-trixnux-vesa.conf" /etc/X11/xorg.conf.d/20-trixnux-vesa.conf
if ! id user >/dev/null 2>&1; then useradd -m -s /bin/sh -u 1000 user; fi
chown -R user:user /home/user /opt/trixnux/ui-qml
echo "[Trixnux] Validando QML en i386..."
export QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software LIBGL_ALWAYS_SOFTWARE=1
set +e
timeout 12s /usr/bin/python3 "$ROOT/ui-qml/main.py" > /tmp/qml-i386-check.log 2>&1
ret=$?
set -e
if [ "$ret" != "124" ]; then
    cat /tmp/qml-i386-check.log
    echo "Qt/QML no permanece activo: codigo $ret"
    exit 1
fi
if grep -Ei 'failed to load|is not installed|Type .* unavailable|Error loading QML' /tmp/qml-i386-check.log; then
    echo "Error cargando QML i386"; exit 1
fi
KERNEL="$(find /boot -maxdepth 1 -name 'vmlinuz-*-686' | sort -V | tail -1)"
test -s "$KERNEL"
cp "$KERNEL" "$STAGE/boot/vmlinuz"
file "$KERNEL"
cat > "$STAGE/boot/grub/grub.cfg" <<'GRUB'
set timeout=6
set default=0
menuentry "Trixnux UI 2.1.1 QML (v86 modo compatible)" {
    linux /boot/vmlinuz console=ttyS0,115200 console=tty0 loglevel=6 rdinit=/init nomodeset acpi=off pnpbios=off noapic nolapic nosmp
    initrd /boot/trixnux-32.cpio.zst
}
menuentry "Trixnux UI 2.1.1 QML (diagnostico)" {
    linux /boot/vmlinuz console=ttyS0,115200 console=tty0 loglevel=7 rdinit=/init nomodeset initcall_debug ignore_loglevel
    initrd /boot/trixnux-32.cpio.zst
}
GRUB
cd /
{
    printf 'init\ndev\nproc\nsys\nrun\ntmp\n'
    for dir in bin sbin lib lib64 usr etc var opt home; do
      test -e "$dir" || continue
      find "$dir" \
        \( -path 'usr/share/doc' -o -path 'usr/share/man' -o -path 'usr/share/locale' \
        -o -path 'usr/share/info' -o -path 'usr/lib/grub' -o -path 'usr/lib/firmware' \
        -o -path 'var/lib/apt/lists' -o -path 'var/cache/apt/archives' \
        -o -path 'var/log' -o -path 'var/cache' -o -path 'var/tmp' \) -prune -o -print
    done
    for d in dev/console dev/null dev/tty dev/zero; do test ! -e "$d" || printf '%s\n' "$d"; done
} | cpio --quiet -o -H newc --owner=0:0 | zstd -T2 -5 -o "$STAGE/boot/trixnux-32.cpio.zst"
cd "$ROOT"
grub-mkrescue -o "$OUT" "$STAGE"
test -s "$OUT"
sha256sum "$OUT" > "$OUT.sha256"
ls -lh "$OUT"
