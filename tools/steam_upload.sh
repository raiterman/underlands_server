#!/bin/zsh
# Uploads Bonk Worlds (App ID 1794310) playable builds to Steam via SteamCMD.
# Usage: STEAM_USER=your_steamworks_username tools/steam_upload.sh
set -e
cd "${0:A:h}/.."

if ! command -v steamcmd >/dev/null 2>&1; then
  echo "steamcmd not found. Install with: brew install --cask steamcmd"
  exit 1
fi

USER_NAME="${STEAM_USER:-}"
if [[ -z "$USER_NAME" ]]; then
  echo "Set STEAM_USER=<your_steamworks_username> before running."
  exit 1
fi

mkdir -p steam_build/output
echo "Uploading Bonk Worlds (App ID 1794310) to SteamPipe as $USER_NAME..."
steamcmd +login "$USER_NAME" +run_app_build "$PWD/steam_build/app_build_1794310.vdf" +quit
