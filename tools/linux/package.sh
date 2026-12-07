#!/bin/sh
# Linux packages of the engine (32-bit x86): a .deb (Architecture i386), an AppImage (i686) and a
# tarball of the AppImage's folder (linux-i686.tar.xz). They hold the engine, its renderer module
# and the launcher; never game data or Ubisoft binaries.
#
#   tools/linux/package.sh VERSION BUILD_DIR OUT_DIR [deb] [appimage] [tarball]
#
# BUILD_DIR is a Linux build (configure line in CMakeLists.txt): BUILD_DIR/Release/Rayman2 and
# BUILD_DIR/Release/DLL/GliGL3vf.so. The installed tree, in OUT_DIR/root:
#   usr/bin/rayman2-pc-sdl                      launcher (tools/linux/rayman2-pc-sdl.sh)
#   usr/lib/rayman2-pc-sdl/Rayman2              engine
#   usr/lib/rayman2-pc-sdl/DLL/GliGL3vf.so      OpenGL 3.3 renderer module (DEVIATIONS 22)
#   usr/share/{applications,metainfo,icons}     desktop entry, AppStream metadata, icon
# deb: needs dpkg-deb. appimage: needs $APPIMAGETOOL (appimagetool) and $APPIMAGE_RUNTIME (the
# type2 runtime-i686) and $SDL3_LIB: the 32-bit libSDL3.so.0 it bundles (most 64-bit systems do
# not have one). That SDL3 must load its video and audio backends at run time (upstream's default,
# SDL_DEPS_SHARED) and link only the C runtime; a distribution build that links X11, Wayland,
# PipeWire, ... directly (Debian's) does not start where one of them is missing, so it is refused.
# glibc and libGL are never bundled; they come from the system (32-bit). tarball: needs $SDL3_LIB
# too. The AppImage and the tarball carry recomplauncher.json at their top (RecompLauncher).
set -eu

[ $# -ge 3 ] || { sed -n '6p' "$0" | sed 's/^# \{0,1\}//' >&2; exit 2; }
VERSION=$1
BUILD=$(readlink -f "$2")
OUT=$3
shift 3

ME=rayman2-pc-sdl
ID=io.github.torisutan.rayman2_pc_sdl
SRC=$(readlink -f "$(dirname "$0")/../..")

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
install -D -m 644 "$SRC/tools/linux/copyright" "$ROOT/usr/share/doc/$ME/copyright"

# The AppImage's folder in $OUT/AppDir: the installed tree, the bundled SDL3, AppRun, the
# desktop entry and icon at the top, and recomplauncher.json.
make_appdir() {
    : "${SDL3_LIB:?$1 needs SDL3_LIB}"
    extra=$(readelf -d "$SDL3_LIB" | sed -n 's/.*(NEEDED).*\[\(.*\)\]/\1/p' |
        grep -v -x -e 'libc\.so\.6' -e 'libm\.so\.6' -e 'libdl\.so\.2' -e 'libpthread\.so\.0' \
            -e 'librt\.so\.1' -e 'libgcc_s\.so\.1' -e 'ld-linux\.so\.2' || true)
    if [ -n "$extra" ]; then
        echo "package.sh: $SDL3_LIB links" $extra "directly; bundle an SDL3 built with SDL_DEPS_SHARED" >&2
        exit 1
    fi
    APPDIR=$OUT/AppDir
    rm -rf "$APPDIR"
    cp -a "$ROOT" "$APPDIR"
    install -m 644 "$(readlink -f "$SDL3_LIB")" "$APPDIR/usr/lib/libSDL3.so.0"
    strip --strip-unneeded "$APPDIR/usr/lib/libSDL3.so.0"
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
    install -m 644 "$SRC/recomplauncher.json" "$APPDIR/recomplauncher.json"
}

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
        make_appdir appimage
        ARCH=i686 "$APPIMAGETOOL" --runtime-file "$APPIMAGE_RUNTIME" \
            "$APPDIR" "$OUT/$ME-$VERSION-i686.AppImage"
        rm -rf "$APPDIR"
        ;;
    tarball)
        # the AppImage's folder as a plain folder, for a player or launcher that does not
        # run AppImages; AppRun starts it
        make_appdir tarball
        rm -rf "$OUT/$ME-$VERSION-linux-i686"
        mv "$APPDIR" "$OUT/$ME-$VERSION-linux-i686"
        tar -C "$OUT" -cJf "$OUT/$ME-$VERSION-linux-i686.tar.xz" "$ME-$VERSION-linux-i686"
        rm -rf "$OUT/$ME-$VERSION-linux-i686"
        ;;
    *)
        echo "package.sh: unknown target $target (deb, appimage, tarball)" >&2
        exit 2 ;;
    esac
done
