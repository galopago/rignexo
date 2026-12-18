# Actualización de firmware

Cómo cargar una imagen UF2 de RIGNEXO en el módulo RP2350-Zero (principal)
o RP2040-Zero.

Esta página es para un operador o constructor que ya tiene un archivo
`.uf2`. Compilar desde el código está en
[`firmware/BUILD.md`](../../../firmware/BUILD.md).

## Antes de grabar

1. Desconecte los cables de radio.
2. Desconecte USB-C.
3. Anote el número actual de destellos de `MODE`. Si una carga UF2
   conserva el modo guardado sigue **UNVERIFIED**. Los datos de modo viven
   en el último sector de flash (`firmware/src/mode_store.c`). Tras la
   actualización, lea el LED `MODE` y vuelva a fijar el modo si hace falta
   ([Modos](modes.md)).

La serigrafía del panel no etiqueta un botón BOOTSEL. Ese control está en
el módulo MCU dentro de la caja. Abrir la caja usa la misma regla de
desconectar USB que el botón de modo.

![Botones BOOT y RUN del módulo MCU en la placa principal](../../images/product-board.jpg)

Los botones `BOOT` y `RUN` del módulo no son el botón de modo. El botón
de modo es `SW1`, junto al jack `2.5 mm` ([Modos](modes.md)).

## Nombres de imagen

Use la imagen que coincida con el módulo:

| Módulo | Archivo UF2 |
| --- | --- |
| RP2350-Zero | `rignexo-rp2350.uf2` |
| RP2040-Zero | `rignexo-rp2040.uf2` |

Una compilación del árbol las escribe en `firmware/build/rp2350/` o
`firmware/build/rp2040/`.

## Cargar el UF2

**Con picotool** (desde `firmware/scripts/flash.sh`):

```bash
picotool load rignexo-rp2350.uf2 -f
```

Use `rignexo-rp2040.uf2` para RP2040. `./scripts/flash.sh` usa por defecto
`CHIP=rp2350`; `CHIP=rp2040 ./scripts/flash.sh` elige la otra imagen.
Esos scripts esperan una compilación local del firmware.

**Sin picotool:**

1. Mantenga el control **BOOTSEL** del módulo.
2. Conecte USB-C sin soltar BOOTSEL.
3. Suelte BOOTSEL. El computador debería montar una unidad llamada
   `RP2350` o `RPI-RP2`.
4. Copie el `.uf2` correspondiente a esa unidad.
5. Espere a que la unidad desaparezca y RIGNEXO arranque.

Si no aparece ninguna unidad, `flash.sh` se detiene y pide BOOTSEL o
picotool.

El acceso de arranque en Linux para el USB Raspberry Pi `2e8a` está en
`firmware/scripts/99-pico.rules`. Instalar reglas udev es una tarea de
administración del host.

## Después de actualizar

1. Confirme que el computador vuelve a ver `RIGNEXO`
   ([Primeros pasos](getting_started.md)).
2. Lea el LED `MODE`. Restaure el modo previsto si cambió el número de
   destellos.
3. Vuelva a conectar la radio solo después de
   [Conexiones y seguridad](connections_and_safety.md).
