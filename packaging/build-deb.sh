#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
VERSION="${VERSION:-1.0.0}"
ARCH="$(dpkg --print-architecture)"
ROOT="$(pwd)"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
STAGE="$WORK/stage"

make clean
make
make install DESTDIR="$STAGE" PREFIX=/usr
strip "$STAGE/usr/bin/qstm"
mv "$STAGE/usr/share/doc/qstm/LICENSE" "$STAGE/usr/share/doc/qstm/copyright"

mkdir -p "$WORK/debian" "$STAGE/DEBIAN" "$ROOT/dist"
printf 'Source: qstm\n\nPackage: qstm\nArchitecture: any\n' > "$WORK/debian/control"
DEPS="$(cd "$WORK" && dpkg-shlibdeps -O stage/usr/bin/qstm | sed -n 's/^shlibs:Depends=//p')"

cat > "$STAGE/DEBIAN/control" <<CTL
Package: qstm
Version: $VERSION
Architecture: $ARCH
Maintainer: QSBSD <quardinimus@gmail.com>
Homepage: https://github.com/QSBSD/QSTM
Depends: $DEPS, fonts-dejavu-core
Section: admin
Priority: optional
Description: Minimalist task manager for X11
CTL

chmod -R u=rwX,go=rX "$STAGE"
dpkg-deb --root-owner-group --build "$STAGE" "$ROOT/dist/qstm_${VERSION}_${ARCH}.deb"
cp "$STAGE/usr/bin/qstm" "$ROOT/dist/QSTM-linux-$ARCH"
