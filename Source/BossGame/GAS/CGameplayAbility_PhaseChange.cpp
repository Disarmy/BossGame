#include "GAS/CGameplayAbility_PhaseChange.h"
#include "GAS/CGameplayTags.h"
#include "CBoss.h"

UCGameplayAbility_PhaseChange::UCGameplayAbility_PhaseChange()
{
	// 진행 중인 패턴을 끊고 전환 동안 새 패턴을 막음
	CancelAbilitiesWithTag.AddTag(CTags::Ability_Boss_Pattern);
	BlockAbilitiesWithTag.AddTag(CTags::Ability_Boss_Pattern);

	// 그로기 중에 2페이즈 체력에 닿으면 전환이 먼저
	CancelAbilitiesWithTag.AddTag(CTags::Ability_Boss_Groggy);
	BlockAbilitiesWithTag.AddTag(CTags::Ability_Boss_Groggy);

	ActivationOwnedTags.AddTag(CTags::Lock_Rotate);
}

void UCGameplayAbility_PhaseChange::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	ACBoss* Boss = Cast<ACBoss>(GetAvatarActorFromActorInfo());

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);

	// 취소돼도 넘어감 (안 넘어가면 HP가 문턱에 계속 묶임)
	if (Boss)
		Boss->FinishPhaseChange();
}
