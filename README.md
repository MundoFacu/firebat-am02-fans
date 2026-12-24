# Firebat AM02 fan readings on Linux

Reads the fan speed of the Firebat AM02 mini PC (board ARB19L-F, EC firmware 2.2, Ryzen 5 6600H), which Linux does not expose.
Everything here is read only: it never changes the fan curve. Script comments are in Spanish.

    sudo sh fans.sh        # one reading
    sudo sh fans.sh 12     # twelve, one every 5 s

It needs root and `bpftrace`. It works with Secure Boot on, without a kernel module or a reboot: it reads the EC page
that the kernel's ACPI driver has already mapped. The scripts refuse to run on any other board or EC version.

## Register map (physical page 0xFE0B0000, EC memory)

| Offset | Value |
|---|---|
| 0x298 / 0x299 | fan 1, RPM (high byte first) |
| 0x295, 0x293, 0x2A3 | fan 1: duty in %, step, raw PWM (183 = 100 %) |
| 0x2B5, 0x2B3, 0x2B8 | fan 2: duty in %, step, raw PWM |
| 0x470 | CPU temperature |

Measured with two busy threads between seconds 10 and 60:

| s | CPU °C | fan 1 % | fan 1 RPM | fan 2 % |
|---|---|---|---|---|
| 0 | 38 | 0 | 0 | 0 |
| 20 | 90 | 40 | 2116 | 50 |
| 30 | 92 | 50 | 2489 | 50 |
| 40 | 93 | 60 | 2840 | 75 |
| 50 | 92 | 70 | 3170 | 75 |
| 60 | 79 | 70 | 3276 | 75 |
| 90 | 38 | 50 | 2789 | 50 |

- The board can stop both fans at idle, so 0 RPM is a real reading. At other times fan 1 keeps turning at the same
  temperature (seen at 38 °C: 30 %, about 1750 RPM).
- No RPM value was found for fan 2, only its duty.
- The RPM scale is inferred from the numbers; it was not checked against an external tachometer.
- The `FN1x`/`FN2x` fields in the DSDT (0x435-0x438) and the N155A map (0x476, 0x479) stay at 0 even at 95 °C.

## Files

- `fans.sh`, `fans.bt`: the reader.
- `instalar.sh`, `servicio.sh`, `am02-fans.service`: optional service that writes `/run/am02-fans/fans.json` every 5 s.
  Install with `sudo bash instalar.sh`, remove with `sudo bash instalar.sh --quitar`.
- `module/`: the same as an hwmon driver, for `sensors`. It compiles but has never been loaded.
- `ec-pagina.bt`, `captura-pagina.sh`, `analizar-pagina.py`: dump and compare the 4 KB page, to repeat the search on another
  firmware. The capture loads the CPU, which reached 93 °C.

References: [Lecoo-Control-Center](https://github.com/LaVashikk/Lecoo-Control-Center),
[it5570-fan](https://github.com/passiveEndeavour/it5570-fan), [zimacube-ec](https://github.com/cyanide-burnout/zimacube-ec).

## License

GPL-2.0-only, see [LICENSE](LICENSE).
