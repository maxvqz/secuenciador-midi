# Decisiones técnicas (ADR)

> Formato por decisión. Incluir siempre qué protege la decisión en términos del
> origen del proyecto (docs/00-origen.md) cuando aplique, no solo el motivo técnico.

## 2026-12-27 — Prototipo antes del port a plugin
**Estado:** Secuencia confirmada. La selección de JUCE Starter queda bloqueada
hasta aclarar su compatibilidad con la licencia MIT del repositorio.
**Contexto:** El roadmap del borrador consolida primero el prototipo, locks y
captura, validación musical y congelamiento del motor (pasos 1-4); el port a
JUCE/C++ ocurre después (paso 5). Se quiere validar el diseño musical antes
de asumir el costo de iterar dentro de un plugin. La persona eligió usar C++/
JUCE ya en el prototipo standalone, en vez de las opciones livianas de Python
o Web MIDI sugeridas para esa etapa.
**Alternativas consideradas:** Python con Mido/RtMidi o JavaScript con Web
MIDI para iterar el prototipo y portar el motor después; desarrollar desde el
inicio en C++/JUCE; o empezar directamente con el plugin VST2.
**Decisión:** Desarrollar el prototipo como aplicación standalone en C++/JUCE,
con synth mínimo para escuchar, y validar el motor según los pasos 1-4 antes
de implementar el plugin en el paso 5. Para ese port, VST2 será la vía de
prueba local en FL Studio 12 y VST3 queda como opción futura si se decide
distribuir.
**Consecuencias:** Se prioriza reutilizar el motor en el plugin, aceptando más
configuración y compilación durante la exploración. La EULA de JUCE 9 contiene
una restricción sobre licencias abiertas de software combinado (sección 2.3);
como el repositorio declara MIT, no se incorporará JUCE hasta confirmar la
compatibilidad con JUCE o asesoría apropiada. Antes de compilar VST2 se
verificarán los términos aplicables al uso privado y los requisitos del SDK.
Antes de distribuir se revisarán las licencias y se validará VST3 en un host
compatible.
**Protege:** “ir validando la idea antes de pasarlo a un VST”; “también para
otros instrumentos VST, o sea el MIDI out y todo eso”; y “el producto final
sera un vst que se carga desde un daw”.

## 2026-12-27 — Escala mediana del proyecto
**Estado:** Confirmada.
**Contexto:** El proyecto se piensa para uso real y actualmente lo desarrolla
una sola persona.
**Alternativas consideradas:** Escala chica para prototipo personal; escala
mediana para un producto con uso real y posibilidad de durar o crecer.
**Decisión:** Tratar el proyecto como mediano.
**Consecuencias:** Completar todas las fases de `AGENTS.md`, registrar ADRs
para decisiones de stack/arquitectura y ajustar la auditoría de seguridad a la
superficie real del producto.
**Protege:** La necesidad de que otras personas puedan ayudar con el código
más adelante.
