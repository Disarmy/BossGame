#pragma once

#include "CoreMinimal.h"
#include "CEnemy.h"
#include "GameplayTagContainer.h"
#include "GameplayEffectTypes.h"
#include "CBoss.generated.h"

class UGameplayAbility;
class UStaticMesh;
class UStaticMeshComponent;
class ACAoE;

USTRUCT(BlueprintType)
struct FCBossWeaponMeshes
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Weapon")
	TObjectPtr<UStaticMesh> RightHand;

	UPROPERTY(EditAnywhere, Category = "Weapon")
	TObjectPtr<UStaticMesh> LeftHand;
};

UCLASS()
class BOSSGAME_API ACBoss : public ACEnemy
{
	GENERATED_BODY()
	
public:
	ACBoss();

	virtual void ApplyKnockback(const FVector& Origin, float Distance, float Duration) override;
	virtual float GetMinHP() const override;

	void FinishPhaseChange();
	void ResetGroggyGauge();
	void OnResponseSuccess();

	void SetWeaponState(const FGameplayTag& NewState);

	// 패턴이 끝나도 남는 장판, 긴 그로기 때 한 번에 지움
	void AddPersistentAoE(ACAoE* AoE);
	void RemoveAllPersistentAoE();

	UFUNCTION(BlueprintPure, Category = "Weapon")
	FGameplayTag GetWeaponState() const { return WeaponState; }

protected:
	virtual void BeginPlay() override;

private:
	void OnHPChanged(const FOnAttributeChangeData& Data);
	void OnGroggyGaugeChanged(const FOnAttributeChangeData& Data);

	void ApplyWeaponMeshes();
	UStaticMeshComponent* CreateWeaponComponent(FName Name, FName Socket);

protected:	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> RightWeapon;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> LeftWeapon;

	// 1페이즈 HP가 이 비율에 닿으면 전환
	UPROPERTY(EditDefaultsOnly, Category = "Phase")
	float PhaseHPRatio = 0.6f;

	UPROPERTY(EditDefaultsOnly, Category = "Phase")
	TSubclassOf<UGameplayAbility> PhaseChangeAbility;

	// 무력화 게이지가 0이 되면 실행
	UPROPERTY(EditDefaultsOnly, Category = "Groggy")
	TSubclassOf<UGameplayAbility> LongGroggyAbility;

	// 대응에 성공하면 실행
	UPROPERTY(EditDefaultsOnly, Category = "Groggy")
	TSubclassOf<UGameplayAbility> ShortGroggyAbility;

	// 대응 성공 때 깎는 양, 최대 게이지 비율
	UPROPERTY(EditDefaultsOnly, Category = "Groggy")
	float ResponseGroggyRatio = 0.25f;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon", meta = (Categories = "State.Weapon"))
	TMap<FGameplayTag, FCBossWeaponMeshes> WeaponMeshes;

private:
	int32 Phase = 1;
	bool bPhaseChanging = false;
	FGameplayTag WeaponState;
	TArray<TWeakObjectPtr<ACAoE>> PersistentAoEs;
};
