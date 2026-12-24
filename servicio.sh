#!/bin/sh
# Publica los ventiladores en /run/am02-fans/fans.json cada 5 s (am02-fans.service).
set -eu
umask 022
AQUI=/usr/local/lib/am02-fans
OUT=${RUNTIME_DIRECTORY:?}/fans.json
placa=$(cat /sys/class/dmi/id/board_name) ec=$(cat /sys/class/dmi/id/ec_firmware_release)
[ "$placa/$ec" = "ARB19L-F/2.2" ] || { echo "placa $placa, EC $ec: mapa sin verificar" >&2; exit 78; }
# Una lectura por ACPI, para que la pagina del EC este mapeada.
for z in /sys/class/hwmon/hwmon*; do
	if [ "$(cat "$z/name")" = acpitz ]; then cat "$z/temp1_input" >/dev/null; fi
done
bpftrace -q -B line --no-warnings "$AQUI/fans.bt" 0 | while IFS= read -r l; do
	case $l in
	'{"fan1_rpm":'*'}')
		printf '{"ts":%s,%s\n' "$(date +%s)" "${l#?}" >"$OUT.tmp"
		mv "$OUT.tmp" "$OUT" ;;
	?*) echo "$l" >&2 ;;
	esac
done
