#!/bin/sh
set -eu

export PATH="$PATH:$HOME/.cargo/bin"
cd "$PROJECT_DIR/../../src/citiesbox-rs"

cargo_target_dir="$TARGET_TEMP_DIR/citiesbox-cargo"
mkdir -p "$DERIVED_FILE_DIR"
staging="$(mktemp -d "$DERIVED_FILE_DIR/citiesbox-rust.XXXXXX")"
trap 'rm -rf "$staging"' EXIT

set --
for arch in $ARCHS; do
    case "$arch" in
        arm64) target=aarch64-apple-darwin ;;
        x86_64) target=x86_64-apple-darwin ;;
        *) echo "Unsupported Rust architecture: $arch" >&2; exit 1 ;;
    esac

    cargo build --locked --release --target "$target" --target-dir "$cargo_target_dir"
    set -- "$@" "$cargo_target_dir/$target/release/libcitiesbox_rs.a"
done

case "$#" in
    0) echo "Xcode did not specify an architecture for citiesbox-rs." >&2; exit 1 ;;
    1) cp "$1" "$staging/libcitiesbox_rs.a" ;;
    *) xcrun lipo -create "$@" -output "$staging/libcitiesbox_rs.a" ;;
esac

cxxbridge src/citymap/mod.rs > "$staging/rs-citymap.cpp"
cxxbridge src/citymap/mod.rs --header > "$staging/rs-citymap.h"
cxxbridge src/images.rs > "$staging/rs-images.cpp"
cxxbridge src/images.rs --header > "$staging/rs-images.h"

# Keep timestamps stable when Cargo and cxxbridge produce identical outputs.
for output in libcitiesbox_rs.a rs-citymap.cpp rs-citymap.h rs-images.cpp rs-images.h; do
    if ! cmp -s "$staging/$output" "$DERIVED_FILE_DIR/$output"; then
        mv -f "$staging/$output" "$DERIVED_FILE_DIR/$output"
    fi
done
