#!/usr/bin/env bash
# SPDX-License-Identifier: LGPL-2.1-or-later
# Copyright (C) 2026 ostropunk and Artwine Bridge contributors
# Install Artwine Bridge from a release download (no compiler needed):
#   sudo ./install.sh              install to /usr/local
#   sudo ./install.sh --uninstall  remove it again
# PREFIX=/opt/artwine sudo -E ./install.sh installs somewhere else.
set -euo pipefail

HERE=$(cd "$(dirname "$(readlink -f "$0")")" && pwd)
PREFIX=${PREFIX:-/usr/local}
LIBDIR=$PREFIX/lib/artwine-bridge
BINDIR=$PREFIX/bin
DOCDIR=$PREFIX/share/doc/artwine-bridge
# udev only reads rules from /etc, /run and /usr/lib, never /usr/local.
RULE=/etc/udev/rules.d/70-artwine-arturia.rules

die() { echo "install.sh: $*" >&2; exit 1; }
# Never stop silently: name the line if any unexpected command fails.
trap 'rc=$?; echo "install.sh: stopped at line $LINENO (exit $rc); nothing more was installed. Please report this." >&2' ERR

[ "$(id -u)" = 0 ] || die "run it as root: sudo $0 $*"

if [ "${1:-}" = --uninstall ]; then
    rm -f "$BINDIR/artwine-bridge" "$RULE"
    rm -rf "$LIBDIR" "$DOCDIR"
    command -v udevadm >/dev/null && udevadm control --reload || true
    echo "Artwine Bridge removed from $PREFIX."
    echo "Bridged prefixes keep the bridge until you run 'artwine-bridge uninstall' (do that first next time)."
    exit 0
fi
[ $# -eq 0 ] || die "unknown option: $1 (use --uninstall or nothing)"

for f in build/libusb.dll build/artwine.so artwine-bridge udev/70-artwine-arturia.rules; do
    [ -f "$HERE/$f" ] || die "$f missing: run this from an unpacked release download (or run make first)"
done

# The Linux side needs libusb 1.0.27 or newer (libusb_init_context); for the two
# 1.0.30 functions it has its own fallbacks.
# awk reads the whole list: quitting early makes a long ldconfig list (Nobara: 178 KB)
# die of SIGPIPE, which pipefail turns into a silent exit.
lib=$(ldconfig -p 2>/dev/null | awk '/libusb-1\.0\.so\.0 .*x86-64/ && !lib {lib = $NF} END {print lib}')
if [ -z "$lib" ]; then
    die "libusb not found. Install it: Arch 'pacman -S libusb', Fedora/Nobara 'dnf install libusb1', Debian/Ubuntu 'apt install libusb-1.0-0'"
elif ! grep -q libusb_init_context "$(readlink -f "$lib")"; then
    die "your libusb ($lib) is older than 1.0.27; update your system or libusb first"
fi

install -Dm644 "$HERE/build/libusb.dll" "$LIBDIR/libusb.dll"
install -Dm755 "$HERE/build/artwine.so" "$LIBDIR/artwine.so"
install -Dm755 "$HERE/artwine-bridge"   "$BINDIR/artwine-bridge"
install -Dm644 "$HERE/udev/70-artwine-arturia.rules" "$RULE"
install -Dm644 "$HERE/README.md" "$DOCDIR/README.md"
[ -f "$HERE/LICENSE" ] && install -Dm644 "$HERE/LICENSE" "$DOCDIR/LICENSE"
[ -d "$HERE/docs" ] && install -Dm644 -t "$DOCDIR/docs" "$HERE"/docs/*.md

if command -v udevadm >/dev/null; then
    udevadm control --reload
    udevadm trigger --subsystem-match=usb --attr-match=idVendor=1c75 || true
fi

command -v artwine-bridge >/dev/null || echo "Note: $BINDIR is not in your PATH; run $BINDIR/artwine-bridge"
cat <<EOF
Artwine Bridge installed in $PREFIX.
Next, connect the device by USB and turn it on (if it was already connected, unplug and
replug it), then as your normal user (not sudo):
  artwine-bridge devices    # your Arturia device should say "ok"
  artwine-bridge install    # bridges the apps in ~/.wine
Then restart the Arturia app.
EOF
