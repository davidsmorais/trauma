#!/bin/sh
# Builds Trauma into dist/. Needs Blood 0.0.26, Clang 19 or newer, curl, tar, unzip, and the
# development packages for Wayland, XCB, xkbcommon, FreeType, HarfBuzz and Fontconfig.
#
# Blood only accepts the headers of wgpu-native from /usr/local, so the first run asks for sudo to
# put them there.
set -eu
if [ "$(id -u)" = 0 ] && [ -n "${SUDO_USER:-}" ]; then
    echo "Run ./build.sh without sudo. It asks for your password itself if it needs it." >&2
    exit 1
fi
cd "$(dirname "$0")"
root=$PWD
deps=$root/.deps
for d in "$deps" dist; do
    [ ! -e "$d" ] || [ -w "$d" ] || {
        echo "You cannot write to $d, probably after a run with sudo. Fix it with:" >&2
        echo "  sudo chown -R $(id -un) .deps dist" >&2
        exit 1
    }
done
mkdir -p "$deps/get" dist/lib dist/llama

fetch() { # url sha256 file
    [ -f "$deps/get/$3" ] || curl -fL --proto '=https' -o "$deps/get/$3.part" "$1"
    [ -f "$deps/get/$3" ] || { echo "$2  $deps/get/$3.part" | sha256sum -c - && mv "$deps/get/$3.part" "$deps/get/$3"; }
}
fetch https://github.com/k2-fsa/sherpa-onnx/releases/download/v1.13.8/sherpa-onnx-v1.13.8-linux-x64-shared.tar.bz2 \
    c0bdb7907d3a74bba1d55d22bf4d9fa75586cf1530614ebe88a27b9118e015c4 sherpa.tar.bz2
fetch https://github.com/gfx-rs/wgpu-native/releases/download/v29.0.1.1/wgpu-linux-x86_64-release.zip \
    95a4d90c071005a98d03eab348beaa6b07e16eb00d1dcdb9f8348f75eb97ec5a wgpu.zip
fetch https://github.com/ggml-org/llama.cpp/releases/download/b13759/llama-b13759-bin-ubuntu-vulkan-x64.tar.gz \
    0dc442a5f2968debc1d2cb823c485ba93e603943af046d30ee0c214c50890282 llama.tar.gz

[ -d "$deps/sherpa" ] || { mkdir "$deps/sherpa"; tar -xjf "$deps/get/sherpa.tar.bz2" -C "$deps/sherpa" --strip 1; }
[ -d "$deps/wgpu" ] || unzip -q "$deps/get/wgpu.zip" -d "$deps/wgpu"
[ -x dist/llama/llama-server ] || tar -xzf "$deps/get/llama.tar.gz" -C dist/llama --strip 1

if [ ! -f /usr/local/include/webgpu/webgpu.h ] || [ ! -f /usr/local/lib/libwgpu_native.so ]; then
    as=""; [ "$(id -u)" = 0 ] || as=sudo
    $as mkdir -p /usr/local/include /usr/local/lib
    $as cp -r "$deps/wgpu/include/webgpu" /usr/local/include/
    $as cp "$deps/wgpu/lib/libwgpu_native.so" /usr/local/lib/
fi

clang=${CLANG:-$(command -v clang-19 || command -v clang)}
# The name must end in "clang" for Blood to recognise it.
cat > "$deps/trauma-clang" <<EOF
#!/bin/sh
# Blood probes with -v, where linker flags make Clang try to link nothing and fail.
[ "\$1" != -v ] || exec "$clang" "\$@"
exec "$clang" -DUI_LINUX_HAS_WGPU=1 -I"$deps/sherpa/include" -L"$deps/sherpa/lib" '-Wl,-rpath,\$ORIGIN/lib' "\$@"
EOF
chmod +x "$deps/trauma-clang"
export BLOOD_CC="$deps/trauma-clang"
# Any x86-64 machine from about 2013 on. Set BLOOD_CPU=generic for older ones.
blood build trauma.engine.main -o dist/trauma-engine
blood build trauma.app.main -o dist/trauma

cp "$deps/sherpa/lib/libonnxruntime.so" "$deps/sherpa/lib/libsherpa-onnx-c-api.so" "$deps/wgpu/lib/libwgpu_native.so" dist/lib/
rm -rf dist/fonts
cp -r assets/fonts dist/fonts
cp assets/trauma.png install.sh README.md dist/
echo "Built. Run dist/trauma, or dist/install.sh to add it to your applications."
