#include "render/WaterSparkle.h"

float g_sparkleBattleScale = 1.0f;
bool g_bSwirlDisableShipBattle = true;

WaterSparkle::~WaterSparkle() {
    if (m_spSparkle != NULL) {
        if (m_spSparkle->GetParent() != NULL) {
            m_spSparkle->GetParent()->DetachChild(m_spSparkle);
        }
        m_spSparkle = NULL;
    }
    if (m_spSwirl != NULL) {
        if (m_spSwirl->GetParent() != NULL) {
            m_spSwirl->GetParent()->DetachChild(m_spSwirl);
        }
        m_spSwirl = NULL;
    }
}

// TODO(u102): not transcribed from e4660 (FUN_004e4660, the WATERSPARKLE ini group), e4d30, e4f70, e5240, e52c0,
// e5440, e54b0, e5530, e55f0 (WaterSparkle::Update), e59f0 (WaterSparkle::Reset), e6150, e62b0, e6320, e6480, and
// the scalar deleting destructors e4d00, e6290, e6300, e6360, e63c0, e63e0, e64f0, e6540, e6560, e6580.
