# Plugin4 — documentación para la clase (30-nov-2026)

**Para qué sirve.** Es el manual del plugin que se usa en la Práctica 4. Dice qué control hace qué, con qué número, y cómo se comprueba. No sustituye al enunciado de la práctica.

## Índice

1. El plugin en una tabla
2. Los seis controles
3. Los dos bloques, con su código
4. Por qué con una guitarra mono no pasa nada
5. Auto Makeup: qué hace y qué no
6. Las cinco pruebas de la clase
7. Cómo se compila
8. Límites conocidos
9. Referencias externas
10. Dónde vive el código

---

## 1 · El plugin en una tabla

| Qué | Valor |
|---|---|
| Producto | `Plugin4` |
| Formatos | AU, VST3 y Standalone |
| Tipo de AU | `aufx`, efecto de audio |
| Buses | estéreo de entrada y de salida |
| Entrada MIDI | no |
| Controles | 6 |
| Líneas de C++ | 540 |
| Líneas de DSP | 16 |
| Cadena | `tanhSat > midside` |

El proyecto se llama `Plugin4` porque el enunciado lo pide. La saturación tiene nombre técnico propio: **Tanh Saturation**.

![](img/viz-practica4-flujo-senal-1796075494459.png)

La cadena de audio es la de arriba. El Auto Makeup va por fuera: toma la señal seca y la procesada, y solo ajusta la ganancia final. No está dentro de la cadena, y por eso el bloque de saturación sigue siendo el del enunciado.

## 2 · Los seis controles

Los primeros cinco son el DSP. El sexto es un instrumento de escucha.

| Control | Rango | Defecto | Qué hace |
|---|---|---|---|
| Input Gain | −24 a +24 dB | 0 dB | Ganancia antes de la curva. Se muestra en dB y se convierte a lineal en el borde |
| Drive | 0 a 100 % | 50 % | Mezcla dry/wet. A 0 no hay saturación; a 100 % es todo señal saturada |
| Output Gain | −24 a +24 dB | 0 dB | Ganancia después de la curva |
| Mid | 0 a 2 lineal, leído en dB | 1 (0 dB) | Cuánto de la suma L+R sobrevive |
| Sides | 0 a 2 lineal, leído en dB | 1 (0 dB) | Cuánto de la diferencia L−R sobrevive |
| Auto Makeup | 0 a 100 % | 0 % | Cuánta compensación de nivel se aplica. A 0 la ruta queda intacta |

Los cinco primeros se suavizan a 20 ms. Un salto de knob no produce escalones.

El parámetro guarda un número normalizado. La unidad se aplica al mostrarlo, y la conversión a ganancia lineal vive en el borde del bloque. Así el DSP conserva la forma del enunciado.

**Presets.** Ocho, y los tres de saturación llevan Auto Makeup al 100 % para que la comparación sea de timbre y no de volumen.

| # | Nombre | Qué deja puesto |
|---|---|---|
| 0 | Init | Todo por defecto |
| 1 | Transparente | `drive` 0, sin makeup |
| 2 | Saturacion 30 % | `input` +6 dB, `drive` 30 %, makeup 100 % |
| 3 | Saturacion 60 % | `input` +12 dB, `drive` 60 %, makeup 100 % |
| 4 | Saturacion 100 % | `input` +18 dB, `drive` 100 %, makeup 100 % |
| 5 | Solo Mid | `sides` 0: solo lo que comparten los canales |
| 6 | Solo Side | `mid` 0, `drive` 0: solo la diferencia L−R |
| 7 | Ancho x2 | `sides` 2 |

Cada preset fija **todos** los parámetros, no solo los suyos. Si no, elegir un preset heredaría los valores del anterior. Lo comprueba el target `CheckPlugin4`, que recorre los ocho e imprime lo que deja puesto.

## 3 · Los dos bloques, con su código

Estas son las dieciséis líneas que se califican.

```cpp
static inline void tanhSat (float& s, float inputGain, float drive, float outputGain)
{
    s *= inputGain;

    const float wet = std::tanh (s);                    // the curve is the whole process

    s = drive * wet + (1.0f - drive) * s;               // dry/wet
    s *= outputGain;
}

static inline void midside (float& l, float& r, float mid, float sides)
{
    const float m = ((l + r) * mid) / 1.414213562f;      // the square root of 2
    const float sd = ((l - r) * sides) / 1.414213562f;
    l = (m + sd) / 1.414213562f;
    r = (m - sd) / 1.414213562f;
}
```

`tanhSat` corre dos veces, una por canal. `midside` corre una vez y ve los dos.

**Por qué el `tanh` solo genera armónicos impares.** La curva es simétrica: `tanh(−x) = −tanh(x)`. Una curva simétrica no distingue arriba de abajo, así que no puede producir el segundo armónico. Sí produce el tercero, el quinto y el séptimo.

![](img/viz-p4-tanh-curva-armonicos.png)

Medido con una FFT sobre `tanh(2·sen t)`, con la fundamental normalizada a 1:

| Armónico | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 9 |
|---|---|---|---|---|---|---|---|---|
| Amplitud | 1,000 | **0,000** | 0,169 | **0,000** | 0,038 | **0,000** | 0,009 | 0,002 |

Los pares salen exactamente en cero. No es que sean pequeños: no existen.

**Sobre el `1/√2`.** El enunciado usa `M = (L+R)/√2` y `S = (L−R)/√2`. Las fuentes canónicas escriben `M = L+R` y `S = L−R`, y reconstruyen con `L = (M+S)/2`. La diferencia es una **normalización de ganancia**, no otra matriz. Con la raíz de 2, Mid y Side conservan la potencia de L y R. Conviene decirlo así en clase, porque el factor no aparece en las referencias.

**Por qué el Mid/Side es transparente en 1 y 1.** Con las dos ganancias a 1, sale `L' = ((L+R) + (L−R)) / 2 = L`. La matriz es la identidad. El plugin no cambia nada hasta que se mueve un control.

**Qué pasa al mover Sides con una señal solo en la izquierda.** Con `R = 0`, la salida es `L' = L(mid+sides)/2` y `R' = L(mid−sides)/2`.

| Sides | Izquierda | Derecha | Qué se oye |
|---|---|---|---|
| 1 | +0 dB | silencio | igual que la entrada |
| 0 | −6 dB | −6 dB | mono, el seno al centro |
| 2 | +3,5 dB | −6 dB e invertida | más ancho, y la derecha en fase opuesta |

## 4 · Por qué con una guitarra mono no pasa nada

Con `L = R`, el side vale cero: `(L−R)/√2 = 0`. Todo lo que hay es Mid, porque Mid es la suma de los dos canales. Multiplicar cero por cualquier `sides` sigue dando cero. Por eso el control no hace nada audible.

Una toma de un solo micrófono es mono, y su contenido lateral es cero por definición. No es un defecto del plugin.

**Mid/Side no puede ensanchar una fuente mono.** Para eso hace falta decorrelación: un delay corto tipo Haas, un allpass o un chorus. Es una consecuencia de la aritmética, no de esta implementación.

Para saber en qué caso estás, haz el null test: duplica la pista, invierte la fase de una copia y suma. Si sale silencio, la señal es mono y el plugin se comporta como debe.

## 5 · Auto Makeup: qué hace y qué no

Sin compensar, subir `Input Gain` y `Drive` sube el nivel. Lo más fuerte suena mejor, y la comparación miente.

El makeup mide la RMS de la señal seca y la de la procesada, en el mismo bloque de audio. Aplica el cociente al final, con un seguidor de unos 200 ms y un tope de ±18 dB.

**Lo que sí hace.** Iguala el nivel entre bypass y activo. Eso permite oír el cambio de timbre sin el sesgo de volumen.

**Lo que no hace.** No iguala los picos. Y eso es a propósito: el `tanh` baja el factor de cresta. Si el makeup igualara picos, borraría justo lo que hay que oír.

**Lo que cuesta.** La ganancia se aplica después del bloque, así que llega un bloque tarde. Sirve para escuchar y para grabar el video. No sirve para imprimir una comparación con precisión de muestra.

**Con makeup a 0 la ruta es idéntica.** Es el defecto, y así se conserva la prueba de transparencia.

## 6 · Las cinco pruebas de la clase

Se hacen en el DAW, con un seno de 440 Hz y el analizador de espectro del host.

| # | Ajustes | Qué debe pasar |
|---|---|---|
| 1 | Drive 0, Input 1, Output 1, Mid 1, Sides 1 | La salida es idéntica a la entrada. Prueba de transparencia |
| 2 | Input 4, Drive 1 | El analizador muestra 440, 1320, 2200 y 3080. No aparece 880 |
| 3 | Input de 1 a 4, Drive 1 | El pico sube, pero menos de 12 dB. El `tanh` comprime las crestas |
| 4 | Sides 0 y luego 2 | Mono a −6 dB, después ancho con la derecha invertida |
| 5 | Output −1 | El nivel no cambia y la onda se invierte |

La prueba 2 es la que distingue este bloque del otro saturador de la plataforma. Ese lleva bias y produce armónicos pares. Este no.

## 7 · Cómo se compila

En `herramientas/sandbox`:

```bash
node minimo.mjs p4-enunciado            # escribe out/p4-enunciado-minimo
node minimo.mjs p4-enunciado --construir  # además compila e instala
```

JUCE se busca solo en `/Applications/JUCE-8.0.16-security`. Se puede forzar con `JUCE_DIR`.

El build copia el VST3 y el AU a las carpetas de usuario. No hace falta `sudo`.

## 8 · Límites conocidos

Van aquí, no en letra pequeña.

- **`auval` no pasa en esta máquina, y tampoco RPro2.** El registro de unidades de audio no lista ningún plugin de terceros. La puerta del AU está sin verificar por eso, no por el build.
- **Windows no está compilado.** El código se escribe portable, pero nadie lo construyó ahí.
- **Nadie lo escuchó todavía.** El DSP está verificado por contrato, no por oído.
- **La comparación de nivel es de RMS.** Con señales muy dinámicas el seguidor tarda en asentarse.

## 9 · Referencias externas

Comprobadas el 30-nov-2026. Todas devolvieron 200.

### Para proyectar: licencia abierta

| Qué | Dónde | Licencia |
|---|---|---|
| `tanh` con sus asíntotas, sin la recta `y = x` | Wikimedia Commons, `Tanh_plot_real.png` | dominio público |
| Aparición de armónicos en un elemento no lineal | Wikimedia Commons, `Armonicos.png` | CC BY-SA 3.0 |
| Geometría de micrófonos Mid/Side | Wikimedia Commons, `MS_stereo.svg` | CC BY-SA 3.0 |
| Espectro de un seno recortado | Wikimedia Commons, `Spectrogram of 40 Hz sine wave...` | CC BY-SA 4.0 |
| **Curva `tanh` contra `y = x` y armónicos medidos** | figura propia de esta nota | CC0 |

La última es la única que traza las dos curvas juntas. No existía con licencia abierta, así que se dibujó aquí.

### Para leer o enlazar

| Qué | Dónde |
|---|---|
| Teoría de soft clipping | CCRMA, *Soft Clipping* (§9.2, figura 9.3) |
| La frase que justifica los impares | CCRMA, *Enhancing Even Harmonics*: «any odd distortion law generates only odd-numbered harmonics» |
| Matriz Mid/Side y compatibilidad mono | Wikipedia, *Joint stereo* |
| El efecto audible del side | Wikipedia, *Stereophonic sound* |
| Crest factor, con la tabla del seno (1,414 · 3,01 dB) | Wikipedia, *Crest factor* |
| Pares cancelados en una etapa simétrica | Wikipedia, *Push–pull output* |
| `AudioProcessorValueTreeState` | docs.juce.com |
| `processBlock` y `AudioBuffer` | docs.juce.com |
| `ScopedNoDenormals` | docs.juce.com |
| `SmoothedValue` | docs.juce.com |
| `juce_add_plugin` y CMake | `docs/CMake API.md` del repo de JUCE |

### Vídeos

| # | Título | Canal | Duración | Idioma | Para qué |
|---|---|---|---|---|---|
| 1 | The Waveshaper Explained | Scale Audio | 10:14 | inglés, doblaje automático | la curva, capítulo «The Graph» desde 0:25 |
| 2 | Not all distortion is created equal | Julian Krause | 9:24 | solo inglés | pares contra impares, THD, recorte contra saturación |
| 3 | Odd vs Even Harmonic Distortion | Learn Audio Engineering | 6:34 | inglés, doblaje automático | prueba auditiva de pares e impares |
| 4 | Curso Mezcla y Masterización #9: Campo Estéreo | Olbaid Music | 9:46 | **español** | qué es mid-side y cómo se oye |
| 5 | The Magic Of Mid Side | Dan Worrall | 7:35 | solo inglés | escribe la matriz en código en vivo |
| 6 | Tour de armónicos pares e impares | En Clave de Retro | 8:19 | **español** | armónico por armónico, con audición |

Los vídeos 2 y 5 no tienen subtítulos. Son material del profesor, no del estudiante solo.

### Huecos, dichos

- **Nadie visionó los vídeos.** Se comprobó duración, canal, pistas de audio y capítulos del autor. El contenido plano a plano no está verificado.
- **Crest factor no tiene artículo en español.** Las tres variantes de título dan 404.
- **El `1/√2` no está en las fuentes canónicas.** Es normalización de ganancia, se presenta como tal.
- **Cuatro enlaces descartados**: Sound on Sound (410), iZotope (404), el artículo de Wikipedia sobre mid-side (404) y una figura de Commons que resultó ser un rectángulo oscuro al mirarla.

## 10 · Dónde vive el código

| Qué | Ruta |
|---|---|
| Repositorio público | https://github.com/Diegorandom/plugin4 |
| Fuente emitido | `herramientas/sandbox/out/p4-enunciado-minimo/` |
| Emisor | `herramientas/sandbox/minimo.mjs` |
| Bloques de DSP | `herramientas/sandbox/core.mjs`, entradas `tanhSat` y `midside` |
| VST3 instalado | `~/Library/Audio/Plug-Ins/VST3/Plugin4.vst3` |
| AU instalado | `~/Library/Audio/Plug-Ins/Components/Plugin4.component` |
