# Historias candidatas

> Borrador de Fase 2. Las historias describen el orden de valor, no autorizan
> a implementar todavía. Resolver las preguntas QA pertinentes y completar el
> Walking Skeleton antes de iniciar la Historia 1.

## Historia 1 — Explorar una frase generada desde una nota

**Como** persona que quiere improvisar,
**quiero** disparar una frase musical desde una nota,
**para** evaluar si el generador produce una línea útil y no un loop o azar.

**Criterios de aceptación:**
- [ ] Camino feliz: con una entrada QWERTY válida y una escala/modo
  seleccionado, el motor reproduce la secuencia propia de esa tecla, derivada
  de la secuencia base, y mantiene la coherencia armónica; se escucha mediante
  el synth seno interno.
- [x] La UI muestra en tiempo real la secuencia de notas como piano-roll
  (tiempo horizontal, pitch vertical y playhead)
  y expone la escala/modo, el BPM y el synth necesarios para validar el ciclo.
  Los macros no necesitan estar calibrados para cerrar esta historia (QA-7);
  si aparecen pueden quedar como placeholders. No requiere pulido visual ni
  puertos MIDI externos.
- [ ] La UI permite elegir mayor/jónico o menor natural/eólico; la nota
  disparadora es la tónica de la escala.
- [ ] El mapeo A-W-S-E-D-F-T-G-Y-H-U-J-K dispara Do4–Do5 (MIDI 60–72). La
  entrada desde un controlador MIDI se posterga a la integración del plugin.
- [ ] Los eventos internos contienen pitches 0–127, velocity 1–127 y
  duraciones positivas; se escuchan en tiempo real mediante la salida de audio
  nativa de Windows.
- [ ] El BPM es ajustable de 40 a 240 en pasos de 1 BPM; el valor inicial es
  120 BPM y los cambios se aplican al inicio del siguiente ciclo (QA-23). El
  ciclo dura 4 compases en 4/4, con corcheas y semicorcheas.
- [x] Se realizan tres escuchas de 30 segundos con la nota sostenida y se
  registran observaciones de arreglo/loop/caos.
- [ ] Note On inicia el ciclo; Note Off termina el ciclo actual y libera las
  notas generadas. Una nueva tecla libera la reproducción anterior y usa su
  propia secuencia derivada de la base; cada secuencia permite mutar y editar
  sus notas. Los detalles de creación y reutilización se definen en QA-21.
- [ ] «Nueva semilla» renueva la base y las secuencias de todas las teclas;
  «Deshacer» revierte en orden cronológico las regeneraciones y ediciones
  manuales de notas, incluidas las ediciones previas a una regeneración (QA-30).
- [ ] El piano-roll distingue mover una nota de cambiar su duración mediante
  un asa rayada visible en el extremo derecho, cursores distintos y una ayuda
  breve en la UI.
- [ ] Error: sin un disparo válido, no se inicia una frase ni se emite un
  note-on nuevo.
- [ ] Borde: las notas generadas permanecen dentro del rango MIDI válido
  definido en `spec.md`.
- [ ] Validación musical: ciclos sucesivos varían sin regenerar todo al azar
  ni repetir una copia idéntica, sin romper la coherencia del ciclo base; se
  evalúan con el protocolo de `spec.md` y QA-21.

**Prerequisitos resueltos:** Walking Skeleton validado manualmente; decisiones
QA-17, QA-18 y QA-19 registradas en `spec.md`.

**Registro de validación manual (2026-12-27):**
- Se hicieron tres o más escuchas de alrededor de 30 segundos; la escala usada
  no quedó registrada.
- La variación entre ciclos se percibió coherente. No se identificó un motivo
  concreto; la persona comentó: «no en particular pero como nohay ajustes en
  los parametros supuse que es por que no se puede afinar tanto aun».
- Se confirmó que al soltar la tecla termina el ciclo actual y una nueva tecla
  reinicia desde otra nota.
- Se validó la UI Win32/GDI: piano-roll y playhead, selector de escala, cambio
  de 120 a 90 BPM aplicado al ciclo siguiente, fin de ciclo al soltar la tecla
  y cierre con Esc. El rango completo de BPM (40–240) aún no se probó
  manualmente.

**Fuera de alcance de esta historia:** plugin final, sincronización al clock
del DAW y soporte obligatorio de acordes como entrada.

## Historia 2 — Capturar y reutilizar un patrón rítmico

**Como** persona que quiere separar ritmo y melodía,
**quiero** grabar los instantes de mis pulsaciones y reutilizar ese patrón,
**para** improvisar una melodía sobre un ritmo que fabriqué.

**Criterios de aceptación:**
- [ ] Camino feliz: una captura produce eventos rítmicos que pueden repetirse
  y usarse con otra línea melódica durante la sesión actual.
- [ ] La captura comienza y termina con un control de interfaz; cada pulsación
  durante la toma marca tiempo, no pitch. Su duración es manual, y el patrón
  se reutiliza como semilla rítmica con mutación leve.
- [ ] Un control ajusta la cuantización proporcionalmente de 0% (sin ajuste) a
  100% (punto de grilla más cercano).
- [ ] La UI mínima permite iniciar/detener la captura y ajustar cuantización.
- [ ] Error: una captura vacía no se guarda ni se reproduce como un patrón
  válido.
- [ ] Borde: la cuantización funciona en sus extremos de 0% y 100%, y el
  valor intermedio acerca proporcionalmente el evento al punto de grilla más
  cercano.

**Bloqueada por:** validación de Historia 1.

**Fuera de alcance de esta historia:** edición de audio, exportación de
archivos de audio y sincronización obligatoria al clock del DAW.

## Historia 3 — Ajustar pasos y crear variaciones controladas

**Como** persona que quiere ajustar una frase sin perder su comportamiento
generativo,
**quiero** fijar propiedades de pasos y activar variaciones,
**para** corregir momentos puntuales y crear fills intencionales.

**Criterios de aceptación:**
- [ ] Camino feliz: un paso puede fijar una propiedad acordada (nota/grado,
  velocity, duración o silencio) y la salida refleja ese ajuste.
- [ ] Cada lock tiene probabilidad independiente de 0–100%; 0% nunca aplica y
  100% siempre aplica. Desactivar un lock devuelve el paso a Auto.
- [ ] Si un fill y un lock afectan el mismo paso, prevalece el lock.
- [ ] La UI mínima ofrece un grid para editar locks y activar fills.
- [ ] Cada tecla permite elegir su modo armónico (Ancla o Tónica propia);
  el valor por defecto de toda tecla nueva es Ancla. La UI distingue
  visualmente qué teclas están en cada modo. Ver QA-24 sobre la procedencia
  de este criterio (propuesta del asistente, confirmada por la persona).
- [ ] Cada tecla cromática permite alternar si la nota disparadora puede sonar
  como color; el valor por defecto es que nunca suene y solo influya en la
  derivación diatónica. Ver QA-25; este criterio pertenece a Historia 3 y no
  modifica Historia 1.
- [ ] Error: un pitch o velocity bloqueados fuera del rango MIDI, o una
  duración no positiva, se rechazan con un error claro y sin emitir un evento
  MIDI inválido.
- [ ] Borde: las probabilidades 0% y 100% producen, respectivamente, los
  extremos definidos de no aplicar/aplicar el lock.

**Bloqueada por:** validación de las historias previas.

**Fuera de alcance de esta historia:** un editor de patrones de complejidad
no acordada o parámetros de bajo nivel expuestos como controles principales.

## Historia 4 — Orientar el carácter con macro-controles

**Como** persona que improvisa,
**quiero** cambiar el carácter, la densidad, la tensión y la variación con
pocos controles,
**para** obtener resultados expresivos sin configurar muchos parámetros.

**Criterios de aceptación:**
- [ ] Camino feliz: cada macro-control confirmado produce un cambio musical
  perceptible correspondiente a su definición.
- [ ] La UI presenta Mood/Escala y los controles de Densidad, Tensión y
  Variación, sin exigir un diseño visual final.
- [ ] Error: una selección fuera del rango documentado no deja el control en
  un estado inválido.
- [ ] Borde: los valores mínimos y máximos tienen comportamientos definidos y
  no producen silencio accidental ni una salida incontrolable.

**Bloqueada por:** QA-7.

**Fuera de alcance de esta historia:** controles microparamétricos como flujo
principal de uso.

## Historia 5 — Cargar el generador como VST en un DAW

**Como** persona que produce música en un DAW,
**quiero** cargar el secuenciador como plugin VST y recibir su MIDI en otro
instrumento,
**para** usar el generador dentro de mi flujo normal de producción.

**Criterios de aceptación:**
- [ ] Camino feliz: el host/formato acordados en QA-13 cargan el plugin, una
  nota de entrada dispara la generación y el instrumento de destino recibe las
  notas MIDI producidas por el núcleo reutilizado.
- [ ] Secuencia: esta historia empieza después de validar las historias 1-4 y
  congelar el motor. Se agrega un adaptador para el formato/host acordados;
  no se reutiliza la salida de audio nativa de Windows. La magnitud del trabajo
  de integración se confirma al elegir el SDK/framework y probar el host.
- [ ] Error: si el DAW o formato elegido no puede cargar el plugin, el fallo
  queda identificado en la validación de compatibilidad; no se considera
  logrado por una compilación exitosa solamente.
- [ ] Borde: al detener o volver a iniciar el transporte no quedan notas
  generadas colgadas; la conducta exacta se define junto con QA-2 y QA-10.
- [ ] Tempo: el plugin sigue el BPM del DAW y permite las relaciones temporales
  (múltiplos, fracciones o variaciones) que se definan en QA-20.

**Bloqueada por:** validación de las historias 1–4 y QA-13. QA-14 aplica solo
si se elige JUCE.

**Fuera de alcance de esta historia:** que el plugin produzca el sonido final
de instrumento; su salida principal es MIDI.
