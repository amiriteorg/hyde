#!/usr/bin/env bash
set -euo pipefail

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
UPROJECT="${PROJECT_ROOT}/Hyde.uproject"
UE_ROOT="${UE5_ROOT:-/Users/Shared/Epic Games/UE_5.9}"

echo "=== Hyde: Redhook — Unreal Engine 5.9 macOS / iPadOS Setup ==="
echo "Project : ${UPROJECT}"
echo "UE Root : ${UE_ROOT}"

if [[ ! -d "${UE_ROOT}" ]]; then
    echo ""
    echo "[!] Unreal Engine 5.9 was not found at: ${UE_ROOT}"
    echo "    1. Install Epic Games Launcher -> Unreal Engine -> Install 5.9 (enable iOS target platform)."
    echo "    2. Or export UE5_ROOT=\"/path/to/UE_5.9\" and re-run this script."
    exit 1
fi

GEN_SCRIPT="${UE_ROOT}/Engine/Build/BatchFiles/Mac/GenerateProjectFiles.sh"
BUILD_SCRIPT="${UE_ROOT}/Engine/Build/BatchFiles/Mac/Build.sh"
UAT_SCRIPT="${UE_ROOT}/Engine/Build/BatchFiles/RunUAT.sh"

echo "[1/3] Generating Xcode workspace for Hyde.uproject..."
"${GEN_SCRIPT}" -project="${UPROJECT}" -game

echo "[2/4] Building HydeEditor (Mac ARM64 Development)..."
"${BUILD_SCRIPT}" HydeEditor Mac Development -Project="${UPROJECT}" -WaitMutex -NoHotReload

EDITOR_CMD="${UE_ROOT}/Engine/Binaries/Mac/UnrealEditor-Cmd"
if [[ -x "${EDITOR_CMD}" && -d "${PROJECT_ROOT}/ArtSource/RedhookPBR" ]]; then
    echo "[3/4] Auto-importing CC0 2K PBR textures, HDRIs & props into /Game/ + creating L_Redhook_Main..."
    "${EDITOR_CMD}" "${UPROJECT}" -ExecutePythonScript="${PROJECT_ROOT}/Scripts/ue5_import_redhook.py" -AllowCommandletRendering -NoSound -Unattended -NoLogTimes || true
else
    echo "[3/4] Skipping auto-import (run Scripts/ue5_import_redhook.py inside UE 5.9 Editor)."
fi

echo "[4/4] Done! Open Hyde.uproject in Unreal Engine 5.9:"
echo "  open \"${UPROJECT}\""
echo ""
echo "To cook & deploy directly to a connected iPad Pro (M5):"
echo "  \"${UAT_SCRIPT}\" BuildCookRun -project=\"${UPROJECT}\" -platform=IOS -clientconfig=Development -cook -build -stage -pak -deploy -run"
