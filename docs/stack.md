# Stack

> Ruta del prototipo confirmada: core C++ independiente y audio local nativo
> mediante WASAPI. El plugin conserva el core y agrega un adaptador posterior.
> El toolchain del Walking Skeleton queda definido aquí.

## Lenguaje / runtime

C++ para el prototipo standalone y el port posterior del plugin.

## Toolchain de desarrollo

C++17, CMake y Ninja con MinGW-w64/GCC x64 en Windows 10. Están disponibles
en el entorno actual y no agregan dependencias de ejecución al prototipo; el
audio usa APIs del sistema Windows. El toolchain para compilar el plugin se
revisará al elegir su SDK/formato.

## Framework(s)

No se elige un framework de audio ni de plugins para el prototipo. El motor
debe usar C++ estándar y no depender de JUCE. Para escuchar en tiempo real, la
app standalone usará una capa pequeña sobre WASAPI, API de audio nativa de
Windows. El prototipo incluye un sintetizador de onda seno simple, solo para
oír el resultado.

La UI del standalone usará Win32/GDI nativo, sin dependencias externas. La
ventana será un adaptador de la app separado del core y del audio; el plugin
futuro requerirá su propio adaptador de UI. El código de ventana Win32 no se
reutiliza directamente en el plugin.

La integración futura como plugin requiere una capa específica del formato y
del host, que se elegirá después de validar el motor. El núcleo y su contrato
de eventos MIDI deben poder reutilizarse; la salida de audio de Windows no se
reutiliza dentro del plugin, donde el host entrega el audio y la capa del
plugin traduce los eventos del núcleo. Esta separación reduce la lógica que
habría que reimplementar, pero no garantiza que el port sea trivial.

## Persistencia

Ninguna entre sesiones en el prototipo; capturas y demás estado viven en
memoria hasta cerrar la aplicación. La persistencia se reevalúa después de la
validación musical.

## Infraestructura / despliegue

Prototipo standalone local en Windows 10, sin servicios externos. La
compatibilidad con DAWs, el formato VST y el ruteo MIDI se validan después de
congelar el motor, durante la historia de integración del plugin.

## Patrón de arquitectura elegido

Arquitectura hexagonal mínima (puertos y adaptadores). El núcleo C++ genera
eventos MIDI con tiempos relativos al reloj musical, sin incluir APIs de
Windows, JUCE ni código del host. La app standalone conecta entrada/UI, reloj
musical y el adaptador de audio Windows que renderiza la onda seno. En el port
se agrega un adaptador de plugin que conecta el host al mismo núcleo.

## Escala del proyecto

Mediano: el proyecto es para uso real; actualmente lo desarrolla una sola
persona.

## Estado

Se confirma validar primero el motor en C++ independiente de cualquier
framework de plugins. La escucha inicial será con un oscilador seno en tiempo
real mediante WASAPI. No se construye todavía el plugin ni se decide JUCE,
VST2 o VST3. El port conservará el núcleo y sustituirá o agregará adaptadores
para el audio/MIDI del host. El proyecto es mediano por su uso real, aunque
hoy lo desarrolla una sola persona.

## Integración futura

Al terminar la validación del motor se compararán las opciones de SDK/framework
de plugin y sus licencias vigentes. La decisión dependerá del formato/host que
se confirme para el producto. Si se elige JUCE, QA-14 vuelve a ser requisito
antes de incorporar o distribuir código combinado. WASAPI pertenece al
prototipo standalone y no se reutiliza como interfaz de audio dentro del
plugin.
