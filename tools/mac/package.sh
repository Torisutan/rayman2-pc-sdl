#!/bin/sh
# macOS package of the engine, for Intel and Apple silicon: rayman2-pc-sdl.app in a disk image. It holds the engine
# and SDL3; never game data or Ubisoft binaries.
#
#   tools/mac/package.sh VERSION BUILD_DIR SDL3_LIB OUT_DIR
#
# BUILD_DIR is a macOS build: BUILD_DIR/Release/Rayman2; SDL3_LIB the libSDL3.0.dylib it was built against. Both must
# hold x86_64 and arm64 and run on macOS 11 (CMAKE_OSX_ARCHITECTURES, CMAKE_OSX_DEPLOYMENT_TARGET; .github/workflows/macos.yml).
# The app is signed without a certificate ("ad hoc"), which Apple silicon asks of every program; it is not notarized:
# macOS refuses the first start until the player allows it (README.txt in the image).
# Writes OUT_DIR/rayman2-pc-sdl-VERSION-macos.dmg.
set -eu

[ $# -eq 4 ] || { sed -n '5p' "$0" | sed 's/^# *//' >&2; exit 2; }
VERSION=$1 BUILD=$2 SDL3=$3 OUT=$4
SRC=$(cd "$(dirname "$0")/../.." && pwd)
IMAGE=$OUT/image
APP=$IMAGE/rayman2-pc-sdl.app

for f in "$BUILD/Release/Rayman2" "$SDL3"; do
    [ "$(lipo -archs "$f" | tr ' ' '\n' | sort | xargs)" = "arm64 x86_64" ] || { echo "package.sh: $f is not for both processors" >&2; exit 1; }
    for m in $(vtool -show-build "$f" | awk '$1 == "minos" { print $2 }'); do
        [ "${m%%.*}" -le 11 ] || { echo "package.sh: $f needs macOS $m" >&2; exit 1; }
    done
done

rm -rf "$IMAGE"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Frameworks" "$APP/Contents/Resources"
cp "$BUILD/Release/Rayman2" "$APP/Contents/MacOS/Rayman2"
cp -L "$SDL3" "$APP/Contents/Frameworks/libSDL3.0.dylib"
strip -x "$APP/Contents/MacOS/Rayman2"
cp "$SRC/tools/linux/copyright" "$APP/Contents/Resources/copyright.txt"
mkdir "$APP/Contents/Resources/Skins"
cp "$BUILD/Release/Skins/darkrayman.r2skin" "$APP/Contents/Resources/Skins/"     # an app's SDL_GetBasePath
python3 "$SRC/tools/make_icon.py" "$APP/Contents/Resources/Rayman2.icns"
# CFBundleVersion takes numbers only: 0.9.0+git12.g1234567 -> 0.9.0
sed -e "s/@VERSION@/$VERSION/" -e "s/@NUMBER@/${VERSION%%+*}/" "$SRC/tools/mac/Info.plist.in" > "$APP/Contents/Info.plist"
plutil -lint -s "$APP/Contents/Info.plist"

# SDL3 out of the app, not out of the build machine's folders
for a in x86_64 arm64; do otool -arch $a -l "$APP/Contents/MacOS/Rayman2" | awk '$1 == "path" { print $2 }'; done | sort -u |
    while read -r p; do install_name_tool -delete_rpath "$p" "$APP/Contents/MacOS/Rayman2"; done
install_name_tool -add_rpath @executable_path/../Frameworks "$APP/Contents/MacOS/Rayman2"
if otool -L "$APP/Contents/MacOS/Rayman2" "$APP/Contents/Frameworks/libSDL3.0.dylib" | grep '^	' | grep -v '^	\(/usr/lib/\|/System/\|@rpath/libSDL3\)'; then
    echo "package.sh: needs a library no other Mac has" >&2; exit 1
fi

codesign --force --sign - --timestamp=none "$APP/Contents/Frameworks/libSDL3.0.dylib"
codesign --force --sign - --timestamp=none "$APP"
codesign --verify --strict --deep "$APP"

ln -s /Applications "$IMAGE/Applications"
sed "s/@VERSION@/$VERSION/" "$SRC/tools/mac/README.txt" > "$IMAGE/README.txt"
DMG=$OUT/rayman2-pc-sdl-$VERSION-macos.dmg
rm -f "$DMG"
hdiutil create -quiet -fs HFS+ -format UDZO -volname "rayman2-pc-sdl $VERSION" -srcfolder "$IMAGE" "$DMG"
rm -rf "$IMAGE"
shasum -a 256 "$DMG"
