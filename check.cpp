// ============================================================================
// Plugin4 - check.cpp
//
// Runs the real PluginProcessor without the plugin wrapper. Part one feeds a
// stereo block with known values and prints the Mid/Side output. Part two walks
// every preset and prints what it sets, so a preset that does nothing is visible.
// ============================================================================
#include "PluginProcessor.h"
#include <iostream>
#include <iomanip>

static float leer (PluginProcessor& p, const char* id)
{
    if (auto* prm = p.apvts.getParameter (id))
        return prm->convertFrom0to1 (prm->getValue());
    return 0.0f;
}

int main()
{
    PluginProcessor p;
    p.prepareToPlay (48000.0, 512);

    const float entradas[3][2] = { { 0.5f, 0.2f }, { 0.5f, 0.0f }, { 0.5f, 0.5f } };
    const char* nombres[3] = { "estereo (0.5 / 0.2)", "solo izquierda", "mono centrada" };
    const float valores[3] = { 0.0f, 1.0f, 2.0f };

    for (int c = 0; c < 3; ++c)
        for (int k = 0; k < 3; ++k)
        {
            auto fijar = [&p] (const char* id, float v)
            {
                if (auto* prm = p.apvts.getParameter (id))
                    prm->setValueNotifyingHost (prm->convertTo0to1 (v));
            };
            fijar ("tanhSat.inputGain", 0.0f);      // dB
            fijar ("tanhSat.drive", 0.0f);          // dry/wet
            fijar ("tanhSat.outputGain", 0.0f);     // dB
            fijar ("midside.mid", 1.0f);
            fijar ("midside.sides", valores[k]);
            fijar ("master.makeup", 0.0f);

            p.prepareToPlay (48000.0, 512);

            juce::AudioBuffer<float> buf (2, 512);
            juce::MidiBuffer midi;
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < 512; ++i)
                    buf.setSample (ch, i, entradas[c][ch]);

            p.processBlock (buf, midi);
            std::cout << std::left << std::setw (20) << nombres[c]
                      << " sides=" << (int) valores[k]
                      << " -> " << std::fixed << std::setprecision (4)
                      << buf.getSample (0, 511) << " " << buf.getSample (1, 511)
                      << std::endl;
        }

    std::cout << std::endl << "-- presets --" << std::endl;
    for (int i = 0; i < p.getNumPrograms(); ++i)
    {
        p.setCurrentProgram (i);
        p.prepareToPlay (48000.0, 512);
        std::cout << std::left << std::setw (4) << i
                  << std::setw (18) << p.getProgramName (i)
                  << " in " << std::setw (6) << leer (p, "tanhSat.inputGain")
                  << " drive " << std::setw (5) << leer (p, "tanhSat.drive")
                  << " mid " << std::setw (5) << leer (p, "midside.mid")
                  << " sides " << std::setw (5) << leer (p, "midside.sides")
                  << " makeup " << leer (p, "master.makeup")
                  << std::endl;
    }
    return 0;
}
