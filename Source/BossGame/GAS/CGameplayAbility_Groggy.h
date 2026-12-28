#pragma once

#include "CoreMinimal.h"
#include "GAS/CGameplayAbility.h"
#include "CGameplayAbility_Groggy.generated.h"

class UAnimMontage;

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

	// 지금 무기 상태에 맞는 몽타주
	UFUNCTION(BlueprintPure, Category = "Groggy")
	UAnimMontage* GetWeaponMontage() const;

protected:
	// 설치 장판을 지우고, 끝나면 무력화 게이지를 채움
	UPROPERTY(EditDefaultsOnly, Category = "Groggy")
	bool bLongGroggy = false;

	// 짧은 그로기는 무기를 들고 있어서 무기마다 다름
	UPROPERTY(EditDefaultsOnly, Category = "Groggy", meta = (Categories = "State.Weapon"))
	TMap<FGameplayTag, TObjectPtr<UAnimMontage>> WeaponMontages;
};
