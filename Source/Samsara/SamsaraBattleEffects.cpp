#include "SamsaraBattleEffects.h"
#include "Particles/ParticleSystem.h"
#include "Sound/SoundBase.h"

const USamsaraBattleEffects& USamsaraBattleEffects::Get()
{
	const USamsaraBattleEffects* Effects = LoadObject<USamsaraBattleEffects>(nullptr, TEXT("/Game/Data/DA_BattleEffects.DA_BattleEffects"));
	return Effects ? *Effects : *GetDefault<USamsaraBattleEffects>();
}
