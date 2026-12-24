#!/bin/sh
# Lee los ventiladores de la Firebat AM02. Uso: sudo sh fans.sh [LECTURAS]  (una cada 5 s)
set -eu
[ "$(id -u)" = 0 ] || { echo "correr con sudo" >&2; exit 1; }
n=${1:-1}
case $n in ''|*[!0-9]*|0) echo "uso: $0 [LECTURAS]" >&2; exit 2;; esac
# Las direcciones dependen de la placa y del firmware del EC.
placa=$(cat /sys/class/dmi/id/board_name) ec=$(cat /sys/class/dmi/id/ec_firmware_release)
[ "$placa/$ec" = "ARB19L-F/2.2" ] || { echo "placa $placa, EC $ec: mapa sin verificar" >&2; exit 1; }
# Una lectura por ACPI, para que la pagina del EC este mapeada.
for z in /sys/class/hwmon/hwmon*; do
	if [ "$(cat "$z/name")" = acpitz ]; then cat "$z/temp1_input" >/dev/null; fi
done
exec bpftrace -q --no-warnings "$(dirname "$0")/fans.bt" "$n"
