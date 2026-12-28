# Preguntas abiertas (QA cruzado)

> Borrador de Fase 2. Estas preguntas no son requisitos ni decisiones. Al
> responderlas, actualizar `spec.md` o `stack.md` y dejar acá la referencia a
> la resolución; no reescribir la spec en bucle.

- [x] **QA-1 — Tecnología del prototipo:** Resuelta en `stack.md` y
  `decisiones.md`: motor C++ independiente, app standalone con synth seno y
  salida de audio nativa de Windows. No se elige JUCE ni un framework de
  plugins para validar el core; el port se aplaza hasta congelar el motor.
- [x] **QA-2 — Note-on/off:** Resuelta en `spec.md`: Note On inicia la frase,
  que continúa mientras se sostiene la nota; Note Off termina el ciclo actual
  y libera las notas generadas. Un nuevo disparo libera la frase previa y
  reinicia con la nueva nota.
- [x] **QA-3 — Contexto armónico:** Resuelta en `spec.md`: primera versión con
  escala/modo, sin progresión de acordes; no genera hasta que se elija una. Si
  cambia durante una frase, la libera y reinicia con el mismo ancla.
- [x] **QA-4 — MIDI y escucha:** Resuelta en `spec.md`: el core produce eventos
  MIDI internos y un synth seno los reproduce en el prototipo standalone. La
  entrada de controlador y salida MIDI a instrumentos externos quedan para la
  integración del plugin.
- [x] **QA-5 — Ritmo capturado:** Resuelta en `spec.md`: control de interfaz
  para iniciar/detener, duración manual, pulsaciones como marcas temporales,
  semilla fuerte con mutación leve y cuantización proporcional desde 0% (crudo)
  hasta 100% (punto de grilla más cercano).
- [x] **QA-6 — Locks y fills:** Resuelta en `spec.md`: locks por paso para
  nota/grado, velocity, duración o silencio, cada uno con probabilidad 0–100%;
  al quitarlo vuelve a Auto. El lock gana frente al fill.
- [ ] **QA-7 — Macros:** Mood/Escala elige el contexto; Densidad, Tensión y
  Variación usan 0–100 con los mapeos definidos en `spec.md`. Ajustar valores
  iniciales y comportamientos límite pertenece a Historia 4, después de
  validar el modelo base. No bloquea el cierre de Historia 1; si hay controles
  macro visibles allí, pueden quedar como placeholders sin influir en esa
  validación.
- [x] **QA-8 — Validación musical:** Resuelta en `spec.md`: tres pruebas de
  30 segundos con una nota sostenida; anotar arreglo/loop/caos y comentarios,
  sin puntuación automática. Los clips de referencia se posponen hasta
  escuchar el primer prototipo.
- [x] **QA-9 — Datos y presets:** Resuelta en `spec.md`: el prototipo no
  persiste datos entre sesiones; capturas y demás estado viven solo en memoria.
  La persistencia se reconsiderará después de validar el flujo musical.
- [x] **QA-10 — Tiempo musical:** Resuelto en `spec.md`: BPM ajustable en el
  prototipo standalone, prueba inicial a 120 BPM, ciclo de 4 compases en 4/4
  y grilla inicial de corcheas y semicorcheas; sin sync al DAW ni tresillos
  en la primera validación. Rango y respuesta al cambiar tempo quedan en QA-23.
- [x] **QA-11 — Límites de salida:** Resuelta en `spec.md`: los eventos
  internos tienen pitch 0–127, velocity 1–127 y duración positiva. No se
  requiere loopMIDI para validar el motor.
- [x] **QA-12 — Interfaz:** Resuelta en `spec.md`: UI funcional mínima con
  escala/modo, macros, captura/cuantización, grid de locks/fills y acceso al
  synth interno; no incluye puertos MIDI externos en el prototipo.
- [ ] **QA-13 — Formato y compatibilidad del plugin:** La persona indicó FL
  Studio 12 y VST2 como objetivo inicial del producto. Esta decisión no afecta
  la validación del core y se revisará al comenzar el port: confirmar host,
  formato, disponibilidad/licencia del SDK y una prueba real de ruteo MIDI a
  otro instrumento. No asumir que una compilación exitosa demuestra
  compatibilidad.
- [ ] **QA-14 — Licencia de JUCE (condicional):** No bloquea el prototipo ni
  está elegido JUCE. Si se selecciona para el plugin, revisar la EULA vigente
  y su aplicación al código combinado y a la distribución antes de incorporarlo.
  Fuentes: [plan JUCE](https://juce.com/get-juce/),
  [EULA §2.3](https://juce.com/legal/juce-9-licence/#Licensing-Restrictions).
- [x] **QA-15 — Entrada del prototipo:** Resuelta en `spec.md`: teclado QWERTY
  cromático desde Do4. La entrada de controlador MIDI queda para la integración
  del plugin.
- [x] **QA-16 — Salida de audio en tiempo real del prototipo:** Resuelta en
  `stack.md` y `decisiones.md`: usar WASAPI, API nativa de Windows, para
  reproducir el synth seno sin JUCE ni una dependencia de audio de terceros.
  La salida WASAPI no se reutiliza en el plugin; el core y su contrato de
  eventos sí. La persona ejecutó `ejecutar.cmd` y confirmó que el tono se oye.
- [x] **QA-17 — Mapeo del teclado QWERTY:** Resuelta en `spec.md`:
  A-W-S-E-D-F-T-G-Y-H-U-J-K dispara Do4–Do5, MIDI 60–72.
- [x] **QA-18 — Escalas/modos iniciales:** Resuelta en `spec.md`: mayor/jónico
  y menor natural/eólico en la primera validación.
- [x] **QA-19 — Relación entre ancla y contexto armónico:** Resuelta en
  `spec.md`: el primer disparo establece la tónica del contexto compartido;
  los disparos posteriores actúan como anclas dentro de esa misma escala y no
  cambian la tonalidad (QA-21). No hay un selector tonal separado en esta
  historia.
- [ ] **QA-20 — Tempo sincronizado en el plugin:** El prototipo standalone
  tendrá BPM ajustable y no sincroniza con el DAW. Para la integración futura,
  la persona pide sincronizar con el BPM del host y contemplar múltiplos,
  fracciones o variaciones de ese tempo. Antes de implementarlo, definir qué
  relaciones estarán disponibles, cómo se controla el tempo relativo y cómo
  se responde a los cambios de tempo del host.
- [x] **QA-21 — Secuencias derivadas por tecla:** Resuelta y confirmada por
  la persona. Modelo B: existe un contexto armónico fijo (la escala/modo
  elegido). El primer disparo establece la tónica de ese contexto; los
  siguientes disparos son anclas dentro de la misma escala. Cada secuencia por
  tecla hereda de la base la rejilla rítmica, subdivisión, densidad y carácter
  de los macros activos, pero recalcula sus pitches ponderando los grados
  cercanos al ancla (QA-21.1): no transpone el contorno interválico de la base.
  La secuencia queda asociada a su tecla y se reutiliza al volver a dispararla
  (QA-26). El Modelo A (cada tecla se convierte en su propia tónica) queda
  disponible como modo alternativo por tecla (QA-24).
  **Procedencia:** esta resolución no es una cita de `00-origen.md`; surge de
  un análisis posterior en conversación con el asistente, comparando ambos
  modelos con ejemplos (Do→Re, Do→Fa, Do→Si, Do→Do♯) contra el principio del
  borrador consolidado de que cada nota disparada actúa como ancla dentro del
  contexto armónico activo, coherente con el deseo del origen de que "la
  secuencia suene en la nota de esa tecla". La persona confirmó el Modelo B
  como comportamiento por defecto.
- [x] **QA-21.1 — Anclas cromáticas:** Si la nota disparadora no pertenece a la
  escala activa, su secuencia derivada reparte su peso entre los grados
  diatónicos vecinos, ponderados por la distancia en semitonos a cada uno. Si
  está equidistante (Do♯ entre Do y Re en Do mayor), el reparto es 50/50; no
  requiere una regla separada.
  **Procedencia:** decisión confirmada por la persona en conversación; no
  proviene del origen ni de la spec original.
- [x] **QA-21.2 — Sonido del ancla cromática:** En Historia 1, la nota
  cromática disparadora no suena en la secuencia generada: solo orienta el
  reparto definido en QA-21.1 y la secuencia permanece 100% diatónica. Como
  extensión futura, cada tecla cromática podrá alternar este comportamiento
  (QA-25).
  **Procedencia:** decisión confirmada por la persona en conversación para
  mantener simple el comportamiento por defecto de Historia 1.
- [x] **QA-22 — Visualización del ciclo:** La secuencia de notas debe
  visualizarse en tiempo real como piano-roll: tiempo en el eje horizontal,
  pitch en el vertical y playhead. Implementada con Win32/GDI en la ventana
  standalone, conectada al reproductor y con controles de escala y BPM. La
  compilación, cppcheck y validación manual de UI/audio pasan: piano-roll y
  playhead en marcha, selector de escala, cambio 120→90 BPM al siguiente ciclo,
  liberación al terminar el ciclo y cierre con Esc (2026-12-27). La calibración
  de macros queda fuera (QA-7).
- [x] **QA-23 — Control de BPM standalone:** Resuelta en `spec.md`: control
  entero de 40–240 BPM, pasos de 1 BPM, valor inicial de 120 BPM y cambios
  aplicados al inicio del siguiente ciclo. El ciclo conserva 4 compases en 4/4.
- [ ] **QA-24 — Selector de modo armónico por tecla (A/B):** Confirmado por
  la persona: cada tecla puede fijar su modo armónico entre Ancla (Modelo B,
  default) y Tónica propia (Modelo A), como atributo persistente de su secuencia
  derivada, al mismo nivel que sus locks. Cuando conviven teclas en A y B
  sonando a la vez, el resultado es deliberadamente menos consonante; se acepta
  porque es una elección del usuario sobre esa tecla, no el comportamiento por
  defecto. Queda para Historia 3, junto con locks y fills, para no mezclar
  variables de validación con Historia 1. Falta definir la representación
  visual exacta del modo activo en la UI y el detalle de implementación en el
  código C++ actual.
  **Procedencia:** tanto la existencia de los Modelos A/B como la idea del
  selector por tecla surgieron en conversación con el asistente, no del origen
  congelado. La persona confirmó la idea; quedan abiertos solo los detalles de
  UI e implementación mencionados arriba.
- [ ] **QA-25 — Selector de timbre cromático por tecla:** Propuesta: cada tecla
  cromática puede alternar entre “nunca suena” (default) y “puede sonar como
  color”, como atributo persistente de su secuencia derivada, al mismo nivel
  que QA-24, locks y fills. Corresponde a Historia 3; no cambia los criterios
  de Historia 1.
  **Procedencia:** propuesta surgida en conversación; pendiente de confirmación
  final al llegar a Historia 3.
- [x] **QA-26 — Reutilización de la secuencia por tecla:** Al volver a
  disparar una tecla, se retoma su secuencia existente con las mutaciones
  acumuladas entre ciclos y las ediciones manuales; no se regenera desde cero.
  Esto reemplaza la propuesta inicial de conservar solo algunas notas y dejar
  que las demás cambien al volver a disparar. La secuencia permanece en memoria
  durante la sesión, sin guardado entre sesiones (QA-9).
- [x] **QA-27 — Edición manual de notas en Historia 1:** El piano-roll permite
  arrastrar una nota para cambiar pitch/posición y redimensionarla para cambiar
  duración. Las ediciones pertenecen a la secuencia de esa tecla y se conservan
  entre ciclos y al volver a dispararla (QA-26).
- [x] **QA-28 — Tecnología de UI standalone:** Resuelta en `stack.md` y
  `decisiones.md`: Win32/GDI nativo, sin dependencias externas. La UI es un
  adaptador separado; su código de ventana no se reutiliza en el plugin.
- [x] **QA-29 — Elementos heredados por secuencia derivada:** Resuelta en
  QA-21: se hereda la rejilla rítmica, subdivisión, densidad y carácter de los
  macros activos; los pitches se recalculan alrededor del ancla, no se
  transporta el contorno interválico de la base.
- [x] **QA-30 — Regenerar secuencias desde la UI:** Confirmado por la persona:
  un control renueva la secuencia base y las secuencias de todas las teclas
  usando otra semilla. Un historial común permite deshacer, en orden
  cronológico, tanto una regeneración completa (restaurando también las
  ediciones anteriores) como ediciones manuales de notas. El historial conserva
  las últimas 32 acciones.
  **Procedencia:** decisión surgida y confirmada durante la prueba manual de
  Historia 1.
