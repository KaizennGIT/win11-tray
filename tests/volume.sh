#!/bin/sh
# Private PulseAudio with two fake outputs; does not touch your real audio.
# Usage: tests/volume.sh [path to volumecheck]
set -e
dir=$(mktemp -d)
export XDG_RUNTIME_DIR="$dir" HOME="$dir" PULSE_SERVER="unix:$dir/sock" START_PULSE="$dir/start.sh"
cat > "$START_PULSE" <<INNER
pulseaudio -n --daemonize=yes --exit-idle-time=-1 \
  -L "module-native-protocol-unix socket=$dir/sock" \
  -L "module-null-sink sink_name=first sink_properties=device.description=First" \
  -L "module-null-sink sink_name=second sink_properties=device.description=Second" \
  -L "module-remap-source master=first.monitor source_name=mic1 source_properties=device.description=Mic1" \
  -L "module-remap-source master=first.monitor source_name=mic2 source_properties=device.description=Mic2"
INNER
trap 'pulseaudio -k 2>/dev/null; rm -rf "$dir"' EXIT
sh "$START_PULSE"
pactl set-default-sink first
pactl set-default-source mic1
"${1:-build/volumecheck}"
