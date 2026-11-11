#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="$ROOT/Trixnux-2.2.0-v86-DualBoot.iso"
STAGE="$ROOT/.trixnux-v86-squashfs-220"
MINI="$STAGE/early"
ISO="$STAGE/iso"
test "$(dpkg --print-architecture)" = i386 || exit 1
mkdir -p "$MINI/bin" "$MINI/modules" "$MINI/proc" "$MINI/sys" "$MINI/dev" "$MINI/cdrom" "$MINI/newroot" "$ISO/boot/grub" "$ISO/live" /opt/trixnux/ui-qml /etc/X11/xorg.conf.d /home/user /mnt/cdrom
cp "$ROOT/ui-qml/"{Main.qml,main.py,backend.py} /opt/trixnux/ui-qml/
install -m 755 "$ROOT/live/init-i386-v86-mouse" /init
install -m 644 "$ROOT/live/20-trixnux-vesa.conf" /etc/X11/xorg.conf.d/20-trixnux-vesa.conf
id user >/dev/null 2>&1 || useradd -m -u 1000 -s /bin/sh user
chown -R user:user /home/user /opt/trixnux/ui-qml
export QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software LIBGL_ALWAYS_SOFTWARE=1
set +e
timeout 10s /usr/bin/python3 "$ROOT/ui-qml/main.py" > /tmp/trixnux-qml-212.log 2>&1
QSTATUS=$?
set -e
if [ "$QSTATUS" -ne 124 ] || grep -Eiq 'QQmlApplicationEngine failed|module .* is not installed|Error loading QML|Type .* unavailable' /tmp/trixnux-qml-212.log; then
 cat /tmp/trixnux-qml-212.log; echo "QML check failed: $QSTATUS"; exit 1
fi
echo "[TRIXNUX] Qt QML OK"
VERSION="$(ls /lib/modules | sort -V | tail -1)"
KERNEL="$(find /boot -maxdepth 1 -name 'vmlinuz-*-686' | sort -V | tail -1)"
test -s "$KERNEL"
cp "$KERNEL" "$ISO/boot/vmlinuz"
# Build Trixnux's ORIGINAL freestanding kernel, for a genuine non-Linux boot option.
echo "[TRIXNUX] Compilando kernel original C/ASM..."
make -C "$ROOT" trixnux.bin user.bin
grub-file --is-x86-multiboot "$ROOT/trixnux.bin"
cp "$ROOT/trixnux.bin" "$ISO/boot/trixnux.bin"
cp "$ROOT/user.bin" "$ISO/boot/user.bin"
# Build small self-contained stage-1: BusyBox static + required kernel modules only.
cp /bin/busybox "$MINI/bin/busybox"
for tool in sh mount umount switch_root insmod mkdir mknod losetup sleep chown; do
  ln -s busybox "$MINI/bin/$tool"
done
cp "$ROOT/live/early-init-i386" "$MINI/init"
chmod 755 "$MINI/init"
cat > "$MINI/load-modules.sh" <<'MODULES'
#!/bin/sh
set +e
MODULES
chmod +x "$MINI/load-modules.sh"
# Dependencies are returned in a load-safe order by modprobe -D.
declare -A SEEN
n=0
for mod in scsi_mod cdrom sr_mod isofs loop squashfs ata_piix ata_generic libata ide_cd_mod piix; do
  while read -r cmd src rest; do
    [ "$cmd" = "insmod" ] || continue
    [ -f "$src" ] || continue
    if [[ -n "${SEEN[$src]+x}" ]]; then continue; fi
    SEEN["$src"]=1
    n=$((n + 1))
    target="$MINI/modules/$n.ko"
    case "$src" in
      *.zst) zstd -dc "$src" > "$target";;
      *.xz) xz -dc "$src" > "$target";;
      *.gz) gzip -dc "$src" > "$target";;
      *) cp "$src" "$target";;
    esac
    echo "insmod /modules/$n.ko || true" >> "$MINI/load-modules.sh"
  done < <(modprobe --set-version "$VERSION" --show-depends "$mod" 2>/dev/null || true)
done
echo "[TRIXNUX] Modulos necesarios incluidos: $n"
[ "$n" -ge 1 ] || { echo "ERROR: 0 modulos incluidos"; exit 1; }
mkdir -p "$MINI/dev"
# Fake device nodes in the cpio archive, needed to open /dev/console as PID 1.
cat > "$STAGE/create_nodes.py" <<'PY'
import os,struct
from pathlib import Path
p=Path(os.environ['MINI'])
# produce a 070701 cpio with valid dev entries using a pure Python implementation
def entry(out, name, data=b'', mode=0o100644, rdev_major=0, rdev_minor=0, ino=1):
    name_b=name.encode()+b'\0'
    hdr=[ino,mode,0,0,1,0,len(data),0,0,rdev_major,rdev_minor,len(name_b),0]
    out.write(b'070701'+b''.join(('%08x'%x).encode() for x in hdr))
    out.write(name_b); out.write(b'\0'*((-110-len(name_b))%4))
    out.write(data); out.write(b'\0'*(-len(data)%4))
with open(os.environ['OUT_CPIO'],'wb') as out:
    ino=1
    for base, dirs, files in os.walk(p):
        for name in sorted(dirs+files):
            path=Path(base)/name
            rel=path.relative_to(p).as_posix()
            st=os.lstat(path)
            if path.is_symlink():
                data=os.readlink(path).encode(); mode=0o120777
            elif path.is_file():
                data=path.read_bytes(); mode=0o100755 if st.st_mode&0o111 else 0o100644
            else:
                data=b'';mode=0o40755
            entry(out,rel,data,mode,ino=ino);ino+=1
    entry(out,'dev/console',mode=0o020600,rdev_major=5,rdev_minor=1,ino=ino);ino+=1
    entry(out,'dev/null',mode=0o020666,rdev_major=1,rdev_minor=3,ino=ino);ino+=1
    entry(out,'TRAILER!!!',ino=ino)
PY
MINI="$MINI" OUT_CPIO="$STAGE/early.cpio" python3 "$STAGE/create_nodes.py"
zstd -T2 -3 "$STAGE/early.cpio" -o "$ISO/boot/early-initrd.cpio.zst"
echo "[TRIXNUX] Initramfs pequeño: $(du -h "$ISO/boot/early-initrd.cpio.zst" | cut -f1)"
# Keep the installed /usr userland on CD and page it in via SquashFS, not in RAM.
# Exclude ephemeral and container build data, not essential shared libraries.
mksquashfs / "$ISO/live/rootfs.squashfs" -noappend -comp xz -b 256K -processors 2 -wildcards -e \
  "proc/*" "sys/*" "dev/*" "run/*" "tmp/*" "root/*" "builds/*" \
  "var/cache/*" "var/lib/apt/lists/*" "var/log/*" "var/tmp/*" "boot/*" \
  "mnt/*" "media/*" "cdrom/*" "newroot/*" "initrd.img" "vmlinuz" "initrd.img.old" "vmlinuz.old"
test -s "$ISO/live/rootfs.squashfs"
echo "[TRIXNUX] SquashFS size: $(du -h "$ISO/live/rootfs.squashfs" | cut -f1)"
cat > "$ISO/boot/grub/grub.cfg" <<'GRUB'
set timeout=4
set default=0
menuentry "Trixnux OS (kernel propio C/ASM, SIN Linux)" {
    multiboot /boot/trixnux.bin
    module /boot/user.bin
}
menuentry "Trixnux UI QML 2.2.0 (modo compatible Linux)" {
    linux /boot/vmlinuz console=tty0 console=ttyS0,115200 rdinit=/init loglevel=4 nomodeset acpi=off pnpbios=off noapic nolapic nosmp
    initrd /boot/early-initrd.cpio.zst
}
menuentry "Trixnux UI QML 2.2.0 (diagnostico)" {
    linux /boot/vmlinuz console=tty0 console=ttyS0,115200 rdinit=/init loglevel=7 nomodeset acpi=off pnpbios=off noapic nolapic nosmp ignore_loglevel
    initrd /boot/early-initrd.cpio.zst
}
GRUB
grub-mkrescue -o "$OUT" "$ISO"
test -s "$OUT"
sha256sum "$OUT" > "$OUT.sha256"
ls -lh "$OUT"
