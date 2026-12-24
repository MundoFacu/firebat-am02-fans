#!/usr/bin/env python3
"""Muestra que bytes del volcado de ec-pagina.bt cambian entre muestras."""
import json
import sys

datos = {}
for linea in open(sys.argv[1]):
    try:
        r = json.loads(linea)
    except ValueError:
        continue
    if r.get("type") == "map" and "@b" in r["data"]:
        for k, v in r["data"]["@b"].items():
            s, o = (int(x) for x in k.split(","))
            datos[s, o] = int(v) & 0xFF

n = max((s for s, _ in datos), default=-1) + 1
print("muestras", n, "bytes", len(datos))
if not n:
    sys.exit(1)
w = [[datos.get((s, o)) for o in range(4096)] for s in range(n)]
print("CPU (0x470):", [x[0x470] for x in w])
for o in range(0, 4096, 256):
    blk = [v for x in w for v in x[o:o + 256]]
    print(f"{o:03x}: ff={blk.count(255) * 100 // len(blk)}% 00={blk.count(0) * 100 // len(blk)}%")
print("bytes que cambian:")
for o in range(4096):
    v = [x[o] for x in w]
    if len(set(v)) > 1:
        print(f"0x{o:03x}", v)
