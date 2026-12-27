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
poder escucharse mediante un synth mínimo antes de convertirse en el plugin
final. El primer entorno de prueba es FL Studio 12 en Windows 10; el formato
objetivo para cargarlo en ese host es VST2. La viabilidad de generarlo con
JUCE y de enrutar su MIDI a otro instrumento debe verificarse.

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
- La entrada MIDI acepta todos los canales y notas válidas de 0 a 127. El
  teclado QWERTY ofrece una octava cromática desde Do4.
- El generador se limita a pitches MIDI válidos (0–127), velocity válida
  (1–127) y duración positiva. Si loopMIDI no está disponible, se informa el
  error y el synth interno sigue funcionando.
- La captura rítmica empieza y termina con un control de la interfaz; cada
  pulsación durante la captura marca un instante, no una nota.
- La captura dura hasta detenerla manualmente. El patrón capturado guía la
  generación como semilla rítmica fuerte y puede mutar levemente entre ciclos.
- Los datos del prototipo, incluidas capturas, existen solo durante la sesión;
  no se guardan al cerrar la aplicación.
- La UI del prototipo será funcional y mínima: selector de escala/modo, tres
  macros, captura y cuantización, grid de locks/fills, estado/selección del
  puerto MIDI y acceso al synth interno. El pulido visual queda para después.
- La cuantización mueve cada evento proporcionalmente desde su instante
  original hacia el punto más cercano de la grilla: 0% no lo mueve y 100% lo
  ajusta por completo.
- Mood/Escala elige escala o modo; Densidad (0–100) ajusta cantidad y
  subdivisión de eventos; Tensión (0–100) aumenta el uso de grados tensos y,
  en valores altos, la probabilidad controlada de notas fuera de escala;
  Variación (0–100) aumenta la mutación entre ciclos sin perder coherencia.
- Los valores iniciales de las macros se ajustarán después de escuchar el
  primer prototipo.
- Cada paso puede fijar nota/grado, velocity, duración o silencio. Cada lock
  tiene una probabilidad independiente de respetarse entre 0% y 100%; al
  desactivarlo, el paso vuelve a Auto.
- Los pitches bloqueados deben ser MIDI válidos (0–127), velocity debe estar
  entre 1 y 127 y la duración debe ser positiva.
- Un lock tiene prioridad sobre un fill: el fill modifica solo los pasos sin
  lock activo.
- La generación se mantiene mientras se sostiene la nota disparadora; al
  soltarla, termina el ciclo actual y libera las notas generadas.
- Un nuevo disparo durante una frase libera la frase anterior y reinicia la
  generación desde la nueva nota.
- El contexto armónico inicial usa una escala o modo; las progresiones de
  acordes quedan fuera de la primera versión.
- No se genera una frase hasta seleccionar una escala o modo. Si el contexto
  cambia durante una frase, se libera y reinicia de inmediato con la nueva
  escala, conservando la nota disparadora.
- La prueba inicial usa tempo interno fijo de 120 BPM y un ciclo generativo de
  4 compases; no se sincroniza al clock del DAW.
- La grilla rítmica inicial usa compás 4/4 con corcheas y semicorcheas; los
  tresillos quedan fuera de la primera validación.
- No cerrar el diseño a una futura extensión a más de una nota de entrada;
  esa extensión no es requisito de la primera versión.

## Dentro de alcance

- Prototipo inicial activado por una nota, con generación de melodía y ritmo
  en un contexto armónico compartido; la salida puede contener varias notas.
- Primer ciclo generativo de 4 compases a 120 BPM fijo.
- Compás 4/4 con corcheas y semicorcheas; sin tresillos en la primera versión.
- Entrada de la nota disparadora desde teclado de computadora y controlador
  MIDI; la octava QWERTY empieza en Do4 y se acepta cualquier canal/nota MIDI
  válida de entrada.
- Variación entre ciclos que evite tanto la repetición idéntica como el azar
  sin control.
- Controles de alto nivel para orientar el carácter, la densidad, la tensión
  y la variación, con los mapeos definidos en los principios de producto.
- Ajuste manual de un paso o momento específico, aplicable a melodía o ritmo.
- Captura de instantes rítmicos tocando una tecla, separando el momento del
  evento de la nota que se genere después.
- Captura manual de duración variable y reutilización del patrón como semilla
  rítmica con mutación leve.
- Locks por paso para nota/grado, velocity, duración o silencio, con
  probabilidad independiente y retorno a Auto al desactivarlos.
- Fills que varían pasos no bloqueados, sin sobrescribir locks activos.
- Synth mínimo interno para escuchar el prototipo y salida MIDI por un puerto
  virtual loopMIDI para usar instrumentos externos.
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
| Formato objetivo para FL Studio 12 | Confirmación posterior de la persona: “vst2” |

Algunos criterios operativos —120 BPM, ciclo de 4 compases, 4/4, grilla,
QWERTY/loopMIDI y comportamiento de locks/captura— no son citas literales del
origen congelado. Se acordaron después mediante las respuestas registradas en
`docs/qa.md`; no se atribuyen al origen. Los valores iniciales de macros y la
compatibilidad/licencia JUCE siguen abiertos.
