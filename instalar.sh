#!/bin/bash
# Instala o actualiza am02-fans.service. Uso: sudo bash instalar.sh  (--quitar lo saca)
set -euo pipefail
[[ $EUID == 0 ]] || { echo "correr con sudo" >&2; exit 1; }
lib=/usr/local/lib/am02-fans unit=/etc/systemd/system/am02-fans.service
if [[ ${1:-} == --quitar ]]; then
	systemctl disable --now am02-fans.service || true
	rm -f "$unit" "$lib"/fans.bt "$lib"/servicio.sh; rmdir "$lib" 2>/dev/null || true
	systemctl daemon-reload; echo quitado; exit 0
fi
cd "$(dirname "$0")"
install -d -o root -g root -m 755 "$lib"
install -o root -g root -m 644 fans.bt servicio.sh "$lib"/
install -o root -g root -m 644 am02-fans.service "$unit"
systemctl daemon-reload
systemctl enable am02-fans.service
systemctl restart am02-fans.service
for _ in $(seq 20); do [[ -s /run/am02-fans/fans.json ]] && break; sleep 1; done
if [[ -s /run/am02-fans/fans.json ]]; then
	echo "LISTO:"; cat /run/am02-fans/fans.json
else
	echo "NO PUBLICA TODAVIA:"; journalctl -u am02-fans.service -n 20 --no-pager; exit 1
fi
