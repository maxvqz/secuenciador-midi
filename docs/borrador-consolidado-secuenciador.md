# Borrador consolidado — análisis previo del secuenciador MIDI

> Este documento junta en un solo lugar lo que ya se pensó y quedó resuelto
> en los intentos anteriores (9 documentos + glosario), **antes** de empezar
> a usar la plantilla `agentic-flow-base`. No reemplaza `docs/00-origen.md`
> (esa es la fuente de la intención original, en palabras textuales, y no se
> toca). Esto es la destilación del *análisis técnico/musical* que se hizo
> a partir de esa intención.
>
> Lo que acá aparece como contenido es análisis ya maduro. Lo que faltaba
> redactar en los documentos originales **no se incluyó** — está listado al
> final, en "Huecos abiertos", para no confundir lo pensado con lo pendiente.

---

## 1. Visión y principios no negociables

Un generador de MIDI que, a partir de una sola nota (tecla o MIDI-in),
produce líneas y arreglos musicales completos — melodía y ritmo — pensados
para improvisar. No es un sintetizador: el audio final lo produce otro
instrumento (VST u hardware) que recibe el MIDI generado.

**Qué NO es (alcance explícito):**
- No es un plugin instrumento con sonido propio — es un generador/secuenciador
  MIDI. El sonido lo pone el VST de destino.
- No es un arpegiador de patrón fijo transportado — la armonía y el ritmo se
  construyen con contexto, no solo transposición.
- La primera versión no necesita sincronizarse al clock del DAW: corre a su
  propio tempo interno.

**Principios no negociables** (cualquier feature nueva se chequea contra esta
lista; si choca con uno, se discute explícitamente, no se cuela por omisión):

1. Si hay que elegir entre "más sofisticado" y "control simple", gana control
   simple.
2. El usuario toca UNA nota, no un acorde — la armonía y el ritmo los arma el
   sistema, salvo intervención puntual (ver principio 5).
3. El resultado debe sonar como un arreglo, nunca como random puro ni como
   loop fijo.
4. Los controles son macro (pocos y expresivos), nunca microparamétricos.
5. El ajuste fino manual siempre tiene que estar disponible.
6. Las variaciones "raras" son intencionales y controladas, no accidentales.
7. El ritmo tiene la misma importancia que la melodía.
8. El sistema es agnóstico del instrumento final — todo lo que genera es MIDI
   de salida.
9. El diseño musical se valida antes de convertirse en plugin.

---

## 2. Diseño musical

El motor se piensa en capas, todas leyendo del mismo contexto en común:

```
[Input: tecla/MIDI-in]
   → [Contexto Armónico y Temporal]
   → [Motor Generativo: Melodía + Ritmo]
   → [Capa de Locks / Ajuste fino]
   → [Output: MIDI-out]
```

### Contexto armónico
Existe un marco común (escala/modo activo, y opcionalmente una progresión de
acordes lenta e independiente). Cada nota disparada actúa como **ancla**: el
generador construye el patrón en referencia a esa ancla *y* al contexto
activo. Esto resuelve también la polifonía — varias teclas a la vez generan
líneas distintas, pero coherentes entre sí porque comparten contexto.

### Capa melódica
- Pesos por grado: mayor probabilidad en tónica/3ra/5ta, menor en tensiones
  (séptimas, novenas, tritono, blue notes).
- **Mutación gradual**: el patrón muta levemente ciclo a ciclo (una nota, una
  octava, un salto), nunca se repite idéntico ni se regenera por completo.
- **Paseo ponderado (walk)**: en vez de un array fijo de intervalos, un
  recorrido por la escala con probabilidades (tipo Markov simple).
- **Momentos raros**: probabilidad baja y controlada de nota fuera de escala,
  para meter color sin dominar la mezcla.

### Capa rítmica
El ritmo recibe el mismo tratamiento que la melodía, no es una grilla fija de
fondo:
- Grid + probabilidad de silencio (introduce aire y fraseo).
- Patrón de acentos / velocity (simula groove humano).
- Duración / articulación (legato vs. staccato).
- Subdivisión variable (alternar 8vos/16avos/tresillos).
- Síncopa / desplazamiento.
- Mutación rítmica, igual que la melódica.
- **Polifonía como arreglo rítmico**: cada línea simultánea puede tener su
  propia densidad (grave espaciada, aguda densa) — eso da sensación de
  arreglo, no de varios arpegiadores superpuestos.

### Captura de ritmo por interpretación
Tercera fuente de ritmo (además de generado y fijado manualmente): el usuario
fabrica un patrón rítmico tocando, desacoplando el "cuándo" del "qué".
- Modo de captura con tecla dedicada; cualquier tecla durante la grabación
  solo marca instantes, no notas.
- Duración de tramo libre o fija.
- Cuantización ajustable con un único control (0% crudo, 100% a grilla).
- El patrón capturado convive con el generador como semilla de alta
  probabilidad, pero puede mutar levemente con el tiempo (consistente con
  "nunca monótono", incluso en algo fabricado por el usuario).
- Se guarda como unidad reutilizable, asignable a cualquier tecla/slot —
  habilita fabricar varios ritmos (bajo, percusión, lead) por separado y
  después improvisar melodía encima, con el timing ya resuelto.

### Capa de locks (ajuste fino manual)
Sistema único de "parameter locks" que aplica tanto a melodía como a ritmo
(incluido lo capturado):
- Cada step está en modo **auto** por defecto.
- Se puede pinear: nota/grado, velocity, duración, o silencio forzado.
- Cada lock tiene su propia probabilidad de respetarse (no es 100% rígido).
- Slots de variación / fills: versión alternativa disparable manualmente o
  con baja probabilidad automática.

### Macro-controles

| Control | Mueve por debajo |
|---|---|
| Mood / Escala | Escala/modo activo |
| Densidad | Probabilidad de silencio, subdivisión, notas por compás |
| Tensión | Probabilidad de grados tensos / fuera de escala |
| Variación | Velocidad de mutación gradual (melódica y rítmica) |

---

## 3. Arquitectura — lo ya decidido

- **Separación diseño/plugin**: compilar y recargar un plugin JUCE/C++ cada
  vez que se prueba un cambio de lógica musical es lento. El motor es, en
  esencia, un problema de lógica musical — se valida completo en un
  prototipo liviano, y recién se porta a JUCE cuando el diseño se siente
  sólido.
- **Opciones de tecnología para el prototipo** (dos caminos razonables, sin
  construir el VST todavía):
  - Python con `mido` + `python-rtmidi`: rápido para iterar lógica sin UI.
  - JavaScript/Web MIDI API (`navigator.requestMIDIAccess`): más fácil de
    sumarle una UI visual (teclado en pantalla, sliders) para iterar viendo y
    tocando en tiempo real.
  - Ambos hablan con DAWs reales a través de un puerto MIDI virtual.

*(El diagrama de módulos como cajas negras con input/output todavía no se
redactó — ver "Huecos abiertos".)*

---

## 4. MIDI I/O — lo ya decidido

- **Puentes prototipo → DAW**: `loopMIDI` en Windows (gratis), `IAC Driver`
  en Mac (ya incluido en Audio MIDI Setup). En el DAW se crea una pista con
  cualquier VST, y como entrada MIDI se elige ese puerto virtual.
- **Input alternativo durante el prototipo**: el teclado QWERTY de la
  computadora puede actuar como piano (mapeo tipo tracker), sin depender de
  tener un controlador MIDI físico a mano. Compatible con ambas vías
  tecnológicas (Python o Web MIDI).

*(Mapeo detallado de note-on/off a "disparo de secuencia", manejo fino de
polifonía de entrada y consideraciones de canal MIDI todavía no se
redactaron — ver "Huecos abiertos".)*

---

## 5. Roadmap (esqueleto, no detallado)

1. Prototipo (web o Python) con motor generativo básico, sin locks todavía.
2. Agregar capa de locks y captura de ritmo por interpretación.
3. Validación musical (sesiones de prueba, ver sección 6).
4. Congelar arquitectura final del motor, agnóstica de lenguaje.
5. Port a JUCE/C++ como plugin MIDI FX (VST3/CLAP).
6. Pulido de UI del plugin final.

*(Faltan criterios de "salida" de cada fase y asignación de tiempos/responsables
si se suman colaboradores — ver "Huecos abiertos".)*

---

## 6. Plan de validación

**Criterio central** (no "¿funciona técnicamente?", sino):
> Tocando una sola nota sostenida 30 segundos: ¿se siente como que estoy
> improvisando con una banda, o como que apreté un botón de loop?

Si la respuesta se desvía hacia "loop" o hacia "caos", el motor se alejó de
la esencia del proyecto, aunque el código funcione perfecto.

**Método de referencia sonora**: carpeta `/reference` con clips cortos de
audio/MIDI — referencias positivas (comportamiento deseado, pueden incluir
clips de generadores existentes como el Cthulhu de Xfer) y negativas (loop
repetitivo, generador caótico), para que un colaborador entienda el
"feeling" buscado escuchando, no solo leyendo.

---

## 7. Glosario de dominio

- **Ancla** — la nota disparada por el usuario, sobre la que el generador
  construye el patrón.
- **Contexto armónico** — escala/modo activo (y progresión de acordes, si la
  hay) del que leen todas las líneas generadas simultáneamente.
- **Mood** — macro-control que selecciona la escala/modo activo.
- **Densidad** — macro-control que mueve probabilidad de silencio y
  subdivisión rítmica.
- **Tensión** — macro-control que mueve la probabilidad de notas/grados
  disonantes.
- **Variación** — macro-control que mueve la velocidad de mutación gradual.
- **Mutación gradual** — cambio leve del patrón ciclo a ciclo.
- **Lock (parameter lock)** — fijar manualmente un valor en un step
  específico, con probabilidad propia de respetarse.
- **Fill / slot de variación** — versión alternativa de un paso o fragmento,
  disparable manualmente o con baja probabilidad automática.
- **Captura de ritmo por interpretación** — grabar instantes de tiempo
  tocando una tecla, sin importar la nota, para fabricar un patrón rítmico
  reutilizable.
- **Cuantización** — fuerza con la que un ritmo capturado se ajusta a la
  grilla (0% crudo, 100% a grilla).
- **MIDI FX** — categoría de plugin que procesa/genera MIDI sin producir
  sonido propio.

---

## 8. Formato de ADR a seguir (sin decisiones reales tomadas todavía)

```
### [Fecha] Título corto de la decisión
**Decisión:** qué se eligió.
**Alternativas consideradas:** qué otras opciones se evaluaron.
**Por qué:** razón técnica.
**Protege:** qué principio o necesidad de 00-origen.md / sección 1 de este
documento resguarda esta decisión.
```

No hay decisiones reales tomadas todavía — solo el formato a usar en cuanto
se cierre la primera (ej. qué vía de prototipo se elige: Python o Web MIDI).

---

## 9bis. Ajustes post-migración (posteriores al análisis original — no renumerar lo de arriba)

> Estas dos ideas surgieron *después* de retomar el proyecto con la plantilla
> nueva, no formaban parte del análisis original (secciones 1-8). Se agregan
> acá aparte, con fecha, para no mezclarlas con lo ya cerrado ni generar
> confusión sobre qué es viejo y qué es nuevo. Las palabras textuales están
> en `docs/00-origen.md`, sección "Post-migración".

**[2026-12] Synth mínimo para no diseñar "a ciegas"**
El plan de validación (sección 6) asume que ya se puede escuchar el
resultado — pero el roadmap (sección 5) no resuelve con qué suena el
prototipo mientras se prueba. Depender del DAW abierto con un VST cargado
para cada prueba chica genera demasiada fricción para iterar la lógica
musical. Ajuste: el prototipo debería tener un synth mínimo interno (una
onda simple, no el VST final) para escuchar de entrada mientras se programa;
el MIDI-out hacia un DAW/VST real queda como un paso aparte, para cuando se
quiera probar con sonidos reales o se quiera validar la salida MIDI en sí.
Esto matiza el principio 8 de la visión ("agnóstico del instrumento final"):
agnóstico para la versión final, pero con sonido propio mínimo durante el
desarrollo.

**[2026-12] El diseño en una nota no debe ser limitante a futuro**
El diseño de las secciones 1 y 2 está pensado con una sola nota como ancla
por disparo. Eso sigue siendo correcto como punto de partida (principio 2 de
la visión: "el usuario toca UNA nota"), pero la arquitectura (sección 3, hoy
pendiente de redactar en detalle) debería dejar la puerta abierta a extender
el "ancla" a dos o más notas simultáneas (acordes como disparador) sin
rehacer el motor generativo desde cero. No implica construir esto ahora —
implica no cerrar el modelo de datos ni el contexto armónico de una forma que
asuma "una sola nota" de forma rígida en el código.

---

## 9. Huecos abiertos (nada de esto es análisis hecho — es lo que falta pensar)

- Diagrama de módulos como cajas negras (input/output de cada uno).
- Esquemas de datos concretos: patrón, step, patrón de ritmo capturado,
  preset (formato JSON u otro).
- Mapeo detallado de note-on/off a comportamiento exacto (¿corta en seco al
  soltar? ¿termina el ciclo? ¿hace fade?).
- Rango y curva exacta de cada macro-control; mapeo macro → parámetros
  internos.
- Diseño de interacción de la grilla de locks (click simple vs. sostenido,
  etc.) y del modo de captura de ritmo (feedback visual, nombrado de
  patrones).
- Criterios de "salida" de cada fase del roadmap.
- Primera decisión técnica real a tomar: ¿Python o Web MIDI para el
  prototipo? (hoy están las dos opciones descritas, pero no elegida ninguna)
