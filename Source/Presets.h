// Alpha XLim - factory presets.
#pragma once

namespace xlim
{
struct Preset
{
    const char* name;
    float threshold, ceiling, release;
    bool autoRelease, truePeak;
    float link;
    int dither, shaping;   // dither: 0 off, 1 = 24, 2 = 20, 3 = 16 bit
};

inline const Preset presets[] = {
    { "Default",                   0.0f, -1.0f,  60.0f, true,  true,  100.0f, 0, 1 },
    { "Transparent Master",       -3.0f, -1.0f, 100.0f, true,  true,  100.0f, 0, 1 },
    { "Streaming  -1 dBTP",       -6.0f, -1.0f,  60.0f, true,  true,  100.0f, 0, 1 },
    { "Loud Master",              -9.0f, -0.3f,  40.0f, true,  true,  100.0f, 0, 1 },
    { "Club / EDM",              -11.0f, -0.3f,  25.0f, true,  true,  100.0f, 0, 1 },
    { "Hip-Hop Punch",            -7.0f, -0.5f, 120.0f, false, true,  100.0f, 0, 1 },
    { "Rock / Live Drums",        -6.0f, -0.5f,  80.0f, true,  true,   80.0f, 0, 1 },
    { "Gentle Bus Glue",          -2.0f, -0.5f, 300.0f, true,  false, 100.0f, 0, 1 },
    { "Broadcast EBU R128",       -4.0f, -1.0f, 200.0f, true,  true,  100.0f, 0, 1 },
    { "Video Dialogue",           -6.0f, -2.0f, 150.0f, true,  true,  100.0f, 0, 1 },
    { "Podcast / Voice",          -8.0f, -1.0f,  80.0f, true,  true,  100.0f, 0, 1 },
    { "YouTube / Social",         -8.0f, -1.0f,  50.0f, true,  true,  100.0f, 0, 1 },
    { "CD Master 16-bit",         -6.0f, -0.3f,  60.0f, true,  true,  100.0f, 3, 2 },
    { "Hi-Res Master 24-bit",     -4.0f, -0.5f,  80.0f, true,  true,  100.0f, 1, 1 },
};

inline constexpr int numPresets = (int) (sizeof (presets) / sizeof (presets[0]));
} // namespace xlim
