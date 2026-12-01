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
# The fixed landscape emulator viewport is 960×540; hold the UP button
# until Ran awards the first cell, then exercise the on-screen restart.
adb shell input swipe 100 390 100 390 2200
wait_log 'NEON_VAULT: cells=1'
adb shell input swipe 885 490 885 490 300
wait_log 'NEON_VAULT: cells=0'
