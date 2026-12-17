#!/usr/bin/env bash
# Hyde: Redhook — One-Click Apple Silicon Metal SM6 Playable Launcher (MacBook / DualSense / Xbox)
set -euo pipefail

UE_BIN="/Users/Shared/Epic Games/UE_5.9/Engine/Binaries/Mac/UnrealEditor"
PROJ="/Users/galahad/.invincible-app/projects/hyde/Hyde.uproject"

echo "Launching Hyde: Redhook (UE 5.9 Metal SM6 · Controller + Keyboard Ready)..."
echo "Controls: [WASD/LS] Move · [E/A] Interact/Drive/Arrest · [LMB/RT] Takedown/Scan · [Tab/View] Switch Killer<->Detective · [B/Y] Evidence Wall · [N/Menu] Redhook Ledger · [F8] Cycle Weather"
exec "$UE_BIN" "$PROJ" /Game/Maps/L_Redhook_Main -game -ResX=1600 -ResY=900 -Windowed -NoSplash "$@"
