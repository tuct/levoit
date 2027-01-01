#!/usr/bin/env bash
# Records one capture with the UART listener into devices/<model>/uart/listener/.
#
#   tools/uart-listener/record.sh <model> <name> [--device <IP>] [--port <serial port>]
#   tools/uart-listener/record.sh levoit-vital200s cold_boot
#
# The capture goes to devices/<model>/uart/listener/<name>.txt. The raw log
# goes to tools/uart-listener/logs/, which git ignores: it holds the host name
# and IP address of the listener. An existing capture is never overwritten.
# The Python must have ESPHome: $ESPHOME_PYTHON if set, else python3 or python.
set -euo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
repo="$(cd "$here/../.." && pwd)"
[ $# -ge 2 ] || { sed -n '2,10p' "$0"; exit 2; }
model="$1"; name="$2"; shift 2
device="OTA"; port=""
while [ $# -gt 0 ]; do
    case "$1" in
        --device) device="$2"; shift 2 ;;
        --port) port="$2"; shift 2 ;;
        *) echo "Unknown option: $1" >&2; exit 2 ;;
    esac
done

[[ "$name" =~ ^[A-Za-z0-9_-]+$ ]] || { echo "Use only letters, digits, '-' and '_' in the name." >&2; exit 2; }
[ -d "$repo/devices/$model" ] || { echo "There is no folder devices/$model." >&2; exit 2; }
out="$repo/devices/$model/uart/listener/$name.txt"
raw="$here/logs/$model-$name.log"
for f in "$out" "$raw"; do
    [ ! -e "$f" ] || { echo "$f exists. Use another name, or move the file first." >&2; exit 2; }
done

python="${ESPHOME_PYTHON:-}"
if [ -z "$python" ]; then
    for p in python3 python; do
        if command -v "$p" >/dev/null && "$p" -c "import esphome" 2>/dev/null; then python="$p"; break; fi
    done
fi
[ -n "$python" ] || { echo "No Python with ESPHome found. Set ESPHOME_PYTHON to one." >&2; exit 2; }
echo "Python: $python (ESPHome $("$python" -c 'import esphome.const as c; print(c.__version__)'))"

mkdir -p "$(dirname "$out")" "$here/logs"
if [ -n "$port" ]; then src=(--port "$port"); else src=(--esphome "$here/uart-listener.yaml" --device "$device"); fi
exec "$python" "$here/record.py" "${src[@]}" --raw-log "$raw" --title "$model $name" "$out"
