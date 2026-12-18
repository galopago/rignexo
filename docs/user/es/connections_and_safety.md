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
  Cruce su radio con la regla de cables y el par de jumpers siguientes.

## Jacks del panel frontal

![Jacks y serigrafía del panel frontal](../../images/product-front.jpg)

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

Un jack lleva el audio de recepción desde la radio. El otro lleva el audio
de transmisión hacia la radio. El PTT es un contacto entre un pin del jack
`2.5 mm` y un pin del jack `3.5 mm`.

| Jack | Punta `T` | Anillo `R` | Cuerpo `S` |
| --- | --- | --- | --- |
| `2.5 mm` | audio `SPK` | PTT si `JP1` está cerrado | retorno `SPK`; PTT si `JP2` está cerrado |
| `3.5 mm` | PTT si `JP4` está cerrado | audio `MIC` | retorno `MIC`; PTT si `JP3` está cerrado |

La leyenda frontal coincide con el PTT independiente (`JP1` + `JP4`). El
PTT compartido en los cuerpos es `JP2` + `JP3`. Tabla completa:
[Connectors](../../reference/connectors.md).

## Cables de radio

RIGNEXO usa dos cables de audio: uno para el jack `2.5 mm` `SPK` y otro
para el jack `3.5 mm` `MIC`. Esos cables son **derechos**: punta con
punta, anillo con anillo, cuerpo con cuerpo.

Las radios tipo Baofeng y tipo Kenwood son el mismo caso: usan esos
cables derechos. La interfaz está pensada para que esas radios no
necesiten un cable especial con pines cruzados. Use cables derechos
cuyas clavijas entren en los jacks de RIGNEXO y en los jacks de accesorio
de la radio.

| Radio | Cables |
| --- | --- |
| Tipo Baofeng o tipo Kenwood | `2.5 mm` derecho y `3.5 mm` derecho |
| Cualquier otra radio | un cable hecho para el pinout de micrófono/altavoz/PTT de esa radio |

Si la radio no es tipo Baofeng ni tipo Kenwood, hay que hacer un cable
apropiado y además conseguir el conector de micrófono/altavoz que se
adapte a esa radio. Cruce esas clavijas con la tabla de jacks de arriba.
No reutilice el dibujo de cable de otra interfaz.

Ajuste los jumpers PTT según la tabla de jacks y el pinout de accesorio
de la radio. Esta página no asigna un par de jumpers distinto a una radio
tipo Baofeng frente a una tipo Kenwood.

Esta regla es para cables de radio a RIGNEXO. No describe un cable entre
dos unidades RIGNEXO.

![Ejemplo de conexión de estación con dos cables de accesorio](../../images/product-station-cables.jpg)

La fotografía muestra la conexión de dos jacks.

## Jumpers internos de PTT

![Jumpers de soldadura JP1 a JP4 en el reverso de la placa](../../images/product-ptt-jumpers.jpg)

La placa principal tiene cuatro jumpers de soldadura: `JP1`, `JP2`, `JP3`,
`JP4`. Lea el estado de soldadura en la placa. La fotografía no es un
mapa de fábrica.

Cierre **un** jumper del jack 2.5 mm y **un** jumper del jack 3.5 mm:

| Cierre | Pines PTT | Significado |
| --- | --- | --- |
| `JP1` + `JP4` | anillo 2.5 mm y punta 3.5 mm | Contactos PTT independientes (leyenda frontal) |
| `JP2` + `JP3` | ambos cuerpos | PTT compartido con los retornos de audio |
| `JP1` + `JP3` | anillo 2.5 mm y cuerpo 3.5 mm | Mixto |
| `JP2` + `JP4` | cuerpo 2.5 mm y punta 3.5 mm | Mixto |

Deje abiertos los otros dos jumpers. No cierre `JP1` junto con `JP2`, ni
`JP3` junto con `JP4`. Abrir la caja para los jumpers usa la misma regla
de desconectar USB que el botón de modo.

## Panel trasero

![Etiquetas del panel trasero](../../images/product-back.jpg)

| Etiqueta | Uso |
| --- | --- |
| `USB-C` | Conexión al computador y alimentación |
| `MODE` | LED de modo (cuente destellos oscuros) |
| `PTT` | LED de transmisión |
| `MIC VOL` | Nivel del audio de transmisión de la interfaz hacia la radio (`+` / `-`) |
| `SPK VOL` | Nivel del audio de recepción de la radio hacia la interfaz (`+` / `-`) |

Las posiciones iniciales numéricas y los niveles objetivo siguen **OPEN**.
Empiece con volumen moderado en la radio y en los potenciómetros, y ajuste
mirando el medidor de recepción del programa. No empiece con el altavoz de
la radio al máximo.

## Orden de conexión

1. USB-C al computador, radio todavía desconectada.
2. Confirme `RIGNEXO` y el número de destellos de `MODE`.
3. Ajuste los jumpers PTT según el pinout de accesorio de la radio.
4. Conecte los cables de radio según el tipo: cables derechos si la radio
   es tipo Kenwood o tipo Baofeng; un cable hecho a medida y conectores
   de micrófono/altavoz adecuados si es otra radio.
5. Configure el programa del host para el modo activo
   ([Configuración de software](software_setup.md)).
6. Haga una prueba corta de transmisión supervisada. Mire el LED `PTT` y la
   radio.

## Después de conectar

Si la radio pasa a transmisión en cuanto se abre el cable o el puerto
serie, desconecte USB-C, desconecte la radio y revise modo, handshake RTS
y el camino de audio VOX antes de reintentar.
