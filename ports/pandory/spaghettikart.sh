#!/bin/sh
# SpaghettiKart launcher for Pandory DX. Lives in <card>/roms_pandory/scripts/; the game is in <card>/pandory/spaghettikart/.
BIN_NAME="Spaghettify"
GAME_DIR=""
for DIR in \
    "/media/usb0/pandory/spaghettikart" \
    "/media/sdcard/pandory/spaghettikart" \
    "/mnt/sdcard/pandory/spaghettikart" \
    "/media/mmcblk1p1/pandory/spaghettikart"
do
    if [ -x "${DIR}/${BIN_NAME}" ]; then GAME_DIR="$DIR"; break; fi
done
if [ -z "$GAME_DIR" ]; then echo "ERROR: Could not find ${BIN_NAME}" >&2; exit 1; fi
cd "$GAME_DIR" || exit 1
for GOV in /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor; do
    echo performance > "$GOV" 2>/dev/null
done
# Test build: everything is logged to spaghettikart.log in the game folder. An empty file named "nolog" there turns it off.
if [ -e "${GAME_DIR}/nolog" ]; then LOG=/dev/null; else LOG="${GAME_DIR}/spaghettikart.log"; fi
echo "governor: $(cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor 2>/dev/null), cpu $(cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq 2>/dev/null) of $(cat /sys/devices/system/cpu/cpu0/cpufreq/cpuinfo_max_freq 2>/dev/null) kHz, cores $(cat /sys/devices/system/cpu/online 2>/dev/null)" > "$LOG"
echo "stack limit: $(ulimit -s), $(grep -E 'MemAvailable|MemFree' /proc/meminfo 2>/dev/null | head -1)" >> "$LOG"
echo "data: $(ls -l mk64.o2r spaghetti.o2r 2>&1 | awk '{print $5, $NF}' | tr '\n' ' ')" >> "$LOG"
# Sound: the stock sound setup first, then the stock card. SDL's "default" can be busy and the game would be mute.
[ -x /usr/bin/av_config_hp.sh ] && /usr/bin/av_config_hp.sh --set-playback internal >/dev/null 2>&1
amixer cset name='Playback Path' 'HP' >/dev/null 2>&1
AUDIODEV=internal; export AUDIODEV
HOLD=""; for P in $(fuser /dev/snd/pcmC*p 2>/dev/null); do case "$P" in *[!0-9]*) continue;; esac; HOLD="$HOLD $P($(cat /proc/$P/comm 2>/dev/null))"; done
echo "audio: /tmp/alsa_device.cfg = $(cat /tmp/alsa_device.cfg 2>/dev/null), AUDIODEV=$AUDIODEV, card held by:${HOLD:- nobody}, mixer $(amixer cget name='Master Playback Volume' 2>/dev/null | sed -n 's/.*: values=//p')" >> "$LOG"
# SPAGHETTIKART_FRAMESKIP: pictures left out in a row when the game is late (0 = never, up to 4).
# SPAGHETTIKART_SCREENS=1 shows live pictures on the big trackside screens (slow).
# SPAGHETTIKART_PROFILE=1 logs where the time goes, every 60 frames.
set -- ./"$BIN_NAME" "$@"
HOME="$GAME_DIR" SHIP_HOME="$GAME_DIR" \
SPAGHETTIKART_FRAMESKIP="${SPAGHETTIKART_FRAMESKIP:-1}" \
SPAGHETTIKART_PROFILE=1 \
    "$@" >> "$LOG" 2>&1
EXIT_CODE=$?
echo "${BIN_NAME} exit code: $EXIT_CODE (128 + n: killed by signal n)" >> "$LOG"
[ "$EXIT_CODE" = 137 ] && dmesg 2>/dev/null | grep -iE "out of memory|killed process" | tail -3 >> "$LOG"
unset BIN_NAME GAME_DIR DIR GOV LOG HOLD P
exit "$EXIT_CODE"
