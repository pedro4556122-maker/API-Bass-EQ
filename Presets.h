#pragma once

#include <array>

namespace api55b
{

struct PresetData
{
    const char* name;
    int   hpfIdx;        // 0:Off, 1:20, 2:30, 3:40, 4:50, 5:60, 6:80
    int   subFreqIdx;    // 0:30, 1:40, 2:50, 3:60, 4:80, 5:100, 6:120
    float subGainDb;
    bool  subShelf;
    int   loMidFreqIdx;  // 0:100, 1:150, 2:200, 3:250, 4:300, 5:400, 6:500
    float loMidGainDb;
    int   midFreqIdx;    // 0:400, 1:600, 2:800, 3:1000, 4:1500, 5:2000, 6:2500
    float midGainDb;
    int   hiFreqIdx;     // 0:1500, 1:2500, 2:3200, 3:4000, 4:5000, 5:7000, 6:10000
    float hiGainDb;
    bool  hiShelf;
    float drivePct;      // 0..100
    float monoMakerHz;   // 0..200
    float outputDb;
    bool  propQ;
};

static constexpr std::array<PresetData, 7> kFactoryPresets = {{
    // Name                     HPF SubIdx SubG  Shelf  LMIdx  LMG   MIdx  MG    HIdx  HG    HShelf Drive Mono  Out   PropQ
    { "Flat (Init)",            0,  3,     0.0f, false, 2,     0.0f, 2,    0.0f, 2,    0.0f, false, 0.0f, 0.0f, 0.0f, true },
    { "P-Bass Motown Warmth",   2,  4,     4.0f, true,  3,     2.0f, 3,   -2.0f, 1,   -2.0f, true,  38.f, 90.f,-1.5f, true },
    { "Jazz Bass Finger Punch", 2,  3,     2.0f, false, 2,     4.0f, 2,    2.0f, 1,    2.0f, false, 25.f, 80.f,-1.5f, true },
    { "Rock Pick & Growl",      3,  4,     2.0f, false, 4,    -2.0f, 3,    4.0f, 2,    4.0f, false, 52.f, 100.f,-2.0f, true },
    { "Modern Metal Clack",     3,  3,     4.0f, false, 4,    -4.0f, 3,    2.0f, 3,    6.0f, false, 60.f, 110.f,-2.5f, true },
    { "Slap Scoop",             2,  2,     4.0f, true,  4,    -6.0f, 2,   -2.0f, 4,    4.0f, true,  30.f, 90.f,-2.0f, true },
    { "Synth Sub Weight",       1,  1,     6.0f, true,  2,    -2.0f, 0,    0.0f, 5,    2.0f, true,  42.f, 120.f,-2.5f, true }
}};

} // namespace api55b
