#include "SamsaraBattleTypes.h"
#include "Misc/AutomationTest.h"

float USamsaraBattleConfig::GetBasicAttackRange(ESamsaraWeaponType WeaponType) const
{
	const bool bRanged = WeaponType == ESamsaraWeaponType::Ranged || WeaponType == ESamsaraWeaponType::Mystic;
	return (bRanged ? RangedAttackRange : MeleeAttackRange) * 100.f;
}

float USamsaraBattleConfig::GetElementMultiplier(ESamsaraElement Attacker, ESamsaraElement Target)
{
	using E = ESamsaraElement;
	if (Attacker == E::Undecided || Target == E::Undecided)
	{
		return 1.f;
	}
	if (Attacker == Target)
	{
		return 0.75f;
	}

	auto IsPair = [Attacker, Target](E A, E B) { return (Attacker == A && Target == B) || (Attacker == B && Target == A); };
	if (IsPair(E::Light, E::Dark) || IsPair(E::Fire, E::Water) || IsPair(E::Wind, E::Earth))
	{
		return 1.5f;
	}

	// 4원소 순환: 불 -> 바람 -> 물 -> 땅 -> 불. 화살표 방향은 1.25, 반대는 0.5
	const E Cycle[] = { E::Fire, E::Wind, E::Water, E::Earth };
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const E From = Cycle[Index];
		const E To = Cycle[(Index + 1) % 4];
		if (Attacker == From && Target == To) return 1.25f;
		if (Attacker == To && Target == From) return 0.5f;
	}
	return 1.f; // 묶음 사이
}

int32 USamsaraBattleConfig::CalcDamage(float Attack, float SkillMultiplier, float Defense, float ElementMultiplier, bool bCritical, bool bWeakness, bool bGuard) const
{
	if (Attack <= 0.f)
	{
		return 0;
	}
	float EffectiveDefense = FMath::Max(0.f, Defense) * (bGuard ? GuardDefenseMultiplier : 1.f);
	if (bWeakness)
	{
		EffectiveDefense = 0.f;
	}
	const float Damage = (Attack * SkillMultiplier - EffectiveDefense) * ElementMultiplier * (bCritical ? CriticalMultiplier : 1.f);
	// 방어력이 공격보다 높으면 0 (음수 데미지로 회복되지 않게)
	return FMath::Max(0, FMath::RoundToInt32(Damage));
}

ESamsaraReaction USamsaraBattleConfig::RollReaction(TFunctionRef<float()> Roll, bool bCanCounter, float EvadeChance, float GuardChance, float CounterChance)
{
	TArray<TPair<float, ESamsaraReaction>> Order;
	Order.Emplace(EvadeChance, ESamsaraReaction::Evade);
	Order.Emplace(GuardChance, ESamsaraReaction::Guard);
	if (bCanCounter)
	{
		Order.Emplace(CounterChance, ESamsaraReaction::Counter);
	}
	Order.StableSort([](const TPair<float, ESamsaraReaction>& A, const TPair<float, ESamsaraReaction>& B) { return A.Key > B.Key; });

	for (const TPair<float, ESamsaraReaction>& Entry : Order)
	{
		if (Roll() < Entry.Key)
		{
			return Entry.Value;
		}
	}
	return ESamsaraReaction::None;
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSamsaraBattleRulesTest, "Samsara.Battle.Rules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSamsaraBattleRulesTest::RunTest(const FString& Parameters)
{
	using E = ESamsaraElement;
	const USamsaraBattleConfig* Config = NewObject<USamsaraBattleConfig>();

	TestEqual(TEXT("기본"), Config->CalcDamage(20, 1, 10, 1, false, false, false), 10);
	TestEqual(TEXT("방어"), Config->CalcDamage(20, 1, 10, 1, false, false, true), 0);
	TestEqual(TEXT("약점"), Config->CalcDamage(20, 1, 10, 1, false, true, false), 20);
	TestEqual(TEXT("약점은 방어 반응도 무시"), Config->CalcDamage(20, 1, 10, 1, false, true, true), 20);
	TestEqual(TEXT("치명타 + 약점"), Config->CalcDamage(20, 1, 10, 1, true, true, false), 30);
	TestEqual(TEXT("스킬 배율"), Config->CalcDamage(20, 1.5f, 10, 1, false, false, false), 20);
	TestEqual(TEXT("속성 배율"), Config->CalcDamage(20, 1, 10, 1.5f, false, false, false), 15);
	TestEqual(TEXT("방어력이 더 높으면 0"), Config->CalcDamage(10, 1, 14, 1, false, false, false), 0);

	auto Element = [](E A, E B) { return USamsaraBattleConfig::GetElementMultiplier(A, B); };
	TestEqual(TEXT("빛->어둠"), Element(E::Light, E::Dark), 1.5f);
	TestEqual(TEXT("물->불"), Element(E::Water, E::Fire), 1.5f);
	TestEqual(TEXT("바람->땅"), Element(E::Wind, E::Earth), 1.5f);
	TestEqual(TEXT("불->바람"), Element(E::Fire, E::Wind), 1.25f);
	TestEqual(TEXT("바람->불"), Element(E::Wind, E::Fire), 0.5f);
	TestEqual(TEXT("바람->물"), Element(E::Wind, E::Water), 1.25f);
	TestEqual(TEXT("물->땅"), Element(E::Water, E::Earth), 1.25f);
	TestEqual(TEXT("땅->불"), Element(E::Earth, E::Fire), 1.25f);
	TestEqual(TEXT("불->땅"), Element(E::Fire, E::Earth), 0.5f);
	TestEqual(TEXT("같은 속성"), Element(E::Neutral, E::Neutral), 0.75f);
	TestEqual(TEXT("묶음 사이"), Element(E::Neutral, E::Fire), 1.f);
	TestEqual(TEXT("미정"), Element(E::Undecided, E::Undecided), 1.f);

	// 판정 순서: 방어 20% -> 반격 15% -> 회피 10%
	auto Reaction = [](TArray<float> Rolls, bool bCanCounter = true)
	{
		int32 Index = 0;
		return USamsaraBattleConfig::RollReaction([&Rolls, &Index]() { return Rolls[Index++]; }, bCanCounter, 0.10f, 0.20f, 0.15f);
	};
	TestTrue(TEXT("첫 판정은 방어"), Reaction({ 0.05f }) == ESamsaraReaction::Guard);
	TestTrue(TEXT("둘째 판정은 반격"), Reaction({ 0.9f, 0.05f }) == ESamsaraReaction::Counter);
	TestTrue(TEXT("셋째 판정은 회피"), Reaction({ 0.9f, 0.9f, 0.05f }) == ESamsaraReaction::Evade);
	TestTrue(TEXT("사거리 밖이면 반격을 건너뛰고 회피 판정"), Reaction({ 0.9f, 0.05f }, false) == ESamsaraReaction::Evade);
	TestTrue(TEXT("사거리 밖이면 반격 없음"), Reaction({ 0.9f, 0.12f }, false) == ESamsaraReaction::None);
	TestTrue(TEXT("모두 실패"), Reaction({ 0.9f, 0.9f, 0.9f }) == ESamsaraReaction::None);
	return true;
}
#endif
