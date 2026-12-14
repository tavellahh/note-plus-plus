#!/bin/bash
#
# Note++ - builds the downloadable application for a GitHub release.
#
#   ./package-release.sh
#
# Produces dist/Note++-<version>-macOS-universal.zip: one application for
# Apple silicon and Intel Macs, Qt included, signed ad-hoc (the release is not
# notarized, see the README).
#
# Homebrew's Qt only has Apple silicon code, so this uses Qt from qt.io, which
# has both. Install it once (about 1.7 GB):
#   python3 -m venv /tmp/aqt && /tmp/aqt/bin/pip install aqtinstall
#   /tmp/aqt/bin/aqt install-qt mac desktop 6.12.1 clang_64 -m qt5compat -O ~/Developer/Qt
# and point QT_UNIVERSAL at it if it lives somewhere else.
#
set -e
cd "$(dirname "$0")"

QT="${QT_UNIVERSAL:-$HOME/Developer/Qt/6.12.1/macos}"
if [ ! -x "$QT/bin/macdeployqt" ]; then
  echo "error: no universal Qt at $QT (see the top of this script)" >&2
  exit 1
fi
MINIMUM_MACOS=14.4   # what this Qt needs
LSREGISTER=/System/Library/Frameworks/CoreServices.framework/Frameworks/LaunchServices.framework/Support/lsregister
VERSION="$(sed -n 's/^ *VERSION \([0-9.]*\)$/\1/p' CMakeLists.txt | head -1)"
BUILD="build-universal"
STAGE="$BUILD/release"
APP="$STAGE/Note++.app"
ZIP="dist/Note++-$VERSION-macOS-universal.zip"

echo "==> Building Note++ $VERSION"
cmake -S . -B "$BUILD" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$QT" \
  -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" -DCMAKE_OSX_DEPLOYMENT_TARGET=$MINIMUM_MACOS > /dev/null
# Themes renamed or removed must not linger in the bundle.
[ -d "$BUILD/src/Note++.app/Contents/Resources/themes" ] && mv "$BUILD/src/Note++.app/Contents/Resources/themes" "$HOME/.Trash/Note++ themes $(date +%s)"
cmake --build "$BUILD" --parallel

echo "==> Bundling Qt"
mkdir -p "$STAGE" dist
# Start from a clean copy: an old bundle goes to the Trash, not next to the new one.
[ -d "$APP" ] && mv "$APP" "$HOME/.Trash/Note++ release $(date +%s).app"
ditto "$BUILD/src/Note++.app" "$APP"
"$QT/bin/macdeployqt" "$APP" -always-overwrite > /dev/null
xattr -cr "$APP"
codesign --force --deep --sign - "$APP"
codesign --verify --deep --strict "$APP"

echo "==> Checking that nothing points outside the application"
if find "$APP" -type f -perm -u+x -exec otool -L {} \; 2>/dev/null | grep -qE "/opt/homebrew|$QT"; then
  echo "error: the application still depends on files outside it" >&2
  exit 1
fi

# Keep this copy out of "Open With": only the installed application should be there.
"$LSREGISTER" -u "$PWD/$APP" 2>/dev/null || true
"$LSREGISTER" -u "$PWD/$BUILD/src/Note++.app" 2>/dev/null || true

echo "==> Checking that every program in it runs on both kinds of Mac"
while IFS= read -r binary; do
  if file "$binary" | grep -q "Mach-O" && ! lipo "$binary" -verify_arch arm64 x86_64 2>/dev/null; then
    echo "error: $binary is not universal" >&2
    exit 1
  fi
done < <(find "$APP" -type f \( -perm -u+x -o -name "*.dylib" \))

echo "==> Packing"
ditto -c -k --keepParent "$APP" "$ZIP"
shasum -a 256 "$ZIP"
echo "==> Done: $ZIP"
