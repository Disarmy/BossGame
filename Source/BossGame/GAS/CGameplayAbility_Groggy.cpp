#include "GAS/CGameplayAbility_Groggy.h"
#include "GAS/CGameplayTags.h"
#include "CBoss.h"

UCGameplayAbility_Groggy::UCGameplayAbility_Groggy()
{
	FGameplayTagContainer Tags = GetAssetTags();
	Tags.AddTag(CTags::Ability_Boss_Groggy);
	SetAssetTags(Tags);

	// 진행 중인 패턴을 끊고 그로기 동안 새 패턴을 막음
	CancelAbilitiesWithTag.AddTag(CTags::Ability_Boss_Pattern);
	BlockAbilitiesWithTag.AddTag(CTags::Ability_Boss_Pattern);
	ActivationOwnedTags.AddTag(CTags::Lock_Rotate);
	ActivationOwnedTags.AddTag(CTags::State_Groggy);
}

void UCGameplayAbility_Groggy::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	ACBoss* Boss = Cast<ACBoss>(GetAvatarActorFromActorInfo());
	if (bLongGroggy && Boss)
		Boss->RemoveAllPersistentAoE();

	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UCGameplayAbility_Groggy::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	ACBoss* Boss = Cast<ACBoss>(GetAvatarActorFromActorInfo());

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);

	// 취소돼도 채움 (안 채우면 0에 묶여 다시 그로기가 안 됨)
	if (bLongGroggy && Boss)
		Boss->ResetGroggyGauge();
}

UAnimMontage* UCGameplayAbility_Groggy::GetWeaponMontage() const
{
	const ACBoss* Boss = Cast<ACBoss>(GetAvatarActorFromActorInfo());
	if (!Boss) return nullptr;

	const TObjectPtr<UAnimMontage>* Montage = WeaponMontages.Find(Boss->GetWeaponState());
	if (!Montage) {
		UE_LOG(LogTemp, Warning, TEXT("%s: no groggy montage for %s"), *GetName(), *Boss->GetWeaponState().ToString());
		return nullptr;
	}

	return *Montage;
}
