# Historias candidatas

> Borrador de Fase 2. Las historias describen el orden de valor, no autorizan
> a implementar todavía. Resolver las preguntas QA pertinentes y completar el
> Walking Skeleton antes de iniciar la Historia 1.

## Historia 1 — Explorar una frase generada desde una nota

**Como** persona que quiere improvisar,
**quiero** disparar una frase musical desde una nota,
**para** evaluar si el generador produce una línea útil y no un loop o azar.

**Criterios de aceptación:**
- [ ] Camino feliz: con una entrada válida desde QWERTY o controlador MIDI y
  una escala/modo seleccionado, se genera una frase MIDI con melodía y ritmo
  anclados a esa entrada; se escucha con el synth interno y se envía por
  loopMIDI.
- [ ] La UI permite seleccionar escala/modo y elegir/verificar el puerto
  loopMIDI sin requerir pulido visual.
- [ ] La entrada del controlador acepta todos los canales y notas 0–127; el
  QWERTY ofrece una octava cromática desde Do4.
- [ ] La salida contiene pitches 0–127, velocity 1–127 y duraciones positivas.
  Si loopMIDI no está disponible, se informa el error sin cortar el synth.
- [ ] La prueba inicial usa un ciclo de 4 compases en 4/4 a 120 BPM, con
  corcheas y semicorcheas. Se realizan tres escuchas de 30 segundos con la
  nota sostenida y se registran observaciones de arreglo/loop/caos.
- [ ] Note On inicia la frase; Note Off la detiene al finalizar el ciclo actual
  y libera las notas generadas. Un nuevo disparo libera la frase anterior y
  reinicia desde la nueva nota.
- [ ] Error: sin un disparo válido, no se inicia una frase ni se emite un
  note-on nuevo.
- [ ] Borde: las notas generadas permanecen dentro del rango MIDI válido
  definido en `spec.md`.
- [ ] Validación musical: ciclos sucesivos varían sin regenerar todo al azar
  ni repetir una copia idéntica; se evalúan con el protocolo de `spec.md`.

**Bloqueada por:** QA-14 y el Walking Skeleton.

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
  notas MIDI producidas.
- [ ] Secuencia: esta historia empieza después de validar las historias 1-4 y
  congelar el motor. VST2 se usa para la prueba local en FL Studio 12; VST3
  queda como opción futura si se decide distribuir, sujeto a prueba en un host
  compatible.
- [ ] Error: si el DAW o formato elegido no puede cargar el plugin, el fallo
  queda identificado en la validación de compatibilidad; no se considera
  logrado por una compilación exitosa solamente.
- [ ] Borde: al detener o volver a iniciar el transporte no quedan notas
  generadas colgadas; la conducta exacta se define junto con QA-2 y QA-10.

**Bloqueada por:** validación de las historias 1–4, QA-13 y QA-14.

**Fuera de alcance de esta historia:** que el plugin produzca el sonido final
de instrumento; su salida principal es MIDI.
