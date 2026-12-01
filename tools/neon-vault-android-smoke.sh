#!/usr/bin/env bash
set -euo pipefail
if [[ $# != 1 ]]; then printf 'Usage: %s <game.apk>\n' "$0" >&2; exit 2; fi
app=dev.ran.neonvault
immersive=$(adb shell settings get secure immersive_mode_confirmations | tr -d '\r')
cleanup() {
    adb shell am force-stop "$app" >/dev/null 2>&1 || true
    adb shell wm size reset >/dev/null 2>&1 || true
    if [[ $immersive == null ]]; then
        adb shell settings delete secure immersive_mode_confirmations >/dev/null 2>&1 || true
    else
        adb shell settings put secure immersive_mode_confirmations "$immersive" >/dev/null 2>&1 || true
    fi
}
trap cleanup EXIT
adb install -r "$1"
adb shell wm size 540x960
adb shell input keyevent 82
# A fresh emulator shows the system's first-use fullscreen tutorial on top
# of the game. Acknowledge it before launch, then restore the setting on exit.
adb shell settings put secure immersive_mode_confirmations confirmed
adb logcat -c
adb shell am start -W -n "$app/.VaultActivity"

wait_log() {
    for ((i=0; i<30; ++i)); do
        local log
        log=$(adb logcat -d -s 'raylib:I' 'AndroidRuntime:E')
        if [[ $log == *"$1"* ]]; then printf '%s\n' "$1"; return 0; fi
        if [[ $log == *'FATAL EXCEPTION'* ]]; then break; fi
        sleep 1
    done
    printf '%s\nMissing Android game log: %s\n' "$log" "$1" >&2
    if [[ ${GITHUB_ACTIONS:-} == true ]]; then
        local detail
        detail=$( { adb shell dumpsys window | grep -E 'mCurrentFocus=|mFocusedApp=' || true; printf '%s\n' "$log" | grep -F NEON_VAULT | tail -20; } )
        detail=${detail//%/%25}
        detail=${detail//$'\r'/%0D}
        detail=${detail//$'\n'/%0A}
        printf '::error title=Missing Android game log (%s)::%s\n' "$1" "$detail"
    fi
    return 1
}
wait_log 'NEON_VAULT: first frame; tracks=2'
# Read the centers of the controls from the rendered viewport rather than
# hard-coding coordinates that vary with the Android window insets.
controls=$(adb logcat -d -s 'raylib:I' | sed -nE 's/.* up=([0-9]+),([0-9]+) restart=([0-9]+),([0-9]+).*/\1 \2 \3 \4/p')
read -r up_x up_y restart_x restart_y <<< "$controls"
# Inject DOWN and UP separately: `input swipe` floods the native event loop
# with MOVE events even without movement, and the game can miss the held state.
# Keep the press held until the actual simulation reports the input result.
sleep 2
adb shell dumpsys window | grep -E 'mCurrentFocus=|mFocusedApp=' || true
press_until() {
    local x=$1 y=$2 event=$3 status=0
    adb shell input touchscreen motionevent DOWN "$x" "$y"
    wait_log "$event" || status=$?
    adb shell input touchscreen motionevent UP "$x" "$y"
    return "$status"
}
press_until "$up_x" "$up_y" 'NEON_VAULT: cells=1'
press_until "$restart_x" "$restart_y" 'NEON_VAULT: cells=0'
