#!/usr/bin/env bash
set -euo pipefail
if [[ $# != 1 ]]; then printf 'Usage: %s <game.apk>\n' "$0" >&2; exit 2; fi
app=dev.ran.neonvault
cleanup() {
    adb shell am force-stop "$app" >/dev/null 2>&1 || true
    adb shell wm size reset >/dev/null 2>&1 || true
}
trap cleanup EXIT
adb install -r "$1"
adb shell wm size 540x960
adb shell input keyevent 82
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
        detail=$(printf '%s' "$log" | tail -c 4000)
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
# Let the launch animation finish and the activity receive touch focus.
sleep 2
adb shell input touchscreen swipe "$up_x" "$up_y" "$up_x" "$up_y" 5500
wait_log 'NEON_VAULT: cells=1'
adb shell input touchscreen swipe "$restart_x" "$restart_y" "$restart_x" "$restart_y" 1000
wait_log 'NEON_VAULT: cells=0'
