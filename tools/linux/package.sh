#!/bin/sh
# Linux packages of the engine (32-bit x86): a .deb (Architecture i386) and an AppImage (i686).
# They hold the engine, its renderer module and the launcher; never game data or Ubisoft binaries.
#
#   tools/linux/package.sh VERSION BUILD_DIR OUT_DIR [deb] [appimage]
#
# BUILD_DIR is a Linux build (configure line in CMakeLists.txt): BUILD_DIR/Release/Rayman2 and
# BUILD_DIR/Release/DLL/GliGL3vf.so. The installed tree, in OUT_DIR/root:
#   usr/bin/rayman2-pc-sdl                      launcher (tools/linux/rayman2-pc-sdl.sh)
#   usr/lib/rayman2-pc-sdl/Rayman2              engine
#   usr/lib/rayman2-pc-sdl/DLL/GliGL3vf.so      OpenGL 3.3 renderer module (DEVIATIONS 22)
#   usr/share/{applications,metainfo,icons}     desktop entry, AppStream metadata, icon
# deb: needs dpkg-deb. appimage: needs $APPIMAGETOOL (appimagetool) and $APPIMAGE_RUNTIME (the
# type2 runtime-i686), and bundles the 32-bit libSDL3.so.0 ($SDL3_LIB, default the i386 multiarch
# one): most 64-bit systems do not have it. glibc and libGL are never bundled; they come from the
# system (32-bit).
set -eu

[ $# -ge 3 ] || { sed -n '5p' "$0" | sed 's/^# \{0,1\}//' >&2; exit 2; }
VERSION=$1
BUILD=$(readlink -f "$2")
OUT=$3
shift 3

ME=rayman2-pc-sdl
ID=io.github.torisutan.rayman2_pc_sdl
SRC=$(readlink -f "$(dirname "$0")/../..")
SDL3_LIB=${SDL3_LIB:-/usr/lib/i386-linux-gnu/libSDL3.so.0}

for f in "$BUILD/Release/Rayman2" "$BUILD/Release/DLL/GliGL3vf.so"; do
    [ -f "$f" ] || { echo "package.sh: $f not found (build first)" >&2; exit 1; }
done

mkdir -p "$OUT"
OUT=$(readlink -f "$OUT")
ROOT=$OUT/root
rm -rf "$ROOT"

# installed tree
install -D -m 755 "$SRC/tools/linux/$ME.sh" "$ROOT/usr/bin/$ME"
install -D -m 755 "$BUILD/Release/Rayman2" "$ROOT/usr/lib/$ME/Rayman2"
install -D -m 644 "$BUILD/Release/DLL/GliGL3vf.so" "$ROOT/usr/lib/$ME/DLL/GliGL3vf.so"
strip --strip-unneeded "$ROOT/usr/lib/$ME/Rayman2" "$ROOT/usr/lib/$ME/DLL/GliGL3vf.so"
install -D -m 644 "$SRC/tools/linux/$ID.desktop" "$ROOT/usr/share/applications/$ID.desktop"
install -D -m 644 "$SRC/tools/linux/$ID.metainfo.xml" "$ROOT/usr/share/metainfo/$ID.metainfo.xml"
mkdir -p "$ROOT/usr/share/icons/hicolor/256x256/apps"
python3 "$SRC/tools/make_icon.py" "$ROOT/usr/share/icons/hicolor/256x256/apps/$ID.png"
install -D -m 644 "$SRC/README.md" "$ROOT/usr/share/doc/$ME/README.md"
install -D -m 644 "$SRC/CHANGELOG.md" "$ROOT/usr/share/doc/$ME/CHANGELOG.md"

for target in "$@"; do
    case "$target" in
    deb)
        PKG=$OUT/deb
        rm -rf "$PKG"
        cp -a "$ROOT" "$PKG"
        mkdir -p "$PKG/DEBIAN"
        cat > "$PKG/DEBIAN/control" <<EOF
Package: $ME
Version: $VERSION
Architecture: i386
Maintainer: Torisutan <Torisutan@users.noreply.github.com>
Installed-Size: $(du -sk "$ROOT" | cut -f1)
Depends: libc6, libsdl3-0 (>= 3.2)
Suggests: innoextract, libnotify-bin
Section: games
Priority: optional
Homepage: https://github.com/Torisutan/rayman2-pc-sdl
Description: engine for Rayman 2: The Great Escape (no game data)
 A portable build of the Rayman 2 engine, made from a decompilation of the
 PC version, with SDL3 and an OpenGL 3.3 renderer. It plays the data of your
 own copy of the game: run "rayman2-pc-sdl --setup" with an installed game
 folder or the GOG offline installer (needs innoextract).
EOF
        dpkg-deb --root-owner-group --build "$PKG" "$OUT/${ME}_${VERSION}_i386.deb"
        rm -rf "$PKG"
        ;;
    appimage)
        : "${APPIMAGETOOL:?appimage needs APPIMAGETOOL}" "${APPIMAGE_RUNTIME:?appimage needs APPIMAGE_RUNTIME}"
        APPDIR=$OUT/AppDir
        rm -rf "$APPDIR"
        cp -a "$ROOT" "$APPDIR"
        install -m 644 "$(readlink -f "$SDL3_LIB")" "$APPDIR/usr/lib/libSDL3.so.0"
        cp "$ROOT/usr/share/applications/$ID.desktop" "$APPDIR/$ID.desktop"
        cp "$ROOT/usr/share/icons/hicolor/256x256/apps/$ID.png" "$APPDIR/$ID.png"
        # AppRun: the launcher, with the bundled SDL3 found first.
        cat > "$APPDIR/AppRun" <<'EOF'
#!/bin/sh
HERE=$(dirname "$(readlink -f "$0")")
export LD_LIBRARY_PATH="$HERE/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
exec "$HERE/usr/bin/rayman2-pc-sdl" "$@"
EOF
        chmod 755 "$APPDIR/AppRun"
        ARCH=i686 "$APPIMAGETOOL" --runtime-file "$APPIMAGE_RUNTIME" \
            "$APPDIR" "$OUT/$ME-$VERSION-i686.AppImage"
        rm -rf "$APPDIR"
        ;;
    *)
        echo "package.sh: unknown target $target (deb, appimage)" >&2
        exit 2 ;;
    esac
done
