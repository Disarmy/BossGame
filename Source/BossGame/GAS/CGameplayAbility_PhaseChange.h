#pragma once

#include "CoreMinimal.h"
#include "GAS/CGameplayAbility.h"
#include "CGameplayAbility_PhaseChange.generated.h"

UCLASS()
class BOSSGAME_API UCGameplayAbility_PhaseChange : public UCGameplayAbility
{
	GENERATED_BODY()
	
public:
	UCGameplayAbility_PhaseChange();

protected:
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
};
