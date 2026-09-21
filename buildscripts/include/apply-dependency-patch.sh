#!/bin/bash

applied_patch_count() (
	local directory=$1 count
	shift
	set -o pipefail

	# --forward prevents --batch from silently undoing --reverse on a partial patch.
	if patch --batch --reverse --forward --fuzz=0 --dry-run -d "$directory" -p1 < "$1" >/dev/null 2>&1; then
		echo 1
		return
	fi

	# Later patches can change earlier context. Check the longest applied prefix
	# as one diff so Git reverses the overlapping hunks in order.
	for ((count=$#; count>1; count--)); do
		if cat "${@:1:count}" | git -C "$directory" --git-dir=.git apply --reverse --check 2>/dev/null; then
			echo "$count"
			return
		fi
	done
	return 1
)

apply_dependency_patch() {
	local name=$1 directory=$2 patch_file count
	shift 2

	for patch_file; do
		if [ ! -s "$patch_file" ]; then
			echo "Missing or empty $name patch: $patch_file" >&2
			exit 1
		fi
	done

	while (( $# )); do
		if patch --batch --forward --fuzz=0 --dry-run -d "$directory" -p1 < "$1" >/dev/null 2>&1; then
			patch --batch --forward --fuzz=0 -d "$directory" -p1 < "$1" || return
			shift
		elif count=$(applied_patch_count "$directory" "$@"); then
			shift "$count"
		else
			echo "$name source does not match $1." >&2
			exit 1
		fi
	done
}
