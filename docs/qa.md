# Preguntas abiertas (QA cruzado)

> Borrador de Fase 2. Estas preguntas no son requisitos ni decisiones. Al
> responderlas, actualizar `spec.md` o `stack.md` y dejar acá la referencia a
> la resolución; no reescribir la spec en bucle.

- [x] **QA-1 — Tecnología del prototipo:** Resuelta en `stack.md` y
  `decisiones.md`: C++/JUCE standalone con synth mínimo; el plugin se aplaza
  hasta el paso 5, después de validar el motor. Falta confirmar los términos
  de JUCE Starter (QA-14).
- [x] **QA-2 — Note-on/off:** Resuelta en `spec.md`: Note On inicia la frase,
  que continúa mientras se sostiene la nota; Note Off termina el ciclo actual
  y libera las notas generadas. Un nuevo disparo libera la frase previa y
  reinicia con la nueva nota.
- [x] **QA-3 — Contexto armónico:** Resuelta en `spec.md`: primera versión con
  escala/modo, sin progresión de acordes; no genera hasta que se elija una. Si
  cambia durante una frase, la libera y reinicia con el mismo ancla.
- [x] **QA-4 — MIDI y escucha:** Resuelta en `spec.md`: synth interno y salida
  MIDI del prototipo por loopMIDI.
- [x] **QA-5 — Ritmo capturado:** Resuelta en `spec.md`: control de interfaz
  para iniciar/detener, duración manual, pulsaciones como marcas temporales,
  semilla fuerte con mutación leve y cuantización proporcional desde 0% (crudo)
  hasta 100% (punto de grilla más cercano).
- [x] **QA-6 — Locks y fills:** Resuelta en `spec.md`: locks por paso para
  nota/grado, velocity, duración o silencio, cada uno con probabilidad 0–100%;
  al quitarlo vuelve a Auto. El lock gana frente al fill.
- [ ] **QA-7 — Macros:** Resuelto en `spec.md`: Mood/Escala elige el contexto;
  Densidad, Tensión y Variación usan 0–100 con los mapeos definidos. Falta
  ajustar valores iniciales y comportamientos límite después de escuchar el
  primer prototipo.
- [x] **QA-8 — Validación musical:** Resuelta en `spec.md`: tres pruebas de
  30 segundos con una nota sostenida; anotar arreglo/loop/caos y comentarios,
  sin puntuación automática. Los clips de referencia se posponen hasta
  escuchar el primer prototipo.
- [x] **QA-9 — Datos y presets:** Resuelta en `spec.md`: el prototipo no
  persiste datos entre sesiones; capturas y demás estado viven solo en memoria.
  La persistencia se reconsiderará después de validar el flujo musical.
- [x] **QA-10 — Tiempo musical:** Resuelto en `spec.md`: tempo interno fijo de
  120 BPM, ciclo de 4 compases en 4/4 y grilla inicial de corcheas y
  semicorcheas; sin sync al DAW ni tresillos en la primera validación.
- [x] **QA-11 — Límites de salida:** Resuelta en `spec.md`: generación dentro
  del rango MIDI 0–127, velocity 1–127, duración positiva; si loopMIDI no está
  disponible, mostrar error y mantener el synth interno funcionando.
- [x] **QA-12 — Interfaz:** Resuelta en `spec.md`: UI funcional mínima con
  escala/modo, macros, captura/cuantización, grid de locks/fills, puerto MIDI
  y synth interno; el pulido visual queda para después.
- [ ] **QA-13 — Formato y compatibilidad del plugin:** La persona indica que
  el producto debe cargarse dentro de FL Studio 12 como VST2, cuyos plugins
  tienen controles MIDI in/out para mapear. ¿Qué configuración permite
  enrutar la salida MIDI generada hacia otro instrumento dentro de FL Studio
  12? ¿Qué prueba confirma esa ruta? Esta validación corresponde al port del
  paso 5, después de las historias 1-4. Antes de compilar VST2, confirmar los
  términos y requisitos del SDK para uso privado. VST3 es una opción futura
  para distribución, no un requisito del prototipo.
- [ ] **QA-14 — Condiciones de JUCE Starter:** La página oficial publica Starter
  gratuito hasta USD 20.000 de ingresos/fondos, pero la EULA de JUCE 9 sección
  2.3 restringe condiciones de licencias abiertas para el Framework y software
  combinado. Como el repo declara MIT, confirmar con JUCE o asesoría apropiada
  si la combinación y publicación del proyecto son compatibles antes de
  incorporar JUCE. Fuentes: [plan JUCE](https://juce.com/get-juce/),
  [EULA §2.3](https://juce.com/legal/juce-9-licence/#Licensing-Restrictions).
  La persona eligió solicitar aclaración escrita a JUCE; no cambiar `LICENSE`
  ni incorporar el framework hasta resolverlo.
- [x] **QA-15 — Entrada del prototipo:** Resuelta en `spec.md`: QWERTY
  cromático desde Do4 y controlador MIDI en todos los canales, aceptando
  cualquier nota MIDI válida de 0 a 127.
