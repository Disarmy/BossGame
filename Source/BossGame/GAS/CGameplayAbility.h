#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "CGameplayAbility.generated.h"

class ACUnit;
struct FDataTableRowHandle;

UCLASS()
class BOSSGAME_API UCGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()
	
public:
	UCGameplayAbility();

	FORCEINLINE const FGameplayTag& GetInputTag() const { return InputTag; }

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	FGameplayEffectSpecHandle MakeDamageSpec(TSubclassOf<UGameplayEffect> Effect, const FDataTableRowHandle& AttackRow) const;

	void ApplyDamageEffect(AActor* Target, TSubclassOf<UGameplayEffect> Effect, const FDataTableRowHandle& AttackRow) const;

	void ClearActionStateTags() const;

	// 공용 쿨타임 GE에 어빌리티별 태그와 시간을 실어서 적용
	void ApplyTagCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayTagContainer& Tags, float Duration) const;

	UFUNCTION(BlueprintPure, Category = "Ability")
	bool GetAimLocation(FVector& OutLocation) const;

protected:
	UFUNCTION(BlueprintPure, Category = "Ability")
	ACUnit* GetUnit() const;

	UFUNCTION(BlueprintCallable, Category = "Ability")
	void FaceAim();

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	FGameplayTag InputTag;

	UPROPERTY(EditDefaultsOnly, Category = "Movement")
	bool bStopMovementOnActivate = false;
};
