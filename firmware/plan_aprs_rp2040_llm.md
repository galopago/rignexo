# Plan de desarrollo verificable: TNC APRS RX para Raspberry Pi Pico (RP2040)

**Propósito:** instrucciones operativas para un LLM desarrollador. Construir un receptor APRS VHF AFSK Bell 202 (1200/2200 Hz, 1200 bit/s), NRZI, HDLC y AX.25/FCS, robusto ante variaciones de audio. **No implementar transmisión en esta etapa.**

## Contexto fijo y restricciones
- Plataforma objetivo: **Raspberry Pi Pico original / RP2040**, ADC interno, SRAM 264 KB, dos Cortex-M0+ sin FPU. Confirmar modelo y SDK antes de implementar.
- Interfaz analógica existente, ya utilizada satisfactoriamente para FT8: conservar circuito, aislamiento, polarización y protecciones; **no asumir que FT8 valida el camino ADC de recepción APRS**. Medirlo.
- Banco de campo: radio A transmite tramas APRS **cada 30 s**; radio B recibe y entrega audio al circuito del Pico. Son tramas RF reales, no audio ideal de laboratorio. No modificar automáticamente volumen, cableado o radio sin documentarlo.
- Prioridad: recepción robusta y diagnóstico reproducible; consumo mínimo de CPU es secundario. **Demodulador siempre activo inicialmente**, sin detector de preámbulo que pueda descartar señales débiles.
- La periodicidad de 30 s **no debe utilizarse para sincronizar el receptor**: recepción continua, apta para estaciones arbitrarias.
- No asumir que cada transmisión RF es decodificable. Para medir éxito hace falta verdad de referencia: bytes AX.25 transmitidos, contador/secuencia o captura simultánea por receptor independiente (p. ej., Dire Wolf). Registrar también emisiones no observadas y las que no pudieron verificarse.

## Reglas obligatorias para el LLM
1. **Una fase a la vez.** Antes de escribir código, presentar objetivo, hipótesis, instrumentos, observables, criterio de aceptación y forma de revertir cambios.
2. **No inferir resultados:** nunca afirmar «señal corta», «volumen bajo», «PLL defectuoso» o «CRC incorrecto» sin muestras, contadores o traza que lo demuestre. Distinguir hecho, hipótesis y prueba.
3. **Conservar trazabilidad:** commit o etiqueta por fase; configuración, compilación, versión, condiciones de RF, volumen, fecha, resultados y muestras asociadas. No modificar varias variables en una misma prueba.
4. **No optimizar prematuramente.** Primero referencia flotante reproducible en PC, luego puerto al Pico; usar punto fijo solo tras comparación cuantitativa.
5. **Nunca considerar éxito un solo paquete.** Comparar lotes con denominador verificable, condiciones documentadas y regresiones.
6. **Toda falla debe localizarse en una frontera:** ADC → preproceso → discriminador → temporización → NRZI → HDLC → FCS. Exportar evidencia en esa frontera.
7. **No inventar opciones de compilador, SDK, API o parámetros de Dire Wolf:** inspeccionar versiones y fuentes antes de usarlos. Si no hay acceso al código o instrumento necesario, declarar el bloqueo.
8. Mantener captura y procesamiento independientes: UART/USB/logs nunca deben bloquear ADC/DMA; no imprimir por muestra.
9. Cada fase termina con informe breve: *qué se midió, valores, comparación, limitaciones, decisión continuar/no continuar*.

## PRINCIPIO PRIORITARIO: depuración incremental desde el primer bloque
**Prohibido desarrollar el stack completo antes de probar sus capas.** Cada microetapa debe producir una salida observable, prueba automatizada y prueba RF cuando aplique. En cada iteración: (1) construir SOLO un bloque, (2) inyectar vector conocido o WAV, (3) observar señales intermedias, (4) comprobar contra referencia, (5) probar con las emisiones reales cada 30 s, (6) guardar evidencia, (7) congelar versión estable. Si falla, detener avance y localizar la primera frontera incorrecta. No agregar capas para ocultar fallos anteriores.

### Escalera obligatoria de microhitos (orden estricto)
| Hito | Mínimo implementado | Diagnóstico visible desde ese momento | Prueba para avanzar |
|---|---|---|---|
| M0 | Firmware de arranque + USB | versión, uptime, estado ADC, contadores | 30 min sin cuelgues ni logs bloqueantes |
| M1 | ADC de bloques, sin DSP | min/max, media, RMS, DC, clipping, muestras perdidas por bloque | observar 10 ráfagas RF y silencios; sin overrun |
| M2 | Captura reproducible | exportación de PCM/WAV y contador de muestras | 10 WAV completos, mismo audio procesable en PC y Pico |
| M3 | Detector espectral exploratorio, **sin decisión de bits** | energía relativa 1200/2200 Hz por ventana, gráficas offline | verificar alternancia de tonos en ráfagas reales; medir separación frente a silencio |
| M4 | Discriminador AFSK continuo | serie temporal de soft decisions, amplitudes/energías, marcas de transición | comparar con señales sintéticas de tonos y WAV reales; no umbrales arbitrarios |
| M5 | Recuperación de reloj aislada | fase PLL, error, símbolos/segundo, puntos de muestreo | recuperar símbolos de patrones conocidos con distintas fases iniciales |
| M6 | NRZI aislado y conectado | secuencia de símbolos y bits, conteo de transiciones | comparación bit a bit con vectores generados conocidos |
| M7 | Flags HDLC | posiciones de flags 0x7E y longitud de segmentos | detectar flags conocidos, repetidos y con ruido controlado |
| M8 | Destuff + ensamblaje de trama | bits descartados, octetos, errores de longitud/abortos | vectores de protocolo independientes y paquetes sintéticos |
| M9 | FCS AX.25 | FCS recibido/calculado, razón de rechazo, bytes en hex | tramas conocidas buenas/malas y equivalencia con referencia |
| M10 | Integración RF | paquetes válidos, pérdidas clasificadas, referencias por emisión | serie de >=100 transmisiones verificadas y reproducción de cada fallo recurrente |

**Nota:** M3 no es un detector de activación del receptor: el demodulador final permanece activo continuamente. M3 es solo un instrumento temprano para caracterizar el audio. Los hitos M6–M9 pueden validarse primero con bits inyectados, sin depender de que M4–M5 funcionen en RF; la integración se hace después de aprobar ambos lados.

### Contrato de observabilidad desde M0
- Puerto de control con comandos mínimos `status`, `stats`, `reset_stats`, `capture`, `trace`, `config` (ajustar sintaxis al firmware real). `status` siempre responde aun si no hay trama válida.
- Contadores monotónicos por capa: `adc_blocks`, `adc_overruns`, `bursts_seen` (solo tras definir detector), `tone_transitions`, `symbol_ticks`, `hdlc_flags`, `frame_candidates`, `fcs_ok`, `fcs_bad`, `abort_count`. Contadores no implementados deben marcarse `N/A`, nunca presentarse como cero observado.
- Capturas limitadas y trazas en buffers RAM; transmitirlas fuera de la ruta crítica. Prohibido imprimir por muestra o ejecutar USB bloqueante dentro de ISR/DMA.
- **Diagnóstico positivo y negativo:** durante silencio indicar que hay muestreo continuo; ante una ráfaga sin trama válida mostrar la última etapa alcanzada, sin inventar causa.
- Incluir `sample_index` o timestamp derivado del contador de muestras en todos los eventos para alinear ADC, DSP, símbolos y tramas. Verificar que no se pierden muestras al volcar datos.
- Para cada hito guardar al menos un ejemplo que pasa, uno que falla deliberadamente y el comando exacto para repetir ambos; generar un reporte breve con evidencia numérica.

### Protocolo del banco RF cada 30 s
- Antes de recibir correctamente APRS, **el éxito inicial es observar y medir cada ráfaga**, no decodificarla. En M1–M4 verificar en pantalla/log las ráfagas, niveles y decisiones de tono.
- La periodicidad sirve para programar sesiones de observación y cotejar emisiones, **nunca para activar el demodulador ni predecir cuándo llegará un paquete**.
- Si el radio transmisor permite secuencia o payload conocido, usarlo; si no, mantener un registro independiente de emisiones y distinguir `transmisión prevista` de `transmisión verificada`.
- En cada hito repetir pruebas offline deterministas primero, luego RF en vivo; conservar WAV de fallos. No comparar tasas de decodificación entre sesiones con RF cambiante sin documentar condiciones.

### Instrucción de ejecución para el LLM
**Trabaja exclusivamente en el próximo microhito no aprobado.** Antes de implementar presenta: entrada, salida observable, vector de prueba, medición esperada, criterio de rechazo y método de rollback. Después entrega comandos reproducibles, salida real medida, interpretación y decisión `APROBADO/BLOQUEADO`. No iniciar el siguiente microhito sin evidencia de aprobación del actual. **No entregar firmware monolítico que solo muestre tramas al final.**

## Arquitectura objetivo
`Audio radio B → acondicionamiento existente → ADC/FIFO/DMA → ring buffer con muestras crudas → eliminación DC / filtros → discriminador AFSK (soft decision) → recuperación de reloj → NRZI → HDLC/bit destuff → AX.25/FCS → trama + diagnóstico USB`.

Separar `capture`, `dsp`, `clock`, `hdlc`, `ax25`, `diagnostics`. Diseñar el núcleo DSP para ejecutar **las mismas muestras** en PC y RP2040. El buffer crudo conserva audio anterior a cualquier evento; los parámetros se registran con cada prueba.

## Fases y puertas de aceptación

### F0. Inventario y línea base (sin tocar DSP)
- Verificar modelo exacto de Pico, SDK, pin ADC, tasa real, formato, tensión de referencia, polarización, alimentación, configuración de radio B y tipo de salida de audio (auriculares/discriminador). Inspeccionar firmware FT8 existente para reutilizar drivers, no asumir que recibe APRS.
- Registrar comportamiento del radio A: indicativo, contenido AX.25 conocido, duración de ráfaga, temporización real, frecuencia, desviación/modulación si se puede medir, volumen y squelch de B. Identificar cómo se conocerán bytes esperados y total de tramas emitidas.
- **Aceptar:** inventario y referencia reproducible; no empezar demodulador sin una forma de verificar la salida.

### F1. Instrumentación y captura cruda
- Implementar ADC + FIFO + DMA circular/doble buffer, timestamps o contador monótono de muestras, contador de overrun, estadísticas por bloque (min/max/media/RMS, clipping, DC), volcado PCM/WAV a PC sin detener adquisición en vivo.
- Elegir tasa inicial **26.400 muestras/s** (22 muestras/símbolo), pero **medir frecuencia efectiva y jitter**; no confiar en el valor configurado. Comparar otras tasas solo si hay evidencia.
- Capturar varias ráfagas completas con silencio antes/después; registrar y reproducir WAV. Verificar visualmente y por espectro los tonos de 1200/2200 Hz, niveles y ausencia de saturación. Comparar con entrada de radio B en PC si es posible.
- **Aceptar:** captura continua sin pérdidas reportadas ni discontinuidades detectables durante al menos 30 min, incluyendo USB y varias ráfagas; muestras utilizables con niveles documentados. Si falla, detener proyecto aquí.

### F2. Corpus y oráculo independiente
- Crear colección versionada: WAV del Pico, tramas AX.25 conocidas, condiciones RF, señal fuerte/débil, distintos volúmenes, silencios y ráfagas consecutivas. Añadir vectores sintéticos controlados para NRZI/HDLC/CRC, pero **no sustituir** pruebas RF.
- Ejecutar WAV con **Dire Wolf en PC** y registrar su salida y FCS; cuando sea posible validar también contra bytes exactos generados en A. Dire Wolf es referencia comparativa, no verdad absoluta para audio imposible.
- **Aceptar:** mínimo 20 transmisiones verificadas para depuración inicial; ampliar a >=100 por condición para comparar tasas de recuperación. Separar `emitidas`, `capturadas`, `referencia_decodifica`, `Pico_decodifica`.

### F3. Protocolo sin DSP
- Implementar y probar por separado: codificación/decodificación NRZI, búsqueda de flags `0x7E`, eliminación de bit stuffing, orden de bits, delimitación, abortos, longitud, FCS CRC-16/X.25 usado por AX.25, extracción de direcciones y payload. No mezclar parsing APRS con validación de trama.
- Inyectar vectores de bits y octetos conocidos, incluyendo flags repetidos, tramas contiguas, stuffing, tramas truncadas y FCS alterado.
- **Aceptar:** todos los vectores conocidos pasan; tramas inválidas se rechazan con razón específica.

### F4. Referencia de demodulación en PC
- Inspeccionar **código y versión exacta** de Dire Wolf (en particular demodulador AFSK, filtrado, AGC/umbrales y PLL); documentar lo que realmente hace, sin atribuirle algoritmos no leídos.
- Implementar primera cadena AFSK de referencia: prefiltro medido, detección correlativa/IQ de tonos, suavizado, decisión blanda continua; conservar trazas de amplitud/energía de ambos tonos y señal de decisión. Evitar umbrales absolutos dependientes del volumen.
- Implementar recuperación de temporización con fase observable, decisiones por símbolo, NRZI y conexión a HDLC/FCS. Registrar primer punto de divergencia ante errores.
- **Aceptar:** reproducir tramas verificadas del corpus y explicar con trazas cada fallo importante; no declarar robustez aún.

### F5. Portar al Pico y verificar equivalencia
- Ejecutar la misma cadena en RP2040 con buffers de captura; medir ciclos por bloque, latencia máxima, RAM, cola DMA, overrun y carga de USB. No usar operaciones costosas (`atan2f`, `sqrtf`, FIR largos) sin perfilado.
- Comparar **misma grabación** procesada en PC y Pico: soft decisions, símbolos, bits, tramas y FCS. Si se cambia a Q15/Q31, documentar escalado, saturación y diferencias cuantificadas.
- **Aceptar:** ninguna pérdida de muestras ni bloqueo; tiempos máximos de proceso inferiores al tiempo disponible por bloque con margen documentado; tramas equivalentes para corpus base.

### F6. Prueba RF continua y diagnóstico por pérdidas
- Mantener el receptor activo **sin sincronizarse a los 30 s**. Durante >=100 emisiones conocidas, contar emisiones confirmadas, capturas completas, flags, candidatos HDLC, tramas FCS OK, FCS FAIL, abortos, desbordamientos y tramas perdidas.
- Guardar audio crudo y trazas de los casos fallidos; reproducirlos en PC. Comparar la misma grabación con Dire Wolf; localizar el primer fallo, no cambiar filtros por intuición.
- **Aceptar:** reporte de tasas con denominadores claros y al menos una causa demostrada para cada categoría de fallo recurrente. No fijar una tasa objetivo arbitraria antes de medir la referencia RF.

### F7. Robustez basada en datos
- Variar **una sola variable** por serie: volumen de B, nivel de RF, squelch, ruido, offset de tonos, clipping, audio filtrado, fase y desviación de reloj. Guardar configuración y resultados. No interpretar ausencia de paquete como falla del módem si el transmisor/receptor RF no está verificado.
- Comparar variantes: detector IQ con AGC o normalización controlada, discriminador de fase/frecuencia, PLL y umbrales múltiples, según código verificado de Dire Wolf. Medir sensibilidad y costo CPU de cada variante, con corpus idéntico.
- **Aceptar:** cada mejora supera o iguala la línea base en conjunto de validación y no introduce regresiones ocultas; revertir variantes sin mejora demostrable.

### F8. Integración y ensayo prolongado
- Definir interfaz de salida USB (p. ej., KISS RX o formato de diagnóstico), con mensajes acotados, timestamps y FCS OK; separar datos operativos de logs.
- Ejecutar ensayo prolongado (objetivo inicial >=4 h, unas 480 emisiones nominales), sin reinicios ni overruns; repetir con señales reales distintas si están disponibles. Comparar conteos y tasas contra referencia.
- **Aceptar:** firmware reproducible, métricas completas, límites documentados y procedimiento de regresión que otro desarrollador pueda repetir.

## Métricas mínimas por sesión
`session_id, firmware_hash, config_hash, sample_rate_measured, ADC_DC, ADC_RMS, ADC_peak, clipped_samples, dma_overruns, cpu_max_block_us, emitted_verified, bursts_captured, frames_reference_ok, frames_pico_fcs_ok, frames_pico_fcs_bad, hdcl_flags, aborts, audio_file_ids`.

Tasa primaria sobre emisiones **verificadas**: `P_correcta = FCS_OK / N_emitidas_verificadas`; comparación condicionada al corpus: `P_recuperación = FCS_OK_Pico / N_tramas_referencia_validas`. No confundir ambas ni contar retransmisiones duplicadas como éxitos nuevos. Reportar intervalos de confianza cuando haya suficientes muestras.

## Diagnóstico rápido ante un paquete no recibido
1. ¿La emisión se confirmó independientemente? Si no, resultado **indeterminado**.
2. ¿El ADC capturó la ráfaga completa sin clipping/overrun? Si no, investigar captura/hardware.
3. ¿Dire Wolf decodifica **el WAV del Pico**? Si sí, existe oportunidad clara de mejora DSP/protocolo; si no, investigar RF/audio y conservar caso.
4. ¿Hay separación de tonos y transiciones en la traza? ¿PLL se sincroniza? ¿Se observan flags? ¿FCS falla? Identificar **primera frontera divergente**.
5. Formular una sola hipótesis, cambiar un parámetro, repetir **mismo WAV** antes de otra prueba RF y documentar regresión.

## Entregables obligatorios
- `README.md`: conexión existente, comandos exactos para compilar/flash y reproducir pruebas.
- `capture/`: ADC/DMA y exportación PCM; `core/`: DSP/PLL/NRZI/HDLC/FCS portable; `tests/`: vectores y corpus; `tools/`: reproductor/análisis PC; `results/`: métricas por sesión.
- Una ficha por fase: evidencia, decisión de aceptación, problemas abiertos, próximo experimento. No reemplazar mediciones con narrativas.

## Primera instrucción al LLM ejecutor
**Empieza únicamente por F0 y microhito M0.** Solicita/inspecciona firmware FT8 y circuito ya probado, identifica el camino real de recepción hacia ADC, documenta configuración de ambos radios y método de verdad de referencia. Entrega inventario y protocolo de medición F1. **No escribas todavía el demodulador ni cambies el hardware.**
