#!/bin/bash
#
# Note++ - builds the application and installs it into /Applications.
#
#   ./install-macos.sh            build, install and launch
#   ./install-macos.sh --no-run   build and install only
#
# Needs Qt 6, CMake and Ninja from Homebrew: brew install qt cmake ninja
#
set -e
cd "$(dirname "$0")"

QT="$(brew --prefix qt)"
APP_BUILT="build/src/Note++.app"
APP_INSTALLED="/Applications/Note++.app"

echo "==> Configuring"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$QT" > /dev/null

echo "==> Building"
cmake --build build --parallel

echo "==> Bundling Qt into the application"
"$QT/bin/macdeployqt" "$APP_BUILT" -always-overwrite > /dev/null

echo "==> Installing into /Applications"
osascript -e 'tell application id "com.tavella.noteplusplus" to quit' 2>/dev/null || true
sleep 1
rm -rf "$APP_INSTALLED"
cp -R "$APP_BUILT" "$APP_INSTALLED"
xattr -cr "$APP_INSTALLED"

# A local Apple Development certificate if there is one, ad-hoc otherwise.
IDENTITY="$(security find-identity -v -p codesigning 2>/dev/null | awk -F'"' '/Apple Development/ {print $2; exit}')"
if [ -n "$IDENTITY" ]; then
  codesign --force --deep --sign "$IDENTITY" "$APP_INSTALLED"
  echo "    signed with: $IDENTITY"
else
  codesign --force --deep --sign - "$APP_INSTALLED"
  echo "    signed ad-hoc"
fi

# Only the installed copy should appear in "Open With", not the one in build/.
LSREGISTER=/System/Library/Frameworks/CoreServices.framework/Frameworks/LaunchServices.framework/Support/lsregister
"$LSREGISTER" -u "$PWD/$APP_BUILT" 2>/dev/null || true
"$LSREGISTER" -f "$APP_INSTALLED" 2>/dev/null || true

echo "==> Done: $APP_INSTALLED"
if [ "$1" != "--no-run" ]; then
  open -g -a "$APP_INSTALLED"
  echo "==> Launched in the background"
fi
