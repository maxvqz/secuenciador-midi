# Glosario del proyecto

Términos del **dominio** de este proyecto (no de ingeniería — para eso está
`glosario-plantilla.md`). Se completa en vivo, durante la Fase 1 de ideación,
cada vez que aparece un concepto que la persona dueña del proyecto no maneja
todavía, o que un colaborador nuevo necesitaría explicado.

Formato sugerido por entrada:

## [Término]
**Definición:** una línea, en lenguaje simple.
**Por qué importa acá:** qué rol cumple este concepto específicamente en este
proyecto (no la definición enciclopédica general).
**Duda original (opcional):** si la persona preguntó algo puntual sobre el
término, dejarlo anotado — ayuda a que un colaborador nuevo entienda desde
dónde se partió.

---

## Ancla
**Definición:** la nota que toca la persona y desde la que el generador
construye una frase.
**Por qué importa acá:** permite relacionar la secuencia generada con la
interpretación de una sola nota.

## Tónica
**Definición:** la nota principal que funciona como centro de una escala.
**Por qué importa acá:** en el prototipo inicial, la nota disparadora determina
la tónica de la escala seleccionada.

## Modo jónico y modo eólico
**Definición:** nombres musicales para las escalas mayor y menor natural,
respectivamente.
**Por qué importa acá:** son las dos opciones del selector armónico de la
primera validación.

## Contexto armónico
**Definición:** el marco musical activo, como una escala o modo y, si se
decide, una progresión de acordes.
**Por qué importa acá:** las líneas generadas comparten un marco para sonar
coherentes entre sí.

## Captura de ritmo por interpretación
**Definición:** grabar los instantes de pulsaciones sin usar la nota tocada
como altura melódica.
**Por qué importa acá:** permite crear un patrón rítmico y superponerle
melodía después.

## Cuantización
**Definición:** ajustar eventos rítmicos a una grilla musical con una fuerza
configurable.
**Por qué importa acá:** el borrador propone controlar cuánto se corrige el
timing de un ritmo capturado.

## Lock (parameter lock)
**Definición:** valor fijado manualmente para una propiedad de un paso.
**Por qué importa acá:** permite hacer ajustes puntuales sin reemplazar el
comportamiento generativo del resto del patrón.

## Fill / slot de variación
**Definición:** alternativa breve de un paso o fragmento que se puede activar
en un momento.
**Por qué importa acá:** agrega variaciones intencionales a una frase.

## MIDI FX
**Definición:** plugin que procesa o genera MIDI y no produce el sonido final.
**Por qué importa acá:** describe el destino posible del generador después de
validar el prototipo.

## Note On / Note Off
**Definición:** mensajes MIDI que indican el inicio y el fin de una nota.
**Por qué importa acá:** Note On dispara la frase; Note Off libera las notas
generadas al terminar el ciclo actual.

## Velocity
**Definición:** valor MIDI de intensidad con que se inicia una nota, entre 1 y
127 para un Note On.
**Por qué importa acá:** el generador y los locks pueden variar este valor para
dar dinámica a la frase.

## Compás 4/4
**Definición:** compás con cuatro pulsos de negra.
**Por qué importa acá:** es la métrica elegida para el primer ciclo de cuatro
compases del prototipo.

## Corchea y semicorchea
**Definición:** figuras rítmicas que duran, respectivamente, medio pulso y un
cuarto de pulso de negra.
**Por qué importa acá:** son las subdivisiones de grilla iniciales para
generar y cuantizar ritmo.

## Ciclo generativo
**Definición:** tramo musical que se repite y muta mientras se mantiene la nota
disparadora.
**Por qué importa acá:** Note Off termina el ciclo actual y libera las notas
generadas.
