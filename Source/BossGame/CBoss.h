#pragma once

#include "CoreMinimal.h"
#include "CEnemy.h"
#include "GameplayTagContainer.h"
#include "GameplayEffectTypes.h"
#include "CBoss.generated.h"

class UGameplayAbility;

UCLASS()
class BOSSGAME_API ACBoss : public ACEnemy
{
	GENERATED_BODY()
	
public:
	ACBoss();

	virtual void ApplyKnockback(const FVector& Origin, float Distance, float Duration) override;
	virtual float GetMinHP() const override;

	void FinishPhaseChange();
	void SetWeaponState(const FGameplayTag& NewState);

	UFUNCTION(BlueprintPure, Category = "Weapon")
	FGameplayTag GetWeaponState() const { return WeaponState; }

protected:
	virtual void BeginPlay() override;

private:
	void OnHPChanged(const FOnAttributeChangeData& Data);

protected:
	// 1페이즈 HP가 이 비율에 닿으면 전환
	UPROPERTY(EditDefaultsOnly, Category = "Phase")
	float PhaseHPRatio = 0.6f;

	UPROPERTY(EditDefaultsOnly, Category = "Phase")
	TSubclassOf<UGameplayAbility> PhaseChangeAbility;

private:
	int32 Phase = 1;
	bool bPhaseChanging = false;
	FGameplayTag WeaponState;
};
