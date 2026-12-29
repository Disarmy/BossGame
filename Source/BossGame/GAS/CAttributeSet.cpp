#include "CAttributeSet.h"
#include "CUnit.h"
#include "GameplayEffectExtension.h"
#include "GAS/CGameplayTags.h"
#include "AbilitySystemBlueprintLibrary.h"

void UCAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetHPAttribute()) {
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHP());
	}
	else if (Attribute == GetGroggyGaugeAttribute()) {
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxGroggyGauge());
	}
}

void UCAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData & Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetDamageAttribute()) {
		const float LocalDamage = GetDamage();
		SetDamage(0.0f);

		if (LocalDamage > 0.0f) {
			ACUnit* Unit = Cast<ACUnit>(GetOwningActor());

			// 이미 최저 HP 아래(치트 등)면 지금 HP가 바닥
			const float MinHP = FMath::Min(Unit ? Unit->GetMinHP() : 0.0f, GetHP());
			SetHP(FMath::Clamp(GetHP() - LocalDamage, MinHP, GetMaxHP()));

			// HP 0 → 사망 (마지막 일격에는 피격 반응을 보내지 않음)
			if (GetHP() <= 0.0f) {
				if (Unit)
					Unit->Die(Data.EffectSpec.GetContext().GetInstigator());
				return;
			}

			// 게이지가 없는 유닛은 MaxGroggyGauge가 0, 그로기 중에는 안 깎임
			const float GroggyDamage = Data.EffectSpec.GetSetByCallerMagnitude(CTags::Data_GroggyDamage, false, 0.0f);
			const bool bGroggy = GetOwningAbilitySystemComponent()->HasMatchingGameplayTag(CTags::State_Groggy);
			if (GroggyDamage > 0.0f && GetMaxGroggyGauge() > 0.0f && !bGroggy)
				SetGroggyGauge(FMath::Clamp(GetGroggyGauge() - GroggyDamage, 0.0f, GetMaxGroggyGauge()));

			AActor* Instigator = Data.EffectSpec.GetContext().GetInstigator();

			// 넉백: 양수면 공격자 중심에서 바깥으로, 음수면 공격자 쪽
			const float Knockback = Data.EffectSpec.GetSetByCallerMagnitude(CTags::Data_Knockback, false, 0.0f);
			if (!FMath::IsNearlyZero(Knockback) && Instigator && Unit) {
				const float KnockbackDuration = Data.EffectSpec.GetSetByCallerMagnitude(CTags::Data_KnockbackDuration, false, 0.3f);
				Unit->ApplyKnockback(Instigator->GetActorLocation(), Knockback, KnockbackDuration);
			}

			// 피격 이벤트: 세부 태그를 보내면 부모 Event.Hit 트리거도 같이 발동
			const FGameplayTagContainer& SpecTags = Data.EffectSpec.GetDynamicAssetTags();
			FGameplayTag HitTag = CTags::Event_Hit;
			if (SpecTags.HasTagExact(CTags::Data_HitReact_Down))
				HitTag = CTags::Event_Hit_Down;
			else if (SpecTags.HasTagExact(CTags::Data_HitReact_Flinch))
				HitTag = CTags::Event_Hit_Flinch;

			FGameplayEventData EventData;
			EventData.EventTag = HitTag;
			EventData.Instigator = Instigator;
			EventData.EventMagnitude = LocalDamage;
			EventData.InstigatorTags = Data.EffectSpec.CapturedSourceTags.GetSpecTags();
			UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(GetOwningActor(), HitTag, EventData);
		}
	}
	else if (Data.EvaluatedData.Attribute == GetHPAttribute()) {
		SetHP(FMath::Clamp(GetHP(), 0.0f, GetMaxHP()));
	}
}
