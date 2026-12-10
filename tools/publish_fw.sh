#!/bin/sh
# Publish the built firmware package under its version, so a download never lands on an older build and two packages
# are told apart by name. The version lives in app/app.h (APP_VERSION); bump it, build, publish.
#
#   tools/publish_fw.sh
#
# The package goes to the dev server's firmware directory (behind Cloudflare Access, so the same one-click from the
# browser) and to ~/Downloads on this host. A version already published with different bytes is refused: bump
# APP_VERSION instead of overwriting history.
set -e
cd "$(dirname "$0")/.."
V=$(sed -n 's/^#define APP_VERSION "\(.*\)"/\1/p' app/app.h)
[ -n "$V" ] || { echo "publish_fw: no APP_VERSION in app/app.h" >&2; exit 2; }
# The release package when there is one. The dev package's identity is the prefix + "00" (FM-1_7000), so
# publishing it under a version name tells a download a story the bytes do not tell: the device would come
# back reporting FM-1_7000, and the sha here would not be the sha of the release asset either.
PKG=app/build/perilcrosser-$V.fwsc
[ -f "$PKG" ] || PKG=app/build/perilcrosser.fwsc
[ -f "$PKG" ] || { echo "publish_fw: no package for $V - build it first (tools/build_fw.sh --release $V)" >&2; exit 2; }
SHA=$(sha256sum "$PKG" | cut -d' ' -f1)
IDENT=$(python3 -c 'import sys; sys.path.insert(0, "base/tools"); import fm1_install; print(fm1_install.product_of(open(sys.argv[1], "rb").read()))' "$PKG")
REV=$(git rev-parse --short HEAD)
DES="$HOME/emu-web/firmware"
NAME="PERILCROSSER-FM-1_v$V.fwsc"
SIZE=$(stat -c%s "$PKG")
mkdir -p "$DES" "$HOME/Downloads"
if [ -f "$DES/$NAME" ] && [ "$(sha256sum "$DES/$NAME" | cut -d' ' -f1)" != "$SHA" ]; then
    echo "publish_fw: $NAME is published already with other bytes - bump APP_VERSION in app/app.h" >&2
    exit 3
fi
for D in "$DES" "$HOME/Downloads"; do
    cp -f "$PKG" "$D/$NAME"
    printf '%s  %s\n' "$SHA" "$NAME" > "$D/$NAME.sha256"
done
if ! grep -q " $SHA " "$DES/versions.txt" 2>/dev/null; then
    printf '%-8s %s %s %s B  %s\n' "$V" "$SHA" "$REV" "$SIZE" "https://emu.perilcrosser.com/firmware/$NAME" >> "$DES/versions.txt"
fi
cat > "$DES/README.txt" <<EOF
PERILCROSSER for the FM-1 (M-VAVE FM-1, AC79) - version $V

  file       $NAME   ($SIZE B)
  package    $PKG
  identity   $IDENT
  commit     $REV
  sha256     $SHA

Install
  from the browser: Chrome or Edge, the FM-1 on USB, open the installer page, Install with this file.
  from a terminal:  python3 tools/fm1_install.py $NAME      (mido + python-rtmidi)

Every build is published under its own version; versions.txt lists them. A device can be told apart by the version in
the head of the PRACTICE screen, at the right of the subtitle row. Settings reset once after the store gained a version byte.
EOF
echo "published $NAME ($SIZE B, sha256 $SHA, commit $REV)"
echo "  https://emu.perilcrosser.com/firmware/$NAME"
echo "  ~/Downloads/$NAME"
