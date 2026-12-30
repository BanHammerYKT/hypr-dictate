#!/usr/bin/env bash
# hypr-dictate one-shot installer.
# Clones the repo into a temporary directory, runs dictate --setup from there
# (builds tinyasr-cli, installs dictate to ~/.local/bin, downloads the models),
# then removes the temporary checkout — after installation nothing is left behind.
#
# Usage:
#   curl -fsSL https://raw.githubusercontent.com/BanHammerYKT/hypr-dictate/main/install.sh | bash
set -euo pipefail

repo=${DICTATE_REPO:-https://github.com/BanHammerYKT/hypr-dictate.git}
command -v git >/dev/null 2>&1 || { echo "git is required" >&2; exit 1; }

tmp=$(mktemp -d /tmp/hypr-dictate.XXXXXX)
trap 'rm -rf "$tmp"' EXIT

git clone --depth 1 "$repo" "$tmp/repo" || { echo "clone failed: $repo" >&2; exit 1; }
"$tmp/repo/dictate" --setup
