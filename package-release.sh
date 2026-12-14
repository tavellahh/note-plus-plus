#!/bin/bash
#
# Note++ - builds the downloadable application for a GitHub release.
#
#   ./package-release.sh
#
# Produces dist/Note++-<version>-macOS-arm64.zip with the application, Qt
# included, signed ad-hoc (the release is not notarized, see the README).
#
set -e
cd "$(dirname "$0")"

QT="$(brew --prefix qt)"
VERSION="$(sed -n 's/^ *VERSION \([0-9.]*\)$/\1/p' CMakeLists.txt | head -1)"
STAGE="build/release"
APP="$STAGE/Note++.app"
ZIP="dist/Note++-$VERSION-macOS-arm64.zip"

echo "==> Building Note++ $VERSION"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$QT" > /dev/null
cmake --build build --parallel

echo "==> Bundling Qt"
mkdir -p "$STAGE" dist
ditto "build/src/Note++.app" "$APP.new"
[ -d "$APP" ] && mv "$APP" "$STAGE/previous-$(date +%s).app"
mv "$APP.new" "$APP"
"$QT/bin/macdeployqt" "$APP" -always-overwrite > /dev/null
xattr -cr "$APP"
codesign --force --deep --sign - "$APP"
codesign --verify --deep --strict "$APP"

echo "==> Checking that nothing points outside the application"
if find "$APP" -type f -perm -u+x -exec otool -L {} \; 2>/dev/null | grep -q "/opt/homebrew"; then
  echo "error: the application still depends on Homebrew" >&2
  exit 1
fi

echo "==> Packing"
ditto -c -k --keepParent "$APP" "$ZIP"
shasum -a 256 "$ZIP"
echo "==> Done: $ZIP"
