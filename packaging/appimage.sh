#!/bin/sh
# Packs a built dist/ into Trauma-<version>-x86_64.AppImage. Run ./build.sh first.
# System libraries (Wayland, fontconfig, Vulkan and so on) come from the host, as with dist/.
set -eu
[ $# = 1 ] || { echo "usage: packaging/appimage.sh VERSION" >&2; exit 2; }
version=$1
cd "$(dirname "$0")/.."
[ -x dist/trauma ] || { echo "Build it first, with ./build.sh" >&2; exit 1; }
tools=$PWD/.deps/appimage
app=$tools/Trauma.AppDir
mkdir -p "$tools"

fetch() { # url sha256 file
    [ -f "$tools/$3" ] && return
    curl -fL --proto '=https' -o "$tools/$3.part" "$1"
    echo "$2  $tools/$3.part" | sha256sum -c -
    mv "$tools/$3.part" "$tools/$3"
}
fetch https://github.com/AppImage/appimagetool/releases/download/1.9.1/appimagetool-x86_64.AppImage \
    ed4ce84f0d9caff66f50bcca6ff6f35aae54ce8135408b3fa33abfc3cb384eb0 appimagetool
fetch https://github.com/AppImage/type2-runtime/releases/download/20251108/runtime-x86_64 \
    2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d runtime
chmod +x "$tools/appimagetool"

rm -rf "$app"
mkdir -p "$app/usr/bin"
cp -a dist/trauma dist/trauma-engine dist/lib dist/llama dist/fonts "$app/usr/bin/"
cp assets/trauma.png "$app/trauma.png"
ln -s trauma.png "$app/.DirIcon"
cat > "$app/trauma.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=Trauma
Comment=Records, transcribes and summarises meetings on this computer
Exec=trauma
Icon=trauma
Categories=AudioVideo;Office;
EOF
cat > "$app/AppRun" <<'EOF'
#!/bin/sh
exec "$(dirname "$(readlink -f "$0")")/usr/bin/trauma" "$@"
EOF
chmod +x "$app/AppRun"

ARCH=x86_64 VERSION=$version APPIMAGE_EXTRACT_AND_RUN=1 \
    "$tools/appimagetool" --runtime-file "$tools/runtime" "$app" "Trauma-$version-x86_64.AppImage"
