# Resolución de problemas

Comprobaciones cuando RIGNEXO no enumera, no dispara o no pasa audio/KISS
como se espera. Empiece con la radio desconectada si el transmisor se
activa sin querer.

Relacionado: [Configuración de software](software_setup.md),
[Indicadores LED](../../reference/led_indicators.md).

## El computador no muestra `RIGNEXO`

1. Use un cable USB-C que lleve datos.
2. Pruebe otro puerto USB del computador.
3. Lea el LED `MODE`. Sin luz y sin dispositivo USB: alimentación o cable.
4. Tras actualizar firmware, espere a que desaparezca la unidad BOOTSEL y
   arranque el firmware en marcha
   ([Actualización de firmware](firmware_update.md)).

Las rutas de clic del administrador de dispositivos en Windows/macOS
siguen **OPEN**.

## Los dispositivos USB no coinciden con el modo

| Destellos `MODE` | Esperado |
| --- | --- |
| 1 o 3 | Audio RIGNEXO **y** serie |
| 2 | Solo audio RIGNEXO |
| 4 experimental | Solo serie `RIGNEXO KISS TNC`; sin tarjeta de sonido RIGNEXO |

Si el host sigue mostrando una personalidad antigua, desconecte USB-C,
espere y vuelva a conectar. El cambio de modo solo aplica en el arranque.

## La radio transmite en cuanto se abre el cable o el puerto serie

1. Desconecte USB-C. Desconecte la radio.
2. Lea el modo.
3. Modo 1: apague handshake / control de flujo hardware; PTT debe ser RTS
   solo cuando el programa quiere transmitir.
4. Modo 2: detenga todo audio hacia el dispositivo de reproducción
   RIGNEXO.
5. Modo 3: confirme que el programa usa PTT CAT, no RTS.
6. Revise jumpers PTT y cable con
   [Connectors](../../reference/connectors.md). No cambie jumpers con la
   radio conectada.

## El LED PTT sigue apagado durante una prueba de transmisión

1. Confirme que el modo coincide con el programa (RTS vs VOX vs CAT vs
   KISS).
2. Modo 1: el puerto PTT debe ser el serie de RIGNEXO; handshake None.
3. Modo 2: confirme que el audio de transmisión va a `RIGNEXO Speakers`.
4. Modo 3: perfil de radio TS-2000; PTT CAT; el puerto serie es RIGNEXO.
5. Modo 4: el host debe enviar una trama de datos KISS; RTS no dispara
   PTT.
6. Confirme el contacto PTT del cable de radio y los jumpers internos.
   Las radios tipo Kenwood y tipo Baofeng usan cables derechos; cualquier
   otra radio necesita un cable hecho a medida
   ([Conexiones y seguridad](connections_and_safety.md)).

## No hay audio de recepción en el programa (modos 1–3)

1. Confirme modo 1, 2 o 3. El modo 4 no tiene audio USB.
2. Dispositivo de entrada: captura RIGNEXO / `RIGNEXO Microphone`.
3. Suba con moderación el volumen de la radio y `SPK VOL`. Los objetivos
   numéricos siguen **OPEN**.
4. Confirme que el cable de radio lleva el audio de recepción al camino
   `SPK`.

## El host transmite pero la radio no recibe audio digital

1. Dispositivo de salida: `RIGNEXO Speakers`.
2. Restaure los altavoces predeterminados del computador para que el
   programa no quede mudo o enrutado a otro sitio.
3. Ajuste `MIC VOL` y la entrada de micrófono/ACC de la radio. Los
   objetivos numéricos siguen **OPEN**.
4. Confirme que el cable lleva el audio de transmisión al camino `MIC`.

## El modo no cambia

1. Desconecte USB-C.
2. Mantenga el botón **interno** y conecte USB.
3. Suelte cuando aparezca el nuevo número de destellos.
4. Una pulsación con RIGNEXO ya en marcha se ignora.

## Modo 4 experimental: el host abre el puerto pero no muestra tramas

1. Confirme cuatro destellos oscuros de `MODE` y el nombre
   `RIGNEXO KISS TNC`.
2. Confirme que el programa está en KISS. En este modo no hay audio USB.
3. Confirme que el host afirma DTR. El CDC del modo 4 espera
   `tud_cdc_connected()`. Tester 2026-12-18: DTR=0 durante 6 s → 0 bytes.
4. Confirme que el audio de recepción de la radio llega a la interfaz
   (`SPK VOL`, cable).
5. Observe si los destellos oscuros de `MODE` se alargan tras el tráfico.
   Destellos off más largos significan que el firmware vio una trama con
   checksum correcto. Esa pista del LED acompaña al contador de tramas
   del host.
6. El modo 4 es experimental. El éxito en aire en su estación sigue
   **UNVERIFIED**.

## Tras actualizar firmware el modo se ve mal

Lea el LED `MODE` y vuelva a fijar el modo con hold + plug USB. Que el
modo sobreviva a una carga UF2 sigue **UNVERIFIED**.
