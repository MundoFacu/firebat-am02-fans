#!/bin/sh
# Vuelca los 4 KB de la pagina del EC 6 veces: 10 s en reposo, 25 s con carga
# (2 hilos, con tope de tiempo propio) y 25 s enfriando.
# Uso: sudo sh captura-pagina.sh
set -eu
[ "$(id -u)" = 0 ] || { echo "correr con sudo" >&2; exit 1; }
BT=$(dirname "$0")/ec-pagina.bt
SALIDA=$(mktemp -d /var/tmp/ecpagina-XXXXXX)
chmod 755 "$SALIDA"
echo "guardando en $SALIDA (1 minuto)"

# Una lectura de temperatura por ACPI, para que la pagina este mapeada.
for z in /sys/class/hwmon/hwmon*; do
	if [ "$(cat "$z/name")" = acpitz ]; then cat "$z/temp1_input" >/dev/null; fi
done

BPFTRACE_MAX_MAP_KEYS=65536 bpftrace -f json -o "$SALIDA/volcado.json" \
	"$BT" 6 >"$SALIDA/error.txt" 2>&1 &
pid=$!
sleep 10
if ! kill -0 "$pid" 2>/dev/null; then
	echo "bpftrace termino antes de tiempo:"
	cat "$SALIDA/error.txt" "$SALIDA/volcado.json" 2>/dev/null | head -20
	exit 1
fi
echo "carga con 2 hilos, 25 s"
timeout 25 sh -c 'while :; do :; done' &
timeout 25 sh -c 'while :; do :; done' &
wait "$pid" || true
wait || true
cat "$SALIDA/error.txt"
ls -l "$SALIDA"
echo listo
