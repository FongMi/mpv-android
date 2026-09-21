#!/bin/bash

apply_dependency_patch() {
	local name=$1
	local directory=$2
	local patch_file=$3

	if patch --batch --forward --fuzz=0 --dry-run -d "$directory" -p1 < "$patch_file" >/dev/null 2>&1; then
		patch --batch --forward --fuzz=0 -d "$directory" -p1 < "$patch_file"
	elif ! patch --batch --reverse --fuzz=0 --dry-run -d "$directory" -p1 < "$patch_file" >/dev/null 2>&1; then
		echo "$name source does not match $patch_file." >&2
		exit 1
	fi
}
