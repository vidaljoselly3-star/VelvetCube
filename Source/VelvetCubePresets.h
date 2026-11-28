#pragma once

#include <array>

// VelvetCube by Vidal - presets y tabla de notas para el modo SYNC.
namespace VelvetCubePresets
{
    constexpr int numNotes = 9;

    inline const char* const noteNames[numNotes] =
        { "1/32", "1/16", "1/16 D", "1/8", "1/8 D", "1/4", "1/4 D", "1/2", "1/1" };

    // Duracion de cada nota en pulsos (negras).
    inline constexpr float noteBeats[numNotes] =
        { 0.125f, 0.25f, 0.375f, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f, 4.0f };

    struct Preset
    {
        const char* name;
        float timeMs;     // 5 - 1000 (modo libre)
        int   note;       // indice en noteNames (modo SYNC)
        float feedback;   // 0 - 100 %
        float mix;        // 0 - 100 %
        float tapeAge;    // 0 - 100 %
        float wowFlutter; // 0 - 100 %
        float lowCutHz;   // 20 - 1000 Hz
        float highCutHz;  // 1000 - 20000 Hz
        bool  sync;
        bool  pingPong;
        bool  loFi;
    };

    inline constexpr std::array<Preset, 5> presets {{
        { "Default Slapback",   110.0f, 3,  15.0f, 25.0f, 20.0f, 10.0f,  30.0f, 8000.0f, false, false, false },
        { "Vintage Tape Echo",  350.0f, 3,  45.0f, 35.0f, 60.0f, 45.0f,  45.0f, 3800.0f, false, false, false },
        { "Ping Pong Space",    375.0f, 4,  55.0f, 40.0f, 25.0f, 20.0f,  45.0f, 6000.0f, true,  true,  false },
        { "Dub Delay",          750.0f, 6,  72.0f, 45.0f, 70.0f, 50.0f, 115.0f, 2500.0f, true,  false, false },
        { "Infinite Ambient",   620.0f, 5, 100.0f, 50.0f, 50.0f, 60.0f,  65.0f, 2850.0f, false, true,  false }
    }};
}
