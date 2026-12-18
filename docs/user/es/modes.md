# Modos

Cómo leer y cambiar los cuatro modos de arranque de RIGNEXO.

Relacionado: [Primeros pasos](getting_started.md),
[Conexiones y seguridad](connections_and_safety.md).

## Lea el modo actual

El LED `MODE` del panel trasero permanece casi siempre encendido. Cuente
los destellos **oscuros** cortos y luego la pausa más larga de luz fija.

![LED MODE y PTT del panel trasero](../../images/product-back.jpg)

| Destellos oscuros | Etiqueta del overlay | El computador ve | Disparo de transmisión |
| --- | --- | --- | --- |
| 1 | `USB AUDIO + RTS PTT` | Audio USB + serie | RTS del puerto serie |
| 2 | `USB AUDIO + VOX PTT` | Solo audio USB | audio en el camino de transmisión |
| 3 | `AUDIO + CAT TS-2000` | Audio USB + serie | `TX;` / `RX;` TS-2000 por serie |
| 4 | `KISS TNC (APRS 1200)` **experimental** | Solo KISS serie | temporización del módem TNC |

El LED `PTT` sigue el disparo de transmisión.

El modo 4 es **experimental**. Tras una trama decodificada con checksum
correcto, los destellos oscuros se alargan unos tres segundos y luego
vuelven al patrón normal del modo 4. El éxito de recepción en aire en una
estación concreta sigue **UNVERIFIED**. Vea
[KISS TNC](../../reference/kiss_tnc.md).

## Cambie el modo

El botón de modo es **interno**. Indicación del overlay:

`INTERNAL MODE BUTTON: HOLD + PLUG USB`

![Botón interno de modo SW1 en la placa principal](../../images/product-mode-button.jpg)

`SW1` está en la cara de componentes, junto al jack `2.5 mm`.

El botón no cambia el modo mientras RIGNEXO ya está en marcha.

1. Desconecte USB-C.
2. Abra la caja lo suficiente para alcanzar el botón interno de modo.
3. Mantenga pulsado el botón.
4. Conecte USB-C (o alimente la interfaz) sin soltar el botón.
5. Suelte el botón cuando el LED `MODE` muestre el nuevo número de destellos.
6. Desconecte y vuelva a conectar **sin** pulsar el botón para confirmar
   que el modo se mantuvo.

Cada pulsación al conectar avanza **un** paso:

`USB AUDIO + RTS PTT` → `USB AUDIO + VOX PTT` → `AUDIO + CAT TS-2000` →
`KISS TNC (APRS 1200)` (experimental) → `USB AUDIO + RTS PTT` → …

El modo elegido se conserva al desconectar.

Si los datos de modo guardados faltan o no son válidos, ese arranque empieza
en `USB AUDIO + RTS PTT`.

## Elija el modo según el trabajo

**Modo 1 — `USB AUDIO + RTS PTT`**  
Úselo cuando el programa del host es un módem de tarjeta de sonido (por
ejemplo WSJT-X o Direwolf) y dispara PTT con RTS en el puerto serie de
RIGNEXO. El handshake o el control de flujo hardware de ese puerto pueden
poner la radio en transmisión sin querer; deje esas opciones apagadas.

**Modo 2 — `USB AUDIO + VOX PTT`**  
Úselo cuando el host tiene audio USB y no hay puerto serie RIGNEXO. La
radio pasa a transmisión cuando hay audio de envío. El umbral y el tiempo
de VOX son ajustes de banco y siguen **OPEN** como números publicados.

**Modo 3 — `AUDIO + CAT TS-2000`**  
Úselo cuando el programa del host dispara PTT eligiendo una radio
TS-2000 y enviando `TX;` / `RX;`. RIGNEXO usa ese dialecto CAT para
**PTT**. Sintonice la radio real con sus propios mandos. Este modo no es
un cable CAT hacia el transceptor.

**Modo 4 — `KISS TNC (APRS 1200)` (experimental)**  
Esta personalidad es experimental. Úsela solo si quiere probar el módem
KISS en el equipo. El programa del host abre un TNC KISS (por ejemplo YAAC,
Xastir, APRSIS32). RIGNEXO es el módem Bell 202 a 1200 baudios. El host
arma las tramas APRS/AX.25. En este modo no hay audio USB. Detalle:
[KISS TNC](../../reference/kiss_tnc.md).
