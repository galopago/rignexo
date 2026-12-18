# RIGNEXO

**ISOLATED HAM RADIO INTERFACE**

RIGNEXO conecta un computador con una radio de radioaficionado por USB-C.
El software del host ve el nombre USB `RIGNEXO`.

![Unidad RIGNEXO, panel trasero](../../images/product-overview.jpg)

English documentation: [README.md](../../../README.md)

El equipo tiene cuatro modos de arranque. El LED `MODE` muestra el modo
activo con destellos oscuros cortos sobre una luz fija:

| Destellos oscuros | Etiqueta del overlay | Qué ve el computador |
| --- | --- | --- |
| 1 | `USB AUDIO + RTS PTT` | Audio USB + serie; PTT por RTS |
| 2 | `USB AUDIO + VOX PTT` | Solo audio USB; PTT por el audio de transmisión |
| 3 | `AUDIO + CAT TS-2000` | Audio USB + serie; PTT con `TX;` / `RX;` TS-2000 |
| 4 | `KISS TNC (APRS 1200)` **experimental** | TNC KISS serie, Bell 202 a 1200 baudios |

El botón de modo es **interno**. El cambio de modo es:
`INTERNAL MODE BUTTON: HOLD + PLUG USB`.

## Empiece aquí

1. [Primeros pasos](getting_started.md)
2. [Conexiones y seguridad](connections_and_safety.md)
3. [Modos](modes.md)
4. [Configuración de software](software_setup.md)
5. [Actualización de firmware](firmware_update.md)
6. [Resolución de problemas](troubleshooting.md)
7. [Indicadores LED](../../reference/led_indicators.md)

Las fotos del equipo real están en [`docs/images/`](../../images/README.md).

Las radios tipo Kenwood y tipo Baofeng usan cables de audio derechos.
Cualquier otra radio necesita un cable hecho a medida y conectores de
micrófono/altavoz que se adapten; esos dibujos por modelo siguen
**OPEN**. Los números de niveles de audio, el dato de aislamiento y la
licencia de producto siguen **OPEN**. El pinout de jacks y la tabla de
jumpers PTT están en [Connectors](../../reference/connectors.md). El
modo 4 es **experimental**.
