# Spec — Secuenciador MIDI generativo

> Borrador de Fase 2, derivado de `docs/00-origen.md` y contrastado con
> `docs/borrador-consolidado-secuenciador.md`. Los puntos que dependen de
> decisiones aún abiertas están identificados en `docs/qa.md`; no son permiso
> para asumir una solución durante la implementación.

## Problema

Al improvisar con una sola nota como disparador, hace falta generar líneas y
arreglos sencillos que suenen armoniosos sin volverse monótonos. Un patrón
fijo transportado o la generación puramente aleatoria no satisfacen esa
necesidad.

## Usuario

Una persona que quiere improvisar tocando una nota y obtener de ella una línea
o arreglo MIDI para usar con otros instrumentos VST o hardware.

## Objetivo

Diseñar y validar primero un prototipo de secuenciador generativo MIDI. La meta
final confirmada es convertirlo en un plugin VST cargable desde un DAW, que
genere MIDI para otros instrumentos. El prototipo debe permitir explorar
melodía y ritmo a partir de una nota de entrada, controlar la variación con
pocos controles y realizar ajustes puntuales. El prototipo standalone debe
poder escucharse mediante un sintetizador de onda seno simple, sin depender de
un DAW o framework de plugins. El motor se implementa en C++ y permanece
separado de la salida de audio local. La integración con un host y el formato
VST se validan después de congelar el motor; no forman parte de la validación
inicial.

## Principios de producto

- Priorizar controles simples y expresivos sobre una gran cantidad de
  parámetros.
- Mantener un equilibrio entre coherencia musical, variación y momentos
  menos convencionales controlados.
- Tratar el ritmo con la misma importancia que la melodía.
- Mantener separada la salida MIDI del sonido: el sintetizador mínimo sirve
  para escuchar el prototipo, no define el instrumento final.
- En la primera versión entra una nota por disparo; el generador puede emitir
  varias notas como arreglo.
- La nota disparadora puede venir del teclado de computadora o de un
  controlador MIDI.
- La primera validación usa las teclas A-W-S-E-D-F-T-G-Y-H-U-J-K para la
  octava cromática Do4–Do5; Do4 corresponde a MIDI 60. La entrada de
  controlador MIDI y la salida MIDI al host se integran en la etapa posterior
  del plugin.
- El generador emite eventos internos con pitches MIDI válidos (0–127),
  velocity válida (1–127) y duración positiva. El adaptador de audio los
  reproduce mediante el synth seno del prototipo; no se requiere loopMIDI para
  validar el core.
- La captura rítmica empieza y termina con un control de la interfaz; cada
  pulsación durante la captura marca un instante, no una nota.
- La captura dura hasta detenerla manualmente. El patrón capturado guía la
  generación como semilla rítmica fuerte y puede mutar levemente entre ciclos.
- Los datos del prototipo, incluidas capturas, existen solo durante la sesión;
  no se guardan al cerrar la aplicación.
- La UI del prototipo será funcional y mínima: piano-roll en tiempo real
  (tiempo horizontal, pitch vertical y playhead), selector de escala/modo,
  BPM y acceso al synth interno. Los macros pueden quedar como placeholders
  durante Historia 1 (QA-7). Captura/cuantización y grid de locks/fills se
  implementan en sus historias correspondientes. No incluye configuración de
  puertos MIDI externos. El pulido visual queda para después.
- La cuantización mueve cada evento proporcionalmente desde su instante
  original hacia el punto más cercano de la grilla: 0% no lo mueve y 100% lo
  ajusta por completo.
- Mood/Escala elige escala o modo; Densidad (0–100) ajusta cantidad y
  subdivisión de eventos; Tensión (0–100) aumenta el uso de grados tensos y,
  en valores altos, la probabilidad controlada de notas fuera de escala;
  Variación (0–100) aumenta la mutación entre ciclos sin perder coherencia.
- Los valores iniciales de las macros se ajustarán después de escuchar el
  primer prototipo. Su calibración corresponde a Historia 4 y no bloquea la
  validación del ciclo base en Historia 1; si aparecen en esa UI pueden quedar
  como placeholders (QA-7).
- Cada paso puede fijar nota/grado, velocity, duración o silencio. Cada lock
  tiene una probabilidad independiente de respetarse entre 0% y 100%; al
  desactivarlo, el paso vuelve a Auto.
- Los pitches bloqueados deben ser MIDI válidos (0–127), velocity debe estar
  entre 1 y 127 y la duración debe ser positiva.
- Un lock tiene prioridad sobre un fill: el fill modifica solo los pasos sin
  lock activo.
- La generación se mantiene mientras se sostiene la nota disparadora; al
  soltarla, termina el ciclo actual y libera las notas generadas.
- Existe una secuencia base compartida. Cada tecla disparadora tiene su propia
  secuencia derivada: hereda la rejilla, subdivisión, densidad, duración y
  velocity de la base, pero recalcula sus pitches alrededor del ancla en la
  escala compartida; no transporta el contorno interválico base. Cada secuencia
  se conserva por tecla y un nuevo disparo la retoma con sus mutaciones y
  ediciones acumuladas (QA-21 y QA-26).
- Las notas de cada secuencia se editan en el piano-roll: arrastrar cambia
  pitch y posición temporal; redimensionar el borde cambia duración. La edición
  pertenece a esa tecla y persiste entre ciclos y disparos (QA-27).
- El asa rayada del borde derecho distingue el cambio de duración del arrastre
  del cuerpo, que mueve pitch y posición. El cursor y la ayuda de la UI indican
  la operación disponible.
- El control «Nueva semilla» genera otra secuencia base y renueva las secuencias
  derivadas de todas las teclas. «Deshacer» comparte un historial cronológico
  para revertir ediciones manuales y regeneraciones, restaurando las secuencias
  y ediciones previas (QA-30).
- Un nuevo disparo libera la reproducción anterior y toca la secuencia asociada
  a esa tecla; la primera pulsación crea su secuencia derivada y las siguientes
  reutilizan la existente (QA-21 y QA-26).
- Si la nota disparadora no pertenece a la escala activa, su secuencia derivada
  permanece diatónica: el ancla cromática reparte el peso entre los grados
  diatónicos vecinos según su distancia en semitonos; si está equidistante, el
  reparto es uniforme (por ejemplo, Do♯ entre Do y Re en Do mayor, 50/50).
  La nota cromática disparadora no suena por defecto. Ver QA-21.1 y QA-21.2.
- El contexto armónico inicial ofrece mayor (jónico) y menor natural (eólico).
  El primer disparo establece la tónica compartida; los disparos posteriores
  actúan como anclas dentro de esa escala sin cambiar la tonalidad (QA-19 y
  QA-21). No hay un selector tonal separado. Las progresiones de acordes quedan
  fuera de la primera versión.
- No se genera una frase hasta seleccionar una escala o modo. Si el contexto
  cambia durante una frase, se libera y reinicia de inmediato con la nueva
  escala, conservando la nota disparadora.
- El BPM del prototipo standalone es ajustable de 40 a 240 en pasos de 1 BPM,
  con valor inicial de 120 BPM. El ciclo generativo dura 4 compases; un cambio
  de tempo se aplica al inicio del siguiente ciclo. No se sincroniza al clock
  del DAW en esta etapa (QA-23).
- La grilla rítmica inicial usa compás 4/4 con corcheas y semicorcheas; los
  tresillos quedan fuera de la primera validación.
- No cerrar el diseño a una futura extensión a más de una nota de entrada;
  esa extensión no es requisito de la primera versión.

## Dentro de alcance

- Prototipo inicial activado por una nota, con generación de melodía y ritmo
  en un contexto armónico compartido; la salida puede contener varias notas.
- Ciclo generativo compartido de 4 compases en 4/4, con BPM ajustable e inicio
  de prueba a 120 BPM.
- Compás 4/4 con corcheas y semicorcheas; sin tresillos en la primera versión.
- Entrada de la nota disparadora desde A-W-S-E-D-F-T-G-Y-H-U-J-K,
  correspondiente a Do4–Do5 (MIDI 60–72).
- Selección inicial entre escala mayor/jónica y menor natural/eólica, tomando
  la nota disparadora como tónica.
- Variación entre ciclos que evite tanto la repetición idéntica como el azar
  sin control.
- Una secuencia derivada por tecla a partir de una secuencia base compartida,
  con mutación controlada y edición manual de sus notas; el modelo se concreta
  en QA-21.
- Visualización de la secuencia de notas como piano-roll durante la
  reproducción: tiempo horizontal, pitch vertical y playhead (QA-22).
- Controles de alto nivel para orientar el carácter, la densidad, la tensión
  y la variación, con los mapeos definidos en los principios de producto.
- Ajuste manual de un paso o momento específico, aplicable a melodía o ritmo.
- Captura de instantes rítmicos tocando una tecla, separando el momento del
  evento de la nota que se genere después.
- Captura manual de duración variable y reutilización del patrón como semilla
  rítmica con mutación leve.
- Locks por paso para nota/grado, velocity, duración o silencio, con
  probabilidad independiente y retorno a Auto al desactivarlos.
- Selector de modo armónico por tecla entre Ancla (contexto compartido,
  default) y Tónica propia (transposición a su propia tonalidad), como
  atributo persistente de la secuencia derivada de cada tecla. La visualización
  en tiempo real distingue qué teclas están en cada modo. Este punto no proviene
  de `00-origen.md`: surgió en conversación con el asistente (ver QA-21 y
  QA-24) y fue confirmado por la persona como dirección a seguir.
- Selector por tecla cromática para permitir que la nota disparadora suene como
  color; el modo por defecto sigue siendo “nunca suena”. Pertenece a Historia 3
  y no modifica los criterios de Historia 1 (QA-21.2 y QA-25).
- Fills que varían pasos no bloqueados, sin sobrescribir locks activos.
- Sintetizador seno interno en tiempo real para escuchar el prototipo. La
  salida MIDI hacia un DAW o instrumento externo se posterga hasta la
  integración del plugin.
- Validar la propuesta musical antes de convertirla en plugin.
- Como objetivo posterior a la validación, empaquetar el generador como plugin
  VST2 cargable en FL Studio 12; la compatibilidad efectiva de la ruta MIDI
  queda pendiente de prueba.

## Fuera del prototipo inicial

- Convertir el prototipo directamente en plugin VST antes de validar el diseño
  musical.
- Producir el sonido final como instrumento propio; el destino final recibe
  MIDI y lo reproduce con su propio instrumento.
- Exigir sincronización con el clock del DAW en el primer prototipo; el
  borrador propone tempo interno propio.
- Para la integración futura del plugin, sincronizar el tempo con el BPM del
  DAW y contemplar control de relaciones temporales (múltiplos, fracciones o
  variaciones respecto del tempo del host). Los valores y el comportamiento
  exactos quedan pendientes en QA-20.
- Aceptar acordes o varias notas simultáneas como entrada del prototipo; la
  persona confirmó una nota de entrada y varias notas generadas como arreglo.
- Usar una progresión de acordes en la primera validación musical.
- Fijar ahora formato de presets o curvas de controles; siguen pendientes.
- Guardar capturas, patrones, locks o macros entre sesiones; la persistencia se
  evaluará después de validar el flujo musical.

## Criterio de validación musical

La prueba inicial será sostener una nota durante 30 segundos en tres intentos.
En cada escucha se anotará si el resultado se percibe como arreglo, loop o
caos, junto con comentarios libres. No habrá una puntuación ni un umbral
automático de aprobación; las observaciones servirán para ajustar el motor.
Los clips de referencia se posponen hasta escuchar el primer prototipo.

## Trazabilidad a `docs/00-origen.md`

| Requisito de esta spec | Evidencia |
|---|---|
| Secuenciar desde una nota disparadora | “un programa que componga en MIDI algo tipo Cthulhu que funcione como sequencer”; “la secuencia suene en la nota de esa tecla” |
| Crear líneas/arreglos para improvisar con una nota | “se puedan crear líneas y arreglos sencillos para improvisar tocando una sola nota” |
| Evitar monotonía sin perder armonía | “sea armonioso pero no se sienta tan monótono a la vez” |
| Variación menos convencional con controles simples | “se puedan introducir variaciones menos convencionales pero que los controles sean simples” |
| Ajustes manuales localizados | “introducir variaciones específicas en un paso o momento específico” |
| Capturar ritmo independientemente de la melodía | “capturar en qué instantes se pulsa, así uno puede fabricar ritmos pulsando una sola tecla y después superponer la melodía encima” |
| Escuchar durante el diseño | “si quiero probarlo tiene que sonar, si no estaría ciego diseñándolo” |
| Enviar MIDI a instrumentos externos | “también para otros instrumentos VST, o sea el MIDI out y todo eso” |
| Validar antes del plugin | “ir validando la idea antes de pasarlo a un VST” |
| Dejar abierta la extensión a varias notas | “el diseño base es en una nota, pero no debe ser limitante, para que a futuro se pueda usar con dos [notas]” |
| Meta final: plugin VST cargable desde un DAW | Confirmación posterior de la persona: “el producto final sera un vst que se carga desde un daw” |
| Primer host y sistema operativo | Confirmación posterior de la persona: “fl 12” y “windows 10” |
| Formato/host de plugin a evaluar después del core | Confirmación posterior de la persona: “fl 12” y “vst2”; sujeto a validación al iniciar el port |

Algunos criterios operativos —120 BPM, ciclo de 4 compases, 4/4, grilla,
QWERTY y comportamiento de locks/captura— no son citas literales del origen
congelado. Se acordaron después mediante las respuestas registradas en
`docs/qa.md`; no se atribuyen al origen. Los valores iniciales de macros y la
API concreta de audio de Windows siguen abiertos. La compatibilidad del
formato/host del plugin se revisará en su historia.
