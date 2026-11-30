// ============================================================================
// Plugin4 - tests.cpp
//
// La suite de la Práctica 4. Corre el procesador real, sin DAW, y comprueba
// cada mejora contra una medida. La obligatoria tiene que pasar. Además tiene
// que pasar al menos una electiva.
//
// Cada mejora se pide por su nombre, y ese nombre es el contrato:
//
//   master.bypass      0 = procesando, 1 = en bypass      (obligatoria)
//   master.polarity    0 = normal, 1 = fase invertida     (electiva)
//   master.trimDb      ganancia de salida, en dB          (electiva)
//   master.oversample  0 = sin sobremuestreo, 1 = 4x      (electiva)
//   master.correlation medidor de correlacion, -1 a +1    (electiva)
//
// Si el parametro no existe, la prueba FALLA y dice que contrato falta.
// ============================================================================
#include "PluginProcessor.h"
#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <iostream>
#include <iomanip>
#include <vector>

static int pasan = 0, fallan = 0, omiten = 0;

static void ok (bool cond, const juce::String& nombre, const juce::String& detalle = {})
{
    std::cout << (cond ? "  PASA   " : "  FALLA  ") << nombre;
    if (detalle.isNotEmpty()) std::cout << "  ·  " << detalle;
    std::cout << std::endl;
    cond ? ++pasan : ++fallan;
}

static void omite (const juce::String& nombre, const juce::String& motivo)
{
    std::cout << "  OMITE  " << nombre << "  ·  " << motivo << std::endl;
    ++omiten;
}

static juce::RangedAudioParameter* param (PluginProcessor& p, const char* id)
{
    return dynamic_cast<juce::RangedAudioParameter*> (p.apvts.getParameter (id));
}

static void fijar (PluginProcessor& p, const char* id, float v)
{
    if (auto* prm = param (p, id))
        prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

static float leer (PluginProcessor& p, const char* id)
{
    if (auto* prm = param (p, id))
        return prm->convertFrom0to1 (prm->getValue());
    return 0.0f;
}

// Deja el plugin en un estado conocido: sin saturacion, sin estereo, sin makeup.
static void neutro (PluginProcessor& p)
{
    fijar (p, "tanhSat.inputGain", 0.0f);
    fijar (p, "tanhSat.drive", 1.0f);
    fijar (p, "tanhSat.outputGain", 0.0f);
    fijar (p, "midside.mid", 1.0f);
    fijar (p, "midside.sides", 1.0f);
    fijar (p, "master.makeup", 0.0f);
}

// Procesa n muestras de un seno, en bloques de `bloque`. `alPasar` se llama
// antes de cada bloque y recibe el indice de muestra donde empieza.
static std::vector<float> render (PluginProcessor& p, int n, double frecuencia, double sr,
                                  int bloque = 64,
                                  std::function<void (int)> alPasar = {})
{
    std::vector<float> salida ((size_t) n);
    juce::MidiBuffer midi;

    for (int pos = 0; pos < n; pos += bloque)
    {
        const int m = juce::jmin (bloque, n - pos);
        if (alPasar) alPasar (pos);

        juce::AudioBuffer<float> buf (2, m);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < m; ++i)
                buf.setSample (ch, i, (float) std::sin (2.0 * juce::MathConstants<double>::pi
                                                        * frecuencia * (pos + i) / sr));

        p.processBlock (buf, midi);
        for (int i = 0; i < m; ++i) salida[(size_t) (pos + i)] = buf.getSample (0, i);
    }
    return salida;
}

static float pasoMaximo (const std::vector<float>& v, int desde, int hasta)
{
    float peor = 0.0f;
    for (int i = juce::jmax (1, desde); i < juce::jmin ((int) v.size(), hasta); ++i)
        peor = juce::jmax (peor, std::abs (v[(size_t) i] - v[(size_t) (i - 1)]));
    return peor;
}

// ---------------------------------------------------------------------------
// 1. OBLIGATORIA · bypass sin clic
//
// Un seno de 48 Hz con el bypass conmutado en los extremos de la onda. Sin
// rampa, el cambio de ganancia ocurre en una muestra y el salto es enorme.
// Con rampa, la ganancia se mueve a lo largo de miles de muestras.
// ---------------------------------------------------------------------------
static void pruebaBypass (PluginProcessor& p)
{
    std::cout << "\n[1] Bypass con crossfade  (obligatoria)\n";

    if (param (p, "master.bypass") == nullptr)
    {
        ok (false, "el control master.bypass existe",
            "falta el parametro: sin el, el bypass no se puede automatizar");
        return;
    }

    const double sr = 48000.0;
    const int n = 4096;
    p.prepareToPlay (sr, 64);
    neutro (p);

    // 48 Hz: un periodo son 1000 muestras. Con bloques de 64, conmutar en 256 y
    // en 768 cae en la cresta y en el valle, que es el peor caso.
    std::vector<float> salida = render (p, n, 48.0, sr, 64, [&p] (int pos)
    {
        if (pos == 256 || pos == 768) fijar (p, "master.bypass", 1.0f);
        if (pos == 512 || pos == 1024) fijar (p, "master.bypass", 0.0f);
    });

    const float enRegimen = juce::jmax (pasoMaximo (salida, 1100, 2000),
                                        pasoMaximo (salida, 2100, 3000));
    const float enTransicion = juce::jmax (pasoMaximo (salida, 250, 400),
                                          pasoMaximo (salida, 760, 900));

    const float razon = enRegimen > 0.0f ? enTransicion / enRegimen : 1.0e9f;

    ok (razon <= 2.0f, "el salto en la conmutacion no pasa del doble del normal",
        "transicion " + juce::String (enTransicion, 5)
        + " / regimen " + juce::String (enRegimen, 5)
        + " = " + juce::String (razon, 2));
}

// ---------------------------------------------------------------------------
// 2. ELECTIVA · polaridad y trim de salida
// ---------------------------------------------------------------------------
static void pruebaPolaridad (PluginProcessor& p)
{
    std::cout << "\n[2] Polaridad y trim  (electiva)\n";

    if (param (p, "master.polarity") == nullptr || param (p, "master.trimDb") == nullptr)
    {
        omite ("polaridad y trim", "no declaraste master.polarity y master.trimDb");
        return;
    }

    const double sr = 48000.0;
    p.prepareToPlay (sr, 64);
    neutro (p);
    fijar (p, "master.trimDb", 0.0f);
    fijar (p, "master.polarity", 0.0f);
    const auto normal = render (p, 512, 480.0, sr);

    neutro (p);
    fijar (p, "master.trimDb", 0.0f);
    fijar (p, "master.polarity", 1.0f);
    const auto invertida = render (p, 512, 480.0, sr);

    float peor = 0.0f;
    for (size_t i = 0; i < normal.size(); ++i)
        peor = juce::jmax (peor, std::abs (invertida[i] + normal[i]));
    ok (peor < 1.0e-5f, "polaridad invertida es -1 exacto", "error " + juce::String (peor, 8));

    neutro (p);
    fijar (p, "master.polarity", 0.0f);
    fijar (p, "master.trimDb", -6.0f);
    const auto atenuada = render (p, 512, 480.0, sr);

    const float esperado = std::pow (10.0f, -6.0f / 20.0f);
    float peorEscala = 0.0f;
    for (size_t i = 0; i < normal.size(); ++i)
        if (std::abs (normal[i]) > 1.0e-3f)
            peorEscala = juce::jmax (peorEscala, std::abs (atenuada[i] / normal[i] - esperado));
    ok (peorEscala < 0.01f, "trim de -6 dB escala por 0.501",
        "error " + juce::String (peorEscala, 6));
}

// ---------------------------------------------------------------------------
// 3. ELECTIVA · oversampling
// ---------------------------------------------------------------------------
static void pruebaOversampling (PluginProcessor& p)
{
    std::cout << "\n[3] Oversampling  (electiva)\n";

    if (param (p, "master.oversample") == nullptr)
    {
        omite ("oversampling", "no declaraste master.oversample");
        return;
    }
    if (p.getLatencySamples() <= 0)
    {
        ok (false, "el plugin declara su latencia",
            "getLatencySamples() = 0. Un sobremuestreo sin latencia declarada descuadra el host");
        return;
    }

    const double sr = 48000.0;
    const int orden = 12, n = 1 << orden;

    auto alias = [&] (float sobremuestreo)
    {
        p.prepareToPlay (sr, 64);
        neutro (p);
        fijar (p, "tanhSat.inputGain", 12.0f);
        fijar (p, "master.oversample", sobremuestreo);

        const int conLatencia = n + (int) p.getLatencySamples() + 64;
        const auto salida = render (p, conLatencia, 5000.0, sr);

        juce::dsp::FFT fft (orden);
        std::vector<float> datos ((size_t) n * 2, 0.0f);
        const int desde = (int) salida.size() - n;
        for (int i = 0; i < n; ++i) datos[(size_t) i] = salida[(size_t) (desde + i)];
        fft.performFrequencyOnlyForwardTransform (datos.data());

        // Con 5 kHz, el 9.o armonico son 45 kHz y pliega a 3 kHz. Ahi se mide.
        const int bin = (int) std::round (3000.0 * n / sr);
        float peor = 0.0f;
        for (int b = bin - 2; b <= bin + 2; ++b) peor = juce::jmax (peor, datos[(size_t) b]);
        return peor;
    };

    const float sin = alias (0.0f), con = alias (1.0f);
    const float db = 20.0f * std::log10 (juce::jmax (con, 1.0e-9f) / juce::jmax (sin, 1.0e-9f));
    ok (db <= -6.0f, "el alias baja al menos 6 dB con el sobremuestreo",
        juce::String (db, 1) + " dB en 3 kHz");
}

// ---------------------------------------------------------------------------
// 4. ELECTIVA · medidor de correlacion
// ---------------------------------------------------------------------------
static void pruebaCorrelacion (PluginProcessor& p)
{
    std::cout << "\n[4] Medidor de correlacion  (electiva)\n";

    if (param (p, "master.correlation") == nullptr)
    {
        omite ("medidor de correlacion", "no declaraste master.correlation");
        return;
    }

    const double sr = 48000.0;
    p.prepareToPlay (sr, 512);
    neutro (p);

    auto medir = [&] (float gananciaDerecha)
    {
        juce::AudioBuffer<float> buf (2, 4096);
        juce::MidiBuffer midi;
        for (int i = 0; i < 4096; ++i)
        {
            const float v = (float) std::sin (2.0 * juce::MathConstants<double>::pi * 440.0 * i / sr);
            buf.setSample (0, i, v);
            buf.setSample (1, i, v * gananciaDerecha);
        }
        p.processBlock (buf, midi);
        return leer (p, "master.correlation");
    };

    const float mono = medir (1.0f), antifase = medir (-1.0f);
    ok (std::abs (mono - 1.0f) <= 0.05f, "en mono marca +1", juce::String (mono, 3));
    ok (std::abs (antifase + 1.0f) <= 0.05f, "en antifase marca -1", juce::String (antifase, 3));
}

int main()
{
    PluginProcessor p;

    std::cout << "Plugin4 · suite de la Practica 4\n";
    std::cout << "================================\n";

    pruebaBypass (p);
    pruebaPolaridad (p);
    pruebaOversampling (p);
    pruebaCorrelacion (p);

    std::cout << "\n--------------------------------\n";
    std::cout << "pasan " << pasan << " · fallan " << fallan << " · omiten " << omiten << "\n";

    const bool electiva = (param (p, "master.polarity") != nullptr)
                       || (param (p, "master.oversample") != nullptr)
                       || (param (p, "master.correlation") != nullptr);

    if (fallan > 0)
    {
        std::cout << "ROJO · arregla lo que falla antes de entregar\n";
        return 1;
    }
    if (! electiva)
    {
        std::cout << "ROJO · falta la electiva: implementa una del menu\n";
        return 1;
    }
    std::cout << "VERDE · la obligatoria y una electiva pasan\n";
    return 0;
}
