# Plugin4 — Práctica 4

Un plugin de JUCE con dos procesos: saturación por curva `tanh` y amplitud estéreo por matriz Mid/Side.

Este repositorio es el punto de partida de la **Práctica 4**. El plugin ya funciona. Lo que se califica es lo que mejoras encima.

## Tabla de contenido

1. La práctica, descrita completa
2. Qué hay en este repositorio
3. Requisitos
4. Cómo se compila y cómo se prueba en el DAW
5. El flujo de señal
6. Los dos procesos, con su código
7. Los controles
8. Los presets
9. Cinco pruebas para escuchar lo que hace
10. Cómo se mide sin abrir un DAW
11. Cómo saber si tu mejora está hecha
12. Qué se entrega
13. La rúbrica
14. La regla del video A/B
15. Límites conocidos
16. Licencia

**Documentación de clase:** [docs/documentacion-de-clase.md](docs/documentacion-de-clase.md)

---

## 1. La práctica, descrita completa

**Propósito.** Este plugin satura una señal y controla su amplitud estéreo. Los dos procesos ya están escritos y verificados. La práctica consiste en **medir un defecto, arreglarlo y demostrar que el arreglo sirve**.

**Por qué esta versión.** Reproducir un algoritmo ya se hizo en la Práctica 3. Lo que falta es el paso siguiente: encontrar un problema con una medida, proponer un cambio, y comprobar que el número mejora. Eso es ingeniería y no mecanografía.

**Qué se entrega.** Tres cosas.

| Entregable | Formato | Peso |
|---|---|---|
| El plugin mejorado, que compila en frío | código | 35 % |
| El documento de la mejora | una página | 25 % |
| El video A/B, con el nivel igualado | 20 a 40 s | 25 % |
| Lo de la versión anterior sigue funcionando | compila y suena | 15 % |

**La mejora obligatoria.** Un bypass propio con crossfade, sin clic. Hoy el bypass lo hace el host y corta en seco. Un corte en seco es un escalón, y un escalón tiene energía en todas las frecuencias. Se oye como un chasquido.

Qué tiene que hacer tu plugin:

- Un control de bypass propio.
- Una rampa de entre 10 y 30 ms al conmutar.
- Sin salto en la forma de onda durante la transición.

**Cómo se comprueba.** Reproduce un seno de 440 Hz. Automatiza el bypass encendido y apagado cuatro veces por segundo. Mira la forma de onda.

- Sin rampa: hay un salto vertical.
- Con rampa: hay una transición suave.

**Criterio de aceptación.** El salto máximo entre muestras consecutivas durante la conmutación no puede pasar del doble del que hay con el seno en régimen. Se mide y se pega el número.

**La mejora electiva.** Se elige una de estas cuatro. Cada una trae su medida.

| Mejora | Cómo se demuestra | Qué cuesta |
|---|---|---|
| Oversampling 2× o 4× | Energía de alias con un seno de 5 kHz, antes y después | Latencia, que hay que declarar en muestras |
| Polaridad y trim de salida | Sumar la señal original con la procesada e invertir una: debe dar silencio | Dos controles nuevos, y el estado guardado cambia |
| Medidor de nivel o correlación | En mono marca +1, con un canal invertido marca −1 | Escritura desde el hilo de audio, con atómicos |
| Versión de estado | Abrir una sesión guardada con la versión anterior y ver que se restaura | Compatibilidad y una migración |

**El documento.** Una página, con estas cuatro preguntas en orden.

1. Qué hacía el plugin antes de tu cambio. Dos o tres frases.
2. Qué defecto encontraste, y cómo lo mediste. Con el número de antes.
3. Qué cambiaste, y por qué eso lo arregla. Una frase de mecanismo.
4. Qué número salió después, y qué coste tiene el cambio.

La cuarta pregunta es la que separa un informe de una venta. Toda mejora cuesta algo: latencia, CPU, un control más, o un caso que ya no se puede guardar.

**La rúbrica.**

| Criterio | Qué se mira | Peso |
|---|---|---|
| La mejora existe y se mide | El número antes y después, reproducible | 35 % |
| La documentación explica el mecanismo | Por qué funciona | 25 % |
| El A/B está nivelado | Dice cómo igualó, y se oye la diferencia | 25 % |
| Nada se rompió | Compila en frío y carga en el DAW | 15 % |

Sin número medido no hay primer criterio, aunque el código compile.

## 2. Qué hay en este repositorio

| Archivo | Qué contiene |
|---|---|
| `PluginProcessor.cpp` | Las dos funciones de DSP y el lazo de audio |
| `PluginProcessor.h` | Los parámetros y el estado |
| `PluginEditor.cpp` | La ventana, un control por parámetro |
| `PluginEditor.h` | La declaración del editor |
| `RighteousLookAndFeel.h` | La piel: panel radial y colores |
| `check.cpp` | Un programa que corre el procesador sin DAW |
| `CMakeLists.txt` | El build del AU, el VST3 y el Standalone |
| `tests.cpp` | La suite: comprueba cada mejora contra una medida |
| `run-tests.sh` | Un comando para compilar y correr la suite |
| [`docs/documentacion-de-clase.md`](docs/documentacion-de-clase.md) | **La documentación de la clase**: controles, unidades, pruebas y referencias |

El DSP vive en las primeras 40 líneas de `PluginProcessor.cpp`. Son dos funciones de dieciséis líneas en total. Todo lo demás es el andamiaje que un plugin necesita para existir.

## 3. Requisitos

| Qué | Versión |
|---|---|
| C++ | 17 |
| JUCE | serie 8. Cualquiera de 8.0.12 a 8.0.16 sirve |
| CMake | 3.22 o superior |
| Compilador | Xcode en macOS, Visual Studio en Windows |
| DAW | cualquiera que cargue VST3. El AU solo existe en macOS |

**Sobre la licencia de JUCE.** JUCE es de licencia doble: AGPLv3 o comercial. Este repositorio se publica bajo AGPLv3, así que puedes compilarlo sin pagar. Si algún día vendes un plugin hecho con JUCE y no quieres abrir el código, tendrás que comprar la licencia comercial.

## 4. Cómo se compila y cómo se prueba en el DAW

### 4.1 Compilar

Tres comandos. El primero se corre una vez; los otros dos, cada vez que cambias código.

```bash
cmake -S . -B build -DJUCE_DIR=/Applications/JUCE-8.0.16-security
cmake --build build --config Release -j 8
```

Si JUCE está en `/Applications/JUCE` o en `/Applications/JUCE-8.0.16-security`, `JUCE_DIR` es opcional y puedes escribir solo:

```bash
cmake -S . -B build
cmake --build build --config Release -j 8
```

En Windows, con Visual Studio instalado:

```bat
cmake -S . -B build -DJUCE_DIR=C:/JUCE
cmake --build build --config Release -j 8
```

### 4.2 Solo el VST3

Si no quieres compilar los tres formatos, pide el target por su nombre.

```bash
cmake --build build --config Release --target Plugin4_VST3 -j 8
```

Los otros dos targets se llaman `Plugin4_AU` y `Plugin4_Standalone`.

### 4.3 Dónde quedan los archivos

El proyecto tiene `COPY_PLUGIN_AFTER_BUILD` activado, así que cada compilación **instala** el plugin en tus carpetas de usuario. No hace falta `sudo` ni copiar nada a mano.

| Formato | Ruta | En Windows |
|---|---|---|
| VST3 | `~/Library/Audio/Plug-Ins/VST3/Plugin4.vst3` | `C:\Program Files\Common Files\VST3\Plugin4.vst3` |
| AU | `~/Library/Audio/Plug-Ins/Components/Plugin4.component` | no existe |
| Standalone | `build/Plugin4_artefacts/Release/Standalone/Plugin4.app` | `build\Plugin4_artefacts\Release\Standalone\Plugin4.exe` |

El VST3 también queda en `build/Plugin4_artefacts/Release/VST3/Plugin4.vst3`. Esa copia es la del build, no la instalada.

**Comprueba que la instalación es de ahora mismo.** Si la fecha no es la de tu compilación, el DAW va a cargar el binario viejo.

```bash
ls -l ~/Library/Audio/Plug-Ins/VST3/Plugin4.vst3/Contents/MacOS/Plugin4
```

### 4.4 Abrirlo en el DAW

**REAPER.** No hay que escanear nada. Abre el navegador de FX y busca `Plugin4` en la carpeta VST3. Arrástralo a una pista. Si no aparece, cierra y vuelve a abrir REAPER.

**Ableton Live.** Preferencias, Plug-Ins, activa VST3 y pulsa *Rescan*. Aparece en la categoría de efectos, dentro del fabricante Casa Occidente.

**Logic Pro.** Solo carga el AU. Si acabas de compilar, cierra Logic antes de abrirlo. Si no aparece, cierra Logic y ejecuta `killall -9 AudioComponentRegistrar` para forzar el reescaneo.

**Standalone.** El `.app` no necesita DAW. Ábrelo con doble clic. Es la forma más rápida de ver que el plugin arranca.

### 4.5 Probarlo con una señal

1. Crea una pista de audio y pon un seno de 440 Hz, o un bucle de voz.
2. Inserta `Plugin4`.
3. Sube `Drive` a 100 % y `Input Gain` a +12 dB. El sonido se endurece.
4. Baja `Sides` a 0. La imagen se va al centro y baja 6 dB.
5. Sube `Sides` a 2. La imagen se abre y la derecha queda invertida.
6. Pon `Auto Makeup` al 100 % y alterna el bypass. El nivel no cambia, y oyes solo el cambio de timbre.

### 4.6 Si el DAW no lo ve, o si se oye el plugin viejo

Estos son los cuatro fallos, en el orden en que ocurren.

| Síntoma | Causa | Arreglo |
|---|---|---|
| No aparece en la lista | El host no ha reescaneado | Rescan en preferencias, o reinicia el DAW |
| Aparece y no hace nada | Cargó un binario anterior que estaba en memoria | Cierra el DAW del todo, ábrelo, quita el plugin y vuelve a insertarlo |
| Logic no lo lista | El registro de AU no se ha refrescado | Cierra Logic y ejecuta `killall -9 AudioComponentRegistrar` |
| macOS lo bloquea | El binario no está firmado | Ajustes del Sistema, Seguridad y Privacidad, *Abrir igualmente* |

**Cómo saber qué versión cargaste.** Este plugin muestra su nombre y su número de controles en la ventana. Si la ventana no coincide con lo que compilaste, es el binario viejo.

## 5. El flujo de señal

```
entrada estéreo → Tanh Saturation → Mid/Side → salida estéreo
```

El orden importa. `Tanh Saturation` trabaja por canal. `Mid/Side` trabaja entre canales, así que necesita los dos.

## 6. Los dos procesos, con su código

Estas son las dieciséis líneas que hay que entender.

```cpp
static inline void tanhSat (float& s, float inputGain, float drive, float outputGain)
{
    // The controls are in dB; the process works in linear gain.
    const float entrada = std::pow (10.0f, inputGain / 20.0f);
    const float salida  = std::pow (10.0f, outputGain / 20.0f);

    s *= entrada;

    const float wet = std::tanh (s);                    // the curve is the whole process

    s = drive * wet + (1.0f - drive) * s;               // dry/wet
    s *= salida;
}

static inline void midside (float& l, float& r, float mid, float sides)
{
    const float m = ((l + r) * mid) / 1.414213562f;      // the square root of 2
    const float sd = ((l - r) * sides) / 1.414213562f;
    l = (m + sd) / 1.414213562f;
    r = (m - sd) / 1.414213562f;
}
```

**Por qué el `tanh` genera solo armónicos impares.** La curva es simétrica: `tanh(−x) = −tanh(x)`. Una curva simétrica no distingue arriba de abajo, así que no puede producir el segundo armónico. Sí produce el tercero, el quinto y el séptimo.

Medido con una FFT sobre `tanh(2·sen t)`, con la fundamental en 1:

| Armónico | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 9 |
|---|---|---|---|---|---|---|---|---|
| Amplitud | 1,000 | 0,000 | 0,169 | 0,000 | 0,038 | 0,000 | 0,009 | 0,002 |

Los pares salen en cero exacto. No son pequeños: no existen.

**Por qué el Mid/Side es transparente en 1 y 1.** Con las dos ganancias en 1, la salida es `L = ((L+R) + (L−R)) / 2 = L`. La matriz es la identidad hasta que se mueve un control.

**Sobre el `1/√2`.** Es una normalización de ganancia, no una propiedad de la matriz. Las referencias canónicas escriben `M = L + R` y reconstruyen con `L = (M+S)/2`. Con la raíz de 2, Mid y Side conservan la potencia de L y R.

## 7. Los controles

| Control | Rango | Defecto | Qué hace |
|---|---|---|---|
| Input Gain | −24 a +24 dB | 0 dB | Ganancia antes de la curva |
| Drive | 0 a 100 % | 50 % | Mezcla dry/wet. A 0 no hay saturación |
| Output Gain | −24 a +24 dB | 0 dB | Ganancia después de la curva |
| Mid | 0 a 2, leído en dB | 1, o sea 0 dB | Cuánto de la suma L+R sobrevive |
| Sides | 0 a 2, leído en dB | 1, o sea 0 dB | Cuánto de la diferencia L−R sobrevive |
| Auto Makeup | 0 a 100 % | 0 % | Compensación automática de nivel |

Los controles se suavizan a 20 ms. Un salto de knob no produce escalones.

**Auto Makeup.** Mide la RMS de la señal seca y la de la procesada, y aplica el cociente al final. Iguala el nivel entre bypass y activo. No iguala los picos, y eso es a propósito: el `tanh` baja el factor de cresta, y esa diferencia es lo que hay que oír.

Con el control a 0, la ruta de audio queda intacta.

## 8. Los presets

| # | Nombre | Qué deja puesto |
|---|---|---|
| 0 | Init | Todo por defecto |
| 1 | Transparente | `drive` 0, sin makeup |
| 2 | Saturacion 30 % | `input` +6 dB, `drive` 30 %, makeup 100 % |
| 3 | Saturacion 60 % | `input` +12 dB, `drive` 60 %, makeup 100 % |
| 4 | Saturacion 100 % | `input` +18 dB, `drive` 100 %, makeup 100 % |
| 5 | Solo Mid | `sides` 0: solo lo que comparten los canales |
| 6 | Solo Side | `mid` 0: solo la diferencia entre canales |
| 7 | Ancho x2 | `sides` 2 |

Los tres de saturación llevan Auto Makeup al 100 % para que la comparación sea de timbre y no de volumen.

Cada preset fija **todos** los parámetros, no solo los suyos. Si no, elegir un preset heredaría los valores del anterior.

## 9. Cinco pruebas para escuchar lo que hace

Se hacen con un seno de 440 Hz y el analizador de espectro del DAW.

| # | Ajustes | Qué debe pasar |
|---|---|---|
| 1 | Drive 0, Mid 1, Sides 1 | La salida es idéntica a la entrada |
| 2 | Input +12 dB, Drive 100 % | El analizador muestra 440, 1320, 2200 y 3080. No aparece 880 |
| 3 | Sube Input de 0 a +12 dB | El pico sube, pero menos de 12 dB. El `tanh` comprime las crestas |
| 4 | Sides 0, y luego 2 | Mono, y después ancho con la derecha invertida |
| 5 | Output −6 dB | El nivel baja 6 dB |

**Con una fuente mono no hay efecto estéreo.** Si `L = R`, el side vale cero y `Sides` no hace nada. Es la aritmética de la matriz, no un defecto. Para ensanchar un mono hace falta decorrelación, que es otro proceso.

Para saber si tu fuente es mono: duplica la pista, invierte la fase de una copia y suma. Si sale silencio, es mono.

## 10. Cómo se mide sin abrir un DAW

El proyecto trae un programa que corre el procesador real, sin el envoltorio del plugin.

```bash
cmake --build build --config Release --target CheckPlugin4
./build/CheckPlugin4_artefacts/Release/CheckPlugin4
```

Imprime dos cosas. Primero, la matriz Mid/Side con tres señales de entrada y tres valores de `Sides`. Después, los ocho presets y lo que deja puesto cada uno.

Ese programa es el modelo de lo que pide la práctica: **un número reproducible antes de creer que algo funciona**.

## 11. Cómo saber si tu mejora está hecha

Hay una suite. Se corre con un comando, desde la raíz del repo:

```bash
./run-tests.sh
```

Compila el procesador real y lo prueba sin DAW. Tarda menos de un minuto.

**Cómo se lee.** Cada mejora imprime `PASA`, `FALLA` u `OMITE`. Al final:

- `VERDE` y código de salida 0: la obligatoria pasa y hay al menos una electiva.
- `ROJO` y código de salida 1: falta algo.

**Hoy la suite da rojo, y es correcto.** El repo de partida no trae el bypass, así que la primera prueba falla. Comprobado: con una implementación de referencia, la razón baja a 0,66 y sale verde. La suite puede pasar.

**El contrato.** Cada mejora se pide por el nombre de su parámetro. Si el nombre no coincide, la prueba falla y dice cuál falta. No es un capricho: sin un nombre fijo, la prueba no puede encontrar tu control.

| Mejora | Parámetro | Rango | Significado |
|---|---|---|---|
| Bypass (obligatoria) | `master.bypass` | 0 a 1 | 0 procesa, 1 bypass |
| Polaridad | `master.polarity` | 0 a 1 | 0 normal, 1 invertida |
| Trim de salida | `master.trimDb` | −24 a 24 | dB de ganancia final |
| Oversampling | `master.oversample` | 0 a 1 | 0 sin, 1 con 4× |
| Medidor | `master.correlation` | −1 a 1 | correlación L/R |

Se declaran en `createLayout()`, junto a los otros parámetros, con el mismo patrón.

**Qué mide cada prueba.**

1. **Bypass.** Un seno de 48 Hz con el bypass conmutado en la cresta y en el valle. Compara el salto máximo durante la conmutación con el de régimen. El primero no puede pasar del doble.
2. **Polaridad y trim.** La señal invertida tiene que ser el negativo exacto. El trim a −6 dB tiene que escalar por 0,501.
3. **Oversampling.** Un seno de 5 kHz a +12 dB. El alias en 3 kHz tiene que bajar 6 dB o más al activarlo. Además el plugin tiene que declarar su latencia.
4. **Medidor.** En mono marca +1. Con un canal invertido, −1.

**Si una prueba no aplica**, imprime `OMITE` y no cuenta como fallo. Pero si no hay ninguna electiva, la suite sale en rojo.

## 12. Qué se entrega

1. El código, que compila en frío con los comandos de la sección 4.
2. Una página en PDF o Markdown con las cuatro preguntas de la sección 1.
3. Un video de 20 a 40 segundos con el A/B nivelado.

El video no necesita edición. Puede ser una captura de pantalla del DAW.

## 13. La rúbrica

| Criterio | Peso | Cómo se comprueba |
|---|---|---|
| La mejora existe y se mide | 35 % | El número antes y después, reproducible por el profesor |
| La documentación explica el mecanismo | 25 % | Responde las cuatro preguntas, en orden |
| El A/B está nivelado | 25 % | Dice cómo igualó el nivel, y la diferencia se oye |
| Nada se rompió | 15 % | Compila en frío, carga en el DAW, los presets siguen |

Un plugin que mejora el sonido pero no trae número saca cero en el primer criterio.

## 14. La regla del video A/B

Un solo pasaje, dos escuchas: sin la mejora y con la mejora.

**Las dos escuchas tienen que estar al mismo nivel.** Si la mejora sube el volumen, la comparación no vale y ese criterio se califica en cero.

Hay dos formas de igualar:

1. Poner **Auto Makeup** al 100 %. El plugin iguala la RMS solo.
2. Igualar a mano con `Output Gain` hasta que los dos medidores lean lo mismo.

Hay que decir cuál se usó, en una frase, dentro del video o en el documento.

Sin nivel igualado, lo más fuerte gana siempre. El oído no distingue «mejor» de «más».

## 15. Límites conocidos

Van aquí, no en letra pequeña.

- **Windows no está compilado.** El código es portable, pero nadie lo construyó ahí.
- **El `auval` puede fallar en una máquina con el registro de unidades de audio roto.** No es el plugin.
- **El proyecto usa `RighteousLookAndFeel.h`.** Si cambias la piel, el editor deja de parecerse a las otras prácticas.
- **La comparación de Auto Makeup es de RMS.** Con señales muy dinámicas el seguidor tarda en asentarse.

## 16. Licencia

AGPLv3. Puedes usar, estudiar, modificar y compartir este código. Si distribuyes una versión modificada, tiene que ir con su código fuente y bajo la misma licencia.

Hecho con [JUCE](https://juce.com). El módulo es *Diseño de aplicaciones interactivas de tecnología musical*, Licenciatura en Tecnología y Producción Musical.
