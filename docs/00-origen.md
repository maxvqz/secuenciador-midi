# 00 — Origen del proyecto

> Este documento existe para que la intención original del proyecto no se
> pierda a medida que se reparte en documentos técnicos y se suman
> colaboradores. No es un resumen interpretado: son las palabras textuales
> con las que el proyecto fue descrito, tejidas en un relato, para que
> cualquiera pueda volver acá y entender el "para qué" antes de leer el
> "cómo".

---

La idea nace de querer **"un programa que componga en MIDI algo tipo Cthulhu
que funcione como sequencer"**, donde al apretar una tecla, **"la secuencia
suene en la nota de esa tecla"**. No es un instrumento que se toca nota por
nota de forma tradicional, sino algo que **improvisa por vos** a partir de una
sola nota como disparador.

Lo que se busca no es solo generar notas al azar ni repetir un patrón fijo
transportado. La necesidad real es que **"se puedan crear líneas y arreglos
sencillos para improvisar tocando una sola nota"**, pero con el cuidado de que
**"sea armonioso pero no se sienta tan monótono a la vez"**. Ahí está la
tensión central del proyecto: ni demasiado previsible, ni caótico. Y sobre esa
tensión, todavía se pide un tercer ingrediente — que **"se puedan introducir
variaciones menos convencionales pero que los controles sean simples"**.

A eso se suma una necesidad de control manual puntual: que sea posible
**"introducir variaciones específicas en un paso o momento específico, por si
se quiere dar la funcionalidad de hacer un ajuste fino manualmente"**.

Sobre la forma de llegar ahí, la prioridad explícita fue no saltar directo a
construir: **"no te pedí que lo crearas, estoy pensando en cómo diseñarlo"**.
Antes de escribir código, hace falta **"ir validando la idea antes de pasarlo
a un VST"**, contemplando desde el principio que el resultado se pueda usar
**"también para otros instrumentos VST, o sea el MIDI out y todo eso"**.

Y finalmente, la razón de documentar todo esto antes de tocar código:
**"definir toda la estructura del proyecto... para que una gente me pueda
ayudar con el código más tarde"**.

## Tensiones y matices que fueron apareciendo

También surgió la idea de desacoplar timing de melodía: **"al presionar una
tecla se pueda definir el ritmo para un determinado tramo, capturar en qué
instantes se pulsa, así uno puede fabricar ritmos pulsando una sola tecla y
después superponer la melodía encima"**.

### Post-migración a la plantilla (nuevas, agregadas después de retomar el proyecto)

- **"si quiero probarlo tiene que sonar, si no estaría ciego diseñándolo"** —
  surge al pensar en cómo validar el prototipo: no alcanza con que el motor
  genere MIDI correctamente, hace falta poder escucharlo mientras se diseña,
  sin depender de tener un DAW completo abierto y configurado para probar
  cada cambio chico.
- **"el diseño base es en una nota, pero no debe ser limitante, para que a
  futuro se pueda usar con dos [notas]"** — el diseño pensado desde el
  origen asume una sola nota como ancla por vez, pero esa decisión no debería
  cerrar la puerta a extenderlo a dos o más notas simultáneas más adelante
  (acordes como disparador, no solo una nota aislada).
- **"ok en base a ese borrador y la plantilla tenemos que empezar a
  desarrollar el proyecto"** — se expresa la intención de comenzar el
  desarrollo.

## Decisiones de alcance explícitas

**"No te pedí que lo crees, estoy pensando en cómo diseñarlo"** — el agente
no construye nada mientras la idea todavía se está formando.

## Checkpoint de fidelidad

Primer checkpoint (antes de migrar a la plantilla): se detectaron y agregaron
cinco recomendaciones técnicas que se habían quedado solo en la conversación
(opciones de tecnología para el prototipo, nombres de herramientas de puente
MIDI, teclado QWERTY como input, razón de separar diseño de construcción del
plugin, método de referencia sonora).

Segundo checkpoint (post-migración): se agregaron las dos ideas de la sección
anterior (synth mínimo para no diseñar "ciego", y no limitar el diseño a una
sola nota).

## Cierre de Fase 1

La persona confirmó pasar a Fase 2 para derivar la spec y registrar las
preguntas abiertas. El origen queda congelado desde este punto.
