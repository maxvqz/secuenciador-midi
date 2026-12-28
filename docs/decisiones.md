# Decisiones técnicas (ADR)

> Formato por decisión. Incluir siempre qué protege la decisión en términos del
> origen del proyecto (docs/00-origen.md) cuando aplique, no solo el motivo técnico.

## 2026-12-27 — Prototipo antes del port a plugin
**Estado:** Secuencia confirmada; framework de plugin pospuesto.
**Contexto:** El borrador prioriza validar el motor generativo y la experiencia
musical antes del port al DAW. Para oír el prototipo se necesita un synth
mínimo de onda simple, no el instrumento final. La persona aclaró que el core
es lo que debe validarse; DAW, formato de plugin y ruteo son posteriores.
**Alternativas consideradas:** Prototipo Python/Web y port posterior; JUCE
standalone desde el inicio; escribir el motor en C++ estándar y mantener
separados el audio local y la integración futura del plugin.
**Decisión:** Implementar el motor en C++ sin depender de JUCE ni de un
framework de plugin. El núcleo produce eventos MIDI con tiempos relativos al
reloj musical. La aplicación standalone reproduce esos eventos con un
sintetizador seno mínimo a través de la API nativa de audio de Windows. El
plugin futuro tendrá un adaptador propio que conecte el host con el mismo
núcleo; no se decide ahora el framework ni el formato.
**Consecuencias:** El núcleo y su contrato de eventos son reutilizables. La
salida WASAPI no se reutiliza dentro del plugin: allí el host gestiona los
bloques de audio y el adaptador del formato traduce eventos MIDI. La separación
reduce la reimplementación del motor, pero no garantiza que la integración del
plugin sea trivial.
QA-13 (host/formato) y QA-14 (JUCE) no bloquean la validación del core.
WASAPI se elige como salida de audio nativa del prototipo, sin framework de
audio de terceros.
**Protege:** “ir validando la idea antes de pasarlo a un VST”; “también para
otros instrumentos VST, o sea el MIDI out y todo eso”; y “el producto final
sera un vst que se carga desde un daw”.

## 2026-12-27 — Superficie y arquitectura del prototipo
**Estado:** Confirmada según la tabla de aplicabilidad de
`docs/glosario-plantilla.md`.
**Contexto:** El prototipo es una aplicación local de escritorio, sin red ni
datos sensibles, con UI mínima. La futura integración de plugin también es
local.
**Alternativas consideradas:** Aplicar patrones de UI web/componentes y una
auditoría OWASP de superficie de red; o aplicar una arquitectura local pequeña
con foco en dependencias y acceso a dispositivos.
**Decisión:** Usar un núcleo C++ independiente con puertos y adaptadores para
la app standalone, el audio nativo de Windows y el futuro plugin. No aplicar
patrones de UI web ni el checklist OWASP de aplicaciones expuestas a red.
**Consecuencias:** La revisión de seguridad se centra en dependencias,
permisos y acceso local a dispositivos. No se agregan capas ni servicios
externos que el producto no necesita.
**Protege:** Validar la idea musical sin depender de un DAW o de un framework
de plugin.

## 2026-12-27 — Toolchain del Walking Skeleton
**Estado:** Confirmada para el prototipo standalone.
**Contexto:** El proyecto no tenía código de producto ni un build system.
El entorno disponible ya cuenta con CMake, Ninja y MinGW-w64/GCC x64.
**Alternativas consideradas:** CMake con MinGW-w64/GCC disponible; Visual
Studio/MSVC, que requeriría configurar o instalar otro toolchain.
**Decisión:** Usar C++17, CMake y Ninja con MinGW-w64/GCC x64 para el Walking
Skeleton. No agregar bibliotecas de audio de terceros; WASAPI pertenece a
Windows. Revaluar el compilador del plugin al seleccionar su SDK/formato.
**Consecuencias:** El código del core se compila desde fuente en el futuro
plugin; no se depende de reutilizar binarios compilados con MinGW.
**Protege:** Avanzar con el core y la escucha local sin esperar la selección
del framework o SDK de plugin.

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

## 2026-12-27 — UI nativa para el prototipo standalone
**Estado:** Confirmada.
**Contexto:** Historia 1 requiere visualizar la secuencia en tiempo real y
ajustar el BPM, manteniendo el prototipo local y sin dependencias externas.
**Alternativas consideradas:** Win32/GDI nativo; agregar un toolkit de UI de
terceros; mantener la interfaz de consola.
**Decisión:** Usar Win32/GDI para la UI standalone. Mantener la ventana como
adaptador separado del core C++ y del audio WASAPI. El plugin futuro tendrá su
propio adaptador de UI; no se reutilizará directamente la ventana Win32.
**Consecuencias:** No se agrega una dependencia de ejecución, pero la UI del
prototipo queda vinculada a Windows. Se reutilizan el core y los datos del
secuenciador, no el código de ventana.
**Protege:** Validar el compositor de forma visual y audible sin introducir un
framework de terceros ni depender de un DAW.
