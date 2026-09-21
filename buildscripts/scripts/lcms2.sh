#!/bin/bash -e

. ../../include/path.sh

build=_build$ndk_suffix

case "$1" in
	build) ;;
	clean) rm -rf "$build"; exit 0 ;;
	*) exit 255 ;;
esac

unset CC CXX
meson setup "$build" --cross-file "$prefix_dir/crossfile.txt" \
	-Dtests=disabled -Djpeg=disabled -Dtiff=disabled
ninja -C "$build" -j"$cores"
DESTDIR="$prefix_dir" ninja -C "$build" install
"${INSTALL:-install}" -Dm644 LICENSE "$prefix_dir/share/licenses/lcms2/LICENSE"
