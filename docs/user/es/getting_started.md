# Primeros pasos

Este tutorial recorre la primera conexión USB de RIGNEXO. Deje la radio
desconectada hasta identificar el equipo y leer
[Conexiones y seguridad](connections_and_safety.md).

Necesita:

- RIGNEXO
- un cable USB-C que lleve datos
- un computador

## 1. Deje la radio desconectada

No conecte todavía cables de radio en los jacks `2.5 mm` o `3.5 mm`.
Primero confirme que el computador ve RIGNEXO y que puede leer el LED
`MODE`.

![Panel frontal: jacks de 2.5 mm y 3.5 mm](../../images/product-front.jpg)

## 2. Conecte USB-C

Conecte el USB-C de la parte trasera de RIGNEXO al computador. La interfaz
se alimenta por USB.

Observe el panel trasero:

![Panel trasero: USB-C, MODE, PTT, MIC VOL, SPK VOL](../../images/product-back.jpg)

- LED `MODE`: casi siempre encendido, con destellos oscuros cortos
- LED `PTT`: apagado mientras la radio no está en transmisión

Cuente los destellos oscuros, espere la pausa (alrededor de un segundo de
luz fija) y vuelva a contar:

| Destellos oscuros | Modo |
| --- | --- |
| 1 | `USB AUDIO + RTS PTT` |
| 2 | `USB AUDIO + VOX PTT` |
| 3 | `AUDIO + CAT TS-2000` |
| 4 | `KISS TNC (APRS 1200)` **experimental** |

Si el número de destellos no es el deseado, siga [Modos](modes.md). El
botón de modo está dentro de la caja.

## 3. Identifique el dispositivo USB

Busque el nombre `RIGNEXO` en las listas de audio y serie del computador.

En Linux (medido el 2026-12-18), las rutas serie se parecen a:

- modos 1 y 3: `/dev/serial/by-id/usb-RIGNEXO_RIGNEXO_interface_*-if03`
- modo 4 (experimental): `/dev/serial/by-id/usb-RIGNEXO_RIGNEXO_KISS_TNC_*-if00`
- modo 2: no hay puerto serie

Las rutas en Windows, macOS y Android siguen **OPEN**. Identificadores USB:
[USB identity](../../reference/usb_identity.md).

Lo que debe ver depende del modo:

| Modo | Audio USB con nombre similar a | Serie / control |
| --- | --- | --- |
| 1 `USB AUDIO + RTS PTT` | `RIGNEXO Speakers`, `RIGNEXO Microphone` | hay puerto serie (`RIGNEXO CDC`) |
| 2 `USB AUDIO + VOX PTT` | `RIGNEXO Speakers`, `RIGNEXO Microphone` | no hay puerto serie |
| 3 `AUDIO + CAT TS-2000` | `RIGNEXO Speakers`, `RIGNEXO Microphone` | hay puerto serie (`RIGNEXO CDC`) |
| 4 `KISS TNC (APRS 1200)` **experimental** | no hay audio USB RIGNEXO | nombre de producto `RIGNEXO KISS TNC` |

Si el computador deja RIGNEXO como altavoces o micrófono predeterminados,
vuelva a poner los dispositivos de audio propios del computador para que
más adelante un sonido ajeno no salga hacia la radio.

## 4. Deténgase aquí antes de la radio

Ya identificó el modo y el nombre USB. Siguiente:

1. Lea [Conexiones y seguridad](connections_and_safety.md).
2. Confirme jumpers de PTT y cables de radio con
   [Conexiones y seguridad](connections_and_safety.md). Las radios tipo
   Kenwood y tipo Baofeng usan cables derechos. Cualquier otra radio
   necesita un cable hecho para esa radio y conectores de
   micrófono/altavoz que se adapten.
3. Continúe con [Configuración de software](software_setup.md).

## Lo que esta primera sesión no cubre

- Dibujos de cable a medida para una radio que no sea tipo Kenwood ni
  tipo Baofeng
- Alineación numérica de `MIC VOL` / `SPK VOL`
- Grabación de firmware — vea [Actualización de firmware](firmware_update.md)
- Tratar el modo 4 experimental como un producto APRS terminado en aire
