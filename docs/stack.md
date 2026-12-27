# Stack

> Pendiente de confirmación. Cada elección no trivial necesita su ADR en
> `docs/decisiones.md`; no alcanza con anotarla acá.

## Lenguaje / runtime

C++ para el prototipo standalone y el port posterior del plugin.

## Framework(s)

Preferencia provisional: JUCE Starter para el prototipo standalone y el port
posterior, sujeta a verificar sus términos y elegibilidad. La compatibilidad
con la licencia MIT del repositorio está bloqueada por QA-14. No se incorporará
JUCE hasta resolverlo. El prototipo tendrá un synth mínimo para escuchar; no
se construirá como plugin hasta el paso 5. Se prevé probarlo como VST2 local
en FL Studio 12; VST3 es una opción posterior si se decide distribuirlo.

## Persistencia

Ninguna entre sesiones en el prototipo; capturas y demás estado viven en
memoria hasta cerrar la aplicación. La persistencia se reevalúa después de la
validación musical.

## Infraestructura / despliegue

Entorno de integración del plugin: Windows 10 con FL Studio 12. La validación
del MIDI en ese DAW corresponde al paso del port, no al prototipo inicial.

## Patrón de arquitectura elegido

Pendiente de definir en Fase 3 según la superficie real del producto. No es
backend-only: es una app standalone de prototipo y un plugin MIDI para DAW.

## Escala del proyecto

Mediano: el proyecto es para uso real; actualmente lo desarrolla una sola
persona.

## Estado

La persona eligió desarrollar el prototipo standalone en C++/JUCE y validar
el motor antes de convertirlo en plugin, siguiendo los pasos 1-4 del roadmap.
Esto prioriza reutilizar el motor por sobre la iteración más ligera planteada
en el borrador original. En el paso 5 se prevé VST2 para pruebas locales en FL
Studio 12; VST3 queda como opción futura si se decide distribuir. La
compatibilidad de JUCE Starter con la licencia MIT del repositorio está
bloqueada hasta revisar la restricción de software combinado de su EULA y
confirmarla con JUCE o asesoría apropiada. También faltan definir la
arquitectura/patrón y validar la ruta MIDI del plugin en FL Studio. El proyecto
es mediano por su uso real, aunque hoy lo desarrolla una sola persona.

## Comparación preliminar

| Ruta | Ventaja para iterar | Coste/riesgo | Relación con el VST final |
|---|---|---|---|
| Python + Mido/RtMidi | Permite probar rápido la lógica y abrir puertos MIDI desde una app externa. | Si necesita una UI visual elaborada, hay que construirla aparte; la instalación y el manejo de puertos también se deben validar en el entorno objetivo. | No se carga por sí solo como VST. Si el final usa JUCE/C++, habría que portar o reimplementar el motor. |
| TypeScript + Web MIDI | Facilita una UI visual para probar y ajustar los controles. Web MIDI puede enumerar puertos y enviar/recibir mensajes. | Web MIDI requiere contexto seguro y permiso explícito, y MDN lo clasifica como de disponibilidad limitada; soporte de navegador debe validarse en el entorno elegido. | Una app web/TypeScript no se carga directamente como VST estándar; el motor tendría que portarse o reimplementarse para el plugin. |
| JUCE Starter/C++ standalone desde el prototipo | Permite validar con la misma tecnología del plugin futuro e incluir synth y UI; JUCE documenta standalone y MIDI. | Más configuración y compilación que Python/Web; Starter está sujeto a sus términos y límite de ingresos publicado. Para VST2 se deben confirmar los requisitos de uso privado; distribuir VST2 requiere un acuerdo de Steinberg. | Se reutiliza más código al llegar al plugin, pero todavía hay que validar MIDI y compatibilidad en FL Studio 12. VST3 podría añadirse después y requiere un host compatible. |

La preocupación sobre el ritmo de iteración no está resuelta por estas
características: conviene medirla en el DAW/plataforma de destino antes de
decidir. No se asumió que Python sea necesariamente más lento; la comparación
depende del tipo de interfaz y de la ruta de despliegue.

### Fuentes consultadas

- [Mido: puertos de entrada y salida](https://mido.readthedocs.io/en/latest/ports/index.html)
- [python-rtmidi en PyPI](https://pypi.org/project/python-rtmidi/)
- [MDN: Web MIDI API](https://developer.mozilla.org/en-US/docs/Web/API/Web_MIDI_API)
- [JUCE: AudioProcessor](https://docs.juce.com/master/classjuce_1_1AudioProcessor.html)
- [JUCE: crear plugin Audio/MIDI (VST3 y standalone)](https://juce.com/tutorials/tutorial_create_projucer_basic_plugin/)
- [JUCE: licencia y preguntas frecuentes](https://juce.com/get-juce/#licensing-faq)
- [JUCE: soporte legado VST2 y requisitos del SDK/licencia](https://github.com/juce-framework/JUCE/blob/master/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST2.cpp)
- [Steinberg: VST 3 Getting Started](https://steinbergmedia.github.io/vst3_dev_portal/pages/Getting+Started/Index.html)
- [FL Studio: formatos de plugins soportados](https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/plugins_supported.htm)
- [FL Studio: Wrapper y configuración MIDI](https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/plugins/wrapper.htm)

La página actual de formatos de FL Studio no confirma por sí sola el
enrutamiento MIDI de una versión antigua como FL Studio 12; ese requisito se
registra según lo indicado por la persona y queda sujeto a verificación.

## Alternativas sin costo inicial (evaluación)

- **JUCE Starter:** su página oficial publica un plan gratuito con límite de
  ingresos anuales de USD 20.000 y uso perpetuo. JUCE también ofrece AGPLv3 y
  licencias comerciales. La EULA de JUCE 9 incluye restricciones sobre
  licencias abiertas de software combinado; como el repositorio declara MIT,
  no se debe asumir que Starter es compatible sin confirmación. El plan
  gratuito tampoco elimina los requisitos separados del formato VST2.
- **iPlug2:** framework C++ con licencia zlib-like; su repositorio declara
  soporte para app standalone con MIDI I/O, MIDI plugin input/output, VST2 y
  VST3, y Windows 8 como plataforma mínima oficial. Su guía VST2 indica que
  distribuir plugins VST2 requiere un acuerdo firmado por Steinberg y usar
  headers del SDK legado.
- **DPF:** es permisivo, pero sus propios documentos discrepan sobre si VST2
  está soportado actualmente; no se considera candidato para FL Studio 12
  hasta verificar esa contradicción.

La licencia del framework y los requisitos del formato VST2 son decisiones
distintas. Para el plan actual, VST2 se reserva para pruebas locales en FL
Studio 12 al llegar al paso del port; VST3 es una alternativa futura de
distribución, no una tarea del prototipo. Antes de compilar VST2 hay que
confirmar los términos aplicables al uso privado y los requisitos de SDK. La
licencia MIT del SDK VST3 no sustituye los términos de JUCE Starter. Ningún
prototipo inicial sustituye la prueba de carga y ruteo en el DAW.

### Fuentes adicionales

- [JUCE: plan Starter y licencias](https://juce.com/get-juce/)
- [JUCE 9 EULA: límite de ingresos](https://juce.com/legal/juce-9-licence/#Revenue-or-Funding-Limit)
- [JUCE 9 EULA: restricciones sobre licencias abiertas, sección 2.3](https://juce.com/legal/juce-9-licence/#Licensing-Restrictions)
- [iPlug2: formatos, apps standalone y licencia](https://github.com/iPlug2/iPlug2)
- [iPlug2: requisitos del SDK VST2](https://github.com/iPlug2/iPlug2/blob/master/Dependencies/IPlug/VST2_SDK/README.md)
- [DPF: matriz de funciones por formato](https://github.com/DISTRHO/DPF/blob/main/FEATURES.md)
