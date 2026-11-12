#include "audio/AudioSystem.h"

void AudioSettings::Reset() {
    m_unk8 = true;
    m_unkB = true;
    m_unkC = true;
    m_unkD = true;
    m_unk0 = 0;
    m_unk4 = 0;
    m_unk9 = false;
    m_unkA = false;
    m_unkE = false;
    m_unkF = false;
    m_unk20 = 0;
    m_unk24 = 0;
    m_unk38 = 0;
    m_unk10 = 8;
    m_unk14 = 8;
    m_unk3C = 1.0f;
    m_unk40 = 1.0f;
    m_unk18 = 256;
    m_unk1C = 64;
    m_unk28 = 256;
    m_unk2C = 16;
    m_sampleRate = 22050;
    m_channels = 2;
    m_3dDriverName = "";
    m_unk48 = 0;
    m_unk4C = false;
}
