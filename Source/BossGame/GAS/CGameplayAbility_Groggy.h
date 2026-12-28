#pragma once

#include "CoreMinimal.h"
#include "GAS/CGameplayAbility.h"
#include "CGameplayAbility_Groggy.generated.h"

UCLASS()
class BOSSGAME_API UCGameplayAbility_Groggy : public UCGameplayAbility
{
	GENERATED_BODY()

public:
	UCGameplayAbility_Groggy();

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

protected:
	// 설치 장판을 지우고, 끝나면 무력화 게이지를 채움
	UPROPERTY(EditDefaultsOnly, Category = "Groggy")
	bool bLongGroggy = false;
};
