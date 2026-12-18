# Configuración de software

Cómo apuntar los programas del host a RIGNEXO según el modo activo.

Hágalo después de [Primeros pasos](getting_started.md),
[Conexiones y seguridad](connections_and_safety.md) y
[Modos](modes.md). Detalle de LED:
[Indicadores LED](../../reference/led_indicators.md).

Las rutas de clic en Windows, macOS y Android siguen **OPEN**. Los pasos
siguientes nombran los ajustes; use las listas de audio y serie de su
sistema para encontrar `RIGNEXO`.

## Antes de abrir un programa de radio

1. Confirme el número de destellos oscuros de `MODE`.
2. Confirme USB-C conectado y que el cable de radio coincide con las
   leyendas del panel frontal.
3. Deje **apagados** el handshake serie y el control de flujo hardware.
4. Si el computador dejó RIGNEXO como altavoces o micrófono
   predeterminados, restaure los dispositivos de audio propios del
   computador.

El audio USB (modos 1–3) es mono. La temporización del firmware usa
**48 kHz**. La función de audio USB también lista **44100 Hz**. Prefiera
48 kHz en el programa del host.

Busque estos nombres USB:

| Modo | Audio | Serie |
| --- | --- | --- |
| 1 `USB AUDIO + RTS PTT` | `RIGNEXO Speakers`, `RIGNEXO Microphone` | `RIGNEXO CDC` (interfaz de datos CDC `if03` en docs de firmware) |
| 2 `USB AUDIO + VOX PTT` | `RIGNEXO Speakers`, `RIGNEXO Microphone` | ninguna |
| 3 `AUDIO + CAT TS-2000` | `RIGNEXO Speakers`, `RIGNEXO Microphone` | `RIGNEXO CDC` |
| 4 `KISS TNC (APRS 1200)` **experimental** | ninguna | producto `RIGNEXO KISS TNC` (CDC empieza en la interfaz 0) |

Rutas serie Linux medidas el 2026-12-18
([USB identity](../../reference/usb_identity.md)):

- modos 1 y 3: `/dev/serial/by-id/usb-RIGNEXO_RIGNEXO_interface_*-if03`
- modo 4: `/dev/serial/by-id/usb-RIGNEXO_RIGNEXO_KISS_TNC_*-if00`

Las rutas en Windows, macOS y Android siguen **OPEN**.

En Linux, un puerto serie puede requerir pertenecer a `dialout` o una
regla udev. El archivo del repositorio
`firmware/scripts/99-rp2350-hf.rules` coincide con USB `cafe:4011`,
`cafe:4091` y `cafe:4101`. El modo 2 no tiene CDC.

Los menús de baudios del CDC USB a menudo los ignora el dispositivo. Las
herramientas de banco del modo 1 en este repositorio abren el puerto a
115200.

## Modo 1 — `USB AUDIO + RTS PTT`

Use un programa de tarjeta de sonido como WSJT-X, fldigi o Direwolf.

1. Entrada de audio: `RIGNEXO Microphone` (o el dispositivo de captura
   RIGNEXO).
2. Salida de audio: `RIGNEXO Speakers` (o el dispositivo de reproducción
   RIGNEXO).
3. Canal: mono / izquierdo si el programa lo pide.
4. Método PTT: **RTS**.
5. Puerto PTT: el puerto serie de RIGNEXO.
6. Handshake: **None**.
7. Sintonice la radio con sus propios mandos.
8. Use la prueba PTT del programa. El LED `PTT` del panel trasero debe
   encenderse durante la prueba.

En el modo 1 el firmware hace eco de los datos serie (comprobación de
banco). Los programas de radio deben usar el puerto para PTT por RTS, no
como enlace CAT hacia el transceptor.

## Modo 2 — `USB AUDIO + VOX PTT`

En este modo no hay puerto serie RIGNEXO.

1. Seleccione audio USB RIGNEXO de entrada y salida, igual que en el modo 1.
2. Ponga el PTT del host en VOX / PTT serie desactivado, según el programa.
3. El audio de transmisión del computador dispara RIGNEXO. Mantenga otros
   sonidos del computador fuera del dispositivo de reproducción RIGNEXO.
4. El umbral y el hang de VOX son valores de banco del firmware
   (`BOARD_VOX_*`). Los números publicados de alineación siguen **OPEN**.

## Modo 3 — `AUDIO + CAT TS-2000`

1. Seleccione audio USB RIGNEXO de entrada y salida.
2. En el programa del host, elija la radio **Kenwood TS-2000** (o el perfil
   CAT TS-2000 equivalente del programa).
3. Puerto serie CAT: el puerto serie de RIGNEXO.
4. Método PTT: **CAT**.
5. Handshake: **None**.
6. Sintonice **la radio real** con sus propios mandos.

RIGNEXO responde un conjunto pequeño CAT Kenwood para que el host dispare
PTT con `TX;` / `TX0;` / `TX1;` y `RX;`. Tras el encendido, las consultas
del host parten de un perfil por defecto (VFO 14.074 MHz, USB). Esos
valores CAT viven en la RAM de RIGNEXO. La frecuencia se ajusta en la
radio.

RTS del puerto serie deja el PTT en reposo en este modo.
Referencia: [CAT PTT](../../reference/cat_ptt.md).

## Modo 4 — `KISS TNC (APRS 1200)` (experimental)

El modo 4 es experimental. Los modos 1–3 son las personalidades de uso
diario.

1. Deje RIGNEXO sin seleccionar como tarjeta de sonido. No hay audio USB.
2. Abra el puerto serie de RIGNEXO como TNC **KISS** (YAAC, Xastir,
   APRSIS32, `kissattach` AX.25 en Linux y similares). El programa del host
   debe afirmar DTR al abrir el puerto. El CDC del modo 4 espera ese estado
   conectado (`tud_cdc_connected()`).
3. Deje sin usar el PTT del host. RIGNEXO dispara PTT con TXDELAY / TXTAIL
   del módem.
4. Valores por defecto del firmware: TXDELAY 30 (×10 ms), persist 63,
   SlotTime 10, TXTAIL 5. El host puede enviar comandos KISS estándar de
   parámetros.
5. El formato en aire es Bell 202 a 1200 baudios (marca 1200 Hz, espacio
   2200 Hz).

El host arma APRS/AX.25. RIGNEXO es el módem.
Referencia: [KISS TNC](../../reference/kiss_tnc.md).

El éxito de recepción en aire en su estación sigue **UNVERIFIED**. Números
de tester: G1 aire 2026-12-01 **2** tramas KISS; cable T03 2026-12-18
**12/12** KISS (banco por cable, identidad del jack UNVERIFIED, sin CLOSE
de aire). Use el contador de tramas de su programa.

## Después de configurar

Haga una prueba corta de recepción supervisada y luego una de transmisión
supervisada. Mire el LED `PTT` y la radio. Si la radio pasa a transmisión
en cuanto se abre el puerto, vea
[Resolución de problemas](troubleshooting.md).
