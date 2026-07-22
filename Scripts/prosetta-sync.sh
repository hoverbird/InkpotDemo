#!/usr/bin/env bash

set -euo pipefail

REPOSITORY_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
UNREAL_ROOT="$REPOSITORY_ROOT/InkpotDemo"
TOOL_DLL="$REPOSITORY_ROOT/Tools/ProsettaSync/publish/Prosetta.SyncTool.dll"
CONFIG_DIR="$UNREAL_ROOT/Saved/ProsettaSync"
CONFIG_PATH="$CONFIG_DIR/prosetta-sync.config.json"
MIRROR_PATH="$UNREAL_ROOT/Saved/Prosetta"
UNREAL_PROJECT_PATH="$UNREAL_ROOT/InkpotDemo.uproject"
BASE_URL="${PROSETTA_BASE_URL:-https://app.prosetta.dev}"
PROJECT_ID="${PROSETTA_PROJECT_ID:-}"
TOKEN="${PROSETTA_PROJECT_TOKEN:-}"

cache_path() {
  local key="${PROJECT_ID:-default}"
  if [[ -z "$PROJECT_ID" && -f "$CONFIG_PATH" ]]; then
    key="$(python3 - "$CONFIG_PATH" <<'PY'
import json
import sys
with open(sys.argv[1], encoding="utf-8") as config_file:
    config = json.load(config_file)
print(config.get("projectId") or config.get("projectIdentifier") or "default")
PY
)"
  fi
  key="${key//[^A-Za-z0-9._-]/_}"
  case "$(uname -s)" in
    Darwin) printf '%s\n' "$HOME/Library/Application Support/Prosetta/SyncTool/cache/$key" ;;
    *) printf '%s\n' "${XDG_CACHE_HOME:-$HOME/.cache}/Prosetta/SyncTool/cache/$key" ;;
  esac
}

usage() {
  cat <<'EOF'
Usage:
  ./Scripts/prosetta-sync.sh init
  ./Scripts/prosetta-sync.sh sync [--repair] [--snapshot] [--no-mirror] [--json]
  ./Scripts/prosetta-sync.sh verify [--json]
  ./Scripts/prosetta-sync.sh whoami [--json]
  ./Scripts/prosetta-sync.sh config get|set|clear ...

The wrapper stores its config and mirror inside InkpotDemo/Saved/ and invokes
the bundled Prosetta.SyncTool; it never asks Unreal to compile Ink.
EOF
}

ensure_tool() {
  [[ -f "$TOOL_DLL" ]] || { echo "Missing published Prosetta sync tool: $TOOL_DLL" >&2; exit 1; }
}

bootstrap_config() {
  mkdir -p "$CONFIG_DIR"
  if [[ -n "$PROJECT_ID" ]]; then
    dotnet "$TOOL_DLL" config set project-id "$PROJECT_ID" --config "$CONFIG_PATH" >/dev/null
  fi
  dotnet "$TOOL_DLL" config set base-url "$BASE_URL" --config "$CONFIG_PATH" >/dev/null
  dotnet "$TOOL_DLL" config set cache "$(cache_path)" --config "$CONFIG_PATH" >/dev/null
  dotnet "$TOOL_DLL" config set unreal-project "$UNREAL_PROJECT_PATH" --config "$CONFIG_PATH" >/dev/null
  dotnet "$TOOL_DLL" config set mirror "$MIRROR_PATH" --config "$CONFIG_PATH" >/dev/null
}

run_init() {
  [[ -n "$TOKEN" ]] || { echo "PROSETTA_PROJECT_TOKEN is required for init." >&2; exit 1; }
  bootstrap_config
  dotnet "$TOOL_DLL" init --base-url "$BASE_URL" --token "$TOKEN" --cache "$(cache_path)" \
    --unreal-project "$UNREAL_PROJECT_PATH" --mirror "$MIRROR_PATH" --config "$CONFIG_PATH"
  bootstrap_config
}

run_passthrough() {
  local command="$1"
  shift
  bootstrap_config
  local args=("$command" "--config" "$CONFIG_PATH")
  [[ -n "$TOKEN" && "$command" != config ]] && args+=("--token" "$TOKEN")
  args+=("$@")
  dotnet "$TOOL_DLL" "${args[@]}"
}

main() {
  ensure_tool
  local command="${1:-help}"
  [[ $# -gt 0 ]] && shift
  case "$command" in
    help|-h|--help) usage ;;
    init) run_init ;;
    sync|verify|whoami|config) run_passthrough "$command" "$@" ;;
    *) echo "Unknown command: $command" >&2; usage >&2; exit 2 ;;
  esac
}

main "$@"
