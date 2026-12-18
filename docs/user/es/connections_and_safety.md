# Conexiones y seguridad

Cómo cablear RIGNEXO y qué revisar antes de que la radio pueda transmitir.

Hágalo después de [Primeros pasos](getting_started.md). La selección de
modo está en [Modos](modes.md).

## Seguridad primero

- Desconecte USB-C antes de abrir la caja para alcanzar el botón interno de
  modo o los jumpers de PTT.
- Confirme jumpers y cables **antes** de la primera prueba de transmisión.
- Deje apagados el handshake serie y el control de flujo hardware en los
  programas que usan el puerto serie de RIGNEXO. RTS es la línea PTT en el
  modo `USB AUDIO + RTS PTT`.
- El modo `USB AUDIO + VOX PTT` dispara la radio con el audio de
  transmisión. Cualquier sonido que el computador envíe a RIGNEXO puede
  poner la radio al aire.
- Al desconectar USB el firmware libera PTT (LED `PTT` apagado). Aun así,
  trate la radio como capaz de transmitir mientras haya cableado de audio
  o PTT.
- Los paneles dicen `ISOLATED HAM RADIO INTERFACE`. Un voltaje de
  aislamiento o una marca de certificación siguen **OPEN** en esta
  documentación.
- No invente un cable de radio a partir del pinout de otra interfaz.
  Cruce el manual de su radio con las leyendas siguientes.

## Jacks del panel frontal

Cita de la serigrafía frontal:

**`2.5 mm`**

```text
T: SPK
R: PTT
S: SPK
```

**`3.5 mm`**

```text
T: PTT
R: MIC
S: MIC
```

El panel frontal también dice:

`See internal jumpers to route PTT signal`

Las etiquetas de la placa principal identifican los mismos conectores como
`SPK 2.5 mm` y `MIC 3.5 mm`.

Los mapas de cable por radio siguen **OPEN**. Use un cable que lleve:

- el audio de recepción de la radio hacia el camino de altavoz/`SPK`
- el micrófono / audio de transmisión de la radio hacia el camino `MIC`
- el PTT de la radio al contacto PTT elegido por los jumpers internos
- las masas que pida el conector de la radio

`T` / `R` / `S` son punta / anillo / cuerpo del jack.

Leyendas de jack y nombres de jumper:
[Connectors](../../reference/connectors.md).

## Jumpers internos de PTT

La placa principal tiene cuatro jumpers de soldadura: `JP1`, `JP2`, `JP3`,
`JP4`. Enrutan PTT (redes `PTT1` / `PTT2`) hacia los conectores de radio.

Una tabla de operador verificada del tipo “cierre JP*n* para el jack X
contacto Y” sigue **OPEN**. Hasta publicar esa tabla desde el esquema y la
PCB, no adivine una combinación de jumpers. Abrir la caja para los jumpers
usa la misma regla de desconectar USB que el botón de modo.

## Panel trasero

| Etiqueta | Uso |
| --- | --- |
| `USB-C` | Conexión al computador y alimentación |
| `MODE` | LED de modo (cuente destellos oscuros) |
| `PTT` | LED de transmisión |
| `MIC VOL` | Nivel del audio de recepción de la radio hacia la interfaz (`+` / `-`) |
| `SPK VOL` | Nivel de la interfaz hacia el audio de transmisión de la radio (`+` / `-`) |

Las posiciones iniciales numéricas y los niveles objetivo siguen **OPEN**.
Empiece con volumen moderado en la radio y en los potenciómetros, y ajuste
mirando el medidor de recepción del programa. No empiece con el altavoz de
la radio al máximo.

## Orden de conexión

1. USB-C al computador, radio todavía desconectada.
2. Confirme `RIGNEXO` y el número de destellos de `MODE`.
3. Ajuste jumpers solo si tiene un mapa verificado para su cableado de jack.
4. Conecte el cable de radio que coincida con las leyendas del panel frontal.
5. Configure el programa del host para el modo activo
   ([Configuración de software](software_setup.md)).
6. Haga una prueba corta de transmisión supervisada. Mire el LED `PTT` y la
   radio.

## Después de conectar

Si la radio pasa a transmisión en cuanto se abre el cable o el puerto
serie, desconecte USB-C, desconecte la radio y revise modo, handshake RTS
y el camino de audio VOX antes de reintentar.
