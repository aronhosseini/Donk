// Generated from the factory preset table in the original NRGdonk binary.
#pragma once

namespace nrg
{

struct Preset
{
    const char* name;
    float pitch, decay, tone, fm, fdecay, sub, layer, sat, sides, noise, smash, volume;
    bool swoop, drive, glide;
    int engine, layertype, noisetype;
};

static constexpr int kNumPresets = 25;

static constexpr Preset kPresets[kNumPresets] =
{
    { "RIPLEY", 11.0f, 477.0f, 0.59f, 0.7f, 54.0f, 0.7f, 0.32f, 0.0f, 0.0f, 0.0f, 0.0f, -6.0f,
      false, true, false, 0, 3, 0 },
    { "DECKARD", 0.0f, 546.0f, 0.1f, 0.63f, 52.0f, 0.75f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -6.0f,
      false, false, false, 1, 0, 0 },
    { "NEO", 14.0f, 260.0f, 0.55f, 0.6f, 30.0f, 0.7f, 0.0f, 0.25f, 0.0f, 0.0f, 0.0f, -5.5f,
      false, false, false, 2, 0, 0 },
    { "TRINITY", 3.0f, 650.0f, 0.88f, 0.3f, 25.0f, 0.55f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -7.0f,
      false, false, true, 0, 0, 0 },
    { "MORPHEUS", 5.0f, 260.0f, 0.7f, 0.8f, 30.0f, 0.75f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -4.5f,
      false, false, false, 5, 0, 0 },
    { "SARAH CONNOR", 7.0f, 450.0f, 0.3f, 0.8f, 60.0f, 0.65f, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f, -7.0f,
      false, true, false, 4, 0, 0 },
    { "LEELOO", 0.0f, 900.0f, 0.75f, 0.15f, 25.0f, 0.7f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -6.0f,
      false, false, false, 0, 0, 0 },
    { "KORBEN DALLAS", 12.0f, 320.0f, 0.3f, 0.9f, 45.0f, 0.7f, 0.0f, 0.35f, 0.0f, 0.0f, 0.0f, -7.0f,
      false, false, false, 1, 0, 0 },
    { "ROY BATTY", 7.0f, 600.0f, 0.35f, 0.75f, 80.0f, 0.7f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -6.5f,
      false, false, false, 2, 0, 0 },
    { "PAUL ATREIDES", 21.0f, 1000.0f, 0.4f, 0.5f, 25.0f, 0.7f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -5.0f,
      true, false, false, 0, 0, 0 },
    { "MARTY MCFLY", 0.0f, 500.0f, 0.25f, 0.75f, 35.0f, 0.65f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -7.5f,
      false, false, false, 3, 0, 0 },
    { "DOC BROWN", 24.0f, 140.0f, 0.5f, 1.0f, 10.0f, 0.6f, 0.0f, 0.0f, 0.0f, 0.7f, 0.0f, -7.5f,
      false, false, false, 3, 0, 2 },
    { "ELLIE ARROWAY", 0.0f, 800.0f, 0.6f, 0.5f, 90.0f, 0.65f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -5.5f,
      false, false, false, 5, 0, 0 },
    { "SNAKE PLISSKEN", 0.0f, 380.0f, 0.08f, 1.0f, 25.0f, 0.7f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -3.0f,
      false, false, false, 0, 0, 0 },
    { "QUORRA", 16.0f, 850.0f, 0.55f, 0.45f, 120.0f, 0.7f, 0.3f, 0.3f, 0.0f, 0.0f, 0.25f, -5.0f,
      true, false, true, 3, 2, 0 },
    { "DAVE BOWMAN", 0.0f, 700.0f, 0.05f, 0.95f, 140.0f, 0.65f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -6.5f,
      false, false, false, 4, 0, 0 },
    { "FURIOSA", 22.0f, 1500.0f, 0.0f, 0.1f, 25.0f, 0.7f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -3.0f,
      true, false, false, 0, 0, 0 },
    { "RIDDICK", 12.0f, 400.0f, 0.6f, 0.9f, 25.0f, 0.7f, 0.0f, 0.0f, 0.0f, 0.0f, 0.55f, -8.0f,
      false, true, false, 0, 0, 0 },
    { "MURPH", 0.0f, 450.0f, 0.2f, 0.5f, 8.0f, 0.75f, 0.0f, 0.0f, 0.0f, 0.55f, 0.0f, -5.5f,
      false, false, false, 0, 0, 1 },
    { "VASQUEZ", 10.0f, 300.0f, 0.55f, 1.0f, 30.0f, 0.7f, 0.0f, 0.6f, 0.0f, 0.4f, 0.75f, -6.0f,
      false, true, false, 2, 0, 3 },
    { "KYLE REESE", 9.0f, 520.0f, 0.25f, 0.55f, 25.0f, 0.75f, 0.6f, 0.0f, 0.0f, 0.0f, 0.3f, -6.0f,
      false, false, false, 0, 0, 0 },
    { "COOPER", 2.0f, 700.0f, 0.1f, 0.4f, 15.0f, 0.75f, 0.55f, 0.0f, 0.0f, 0.0f, 0.25f, -6.0f,
      false, false, false, 5, 1, 0 },
    { "BISHOP", 19.0f, 220.0f, 0.75f, 0.6f, 12.0f, 0.65f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -7.5f,
      false, false, false, 1, 0, 0 },
    { "CHANI", 12.0f, 700.0f, 0.4f, 0.45f, 25.0f, 0.7f, 0.55f, 0.0f, 0.0f, 0.3f, 0.2f, -8.0f,
      true, false, false, 4, 3, 1 },
    { "NEWT", 11.0f, 300.0f, 0.35f, 0.7f, 25.0f, 0.7f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -3.0f,
      false, false, false, 0, 0, 0 },
};

} // namespace nrg
