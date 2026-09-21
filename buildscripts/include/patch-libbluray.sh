#!/bin/bash -e

script_dir="$(dirname "$0")"
. "$script_dir/apply-dependency-patch.sh"
patch_dir="$(cd "$script_dir/../patches" && pwd)"
for patch_file in "$patch_dir/libbluray-1.4.1-still-eof.patch" \
	"$patch_dir/libbluray-1.4.1-checked-seek.patch" \
	"$patch_dir/libbluray-1.4.1-menu-info.patch" \
	"$patch_dir/libbluray-1.4.1-bdj-pointer.patch"; do
	apply_dependency_patch libbluray "$1" "$patch_file"
done
