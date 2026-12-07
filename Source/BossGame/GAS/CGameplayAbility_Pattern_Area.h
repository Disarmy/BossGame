#pragma once

#include "CoreMinimal.h"
#include "GAS/CGameplayAbility_Pattern.h"
#include "CHitArea.h"
#include "CGameplayAbility_Pattern_Area.generated.h"

class ACAoE;

// 패턴 하나당 공격 한 번
USTRUCT(BlueprintType)
struct FCPatternHit
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FCHitArea Area;

	// 보스 기준 X 앞쪽, Y 오른쪽
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector2D Offset = FVector2D::ZeroVector;

	// 범위 방향만 돌림 (보스 정면 기준, 오른쪽이 +)
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Yaw = 0.0f;

	// 비우면 패턴의 Attack
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (RowType = "/Script/BossGame.CBossAttackData"))
	FDataTableRowHandle Attack;
};

// HitBegin에서 깔고 Hit에서 판정할 공격
USTRUCT()
struct FCPendingPatternHit
{
	GENERATED_BODY()

	int32 Index = INDEX_NONE;
	FVector Center = FVector::ZeroVector;
	FVector Forward = FVector::ForwardVector;

	UPROPERTY()
	TObjectPtr<ACAoE> AoE;
};

UCLASS()
class BOSSGAME_API UCGameplayAbility_Pattern_Area : public UCGameplayAbility_Pattern
{
	GENERATED_BODY()

protected:	
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	virtual void OnPatternHitBegin(float Duration) override;
	virtual void OnPatternHit() override;

private:
	FVector GetHitCenter() const;	
	const FDataTableRowHandle& GetHitAttack(const FCPatternHit& Hit) const;
	void RemoveAllAoE();


protected:
	// 몽타주 Pattern Hit의 시작 순서대로 씀
	UPROPERTY(EditDefaultsOnly, Category = "Hit")
	TArray<FCPatternHit> Hits;

	// 비우면 예고 없이 타격만
	UPROPERTY(EditDefaultsOnly, Category = "Hit")
	TSubclassOf<ACAoE> AoEClass;

private:
	UPROPERTY()
	TArray<FCPendingPatternHit> PendingHits;

	int32 NextHitIndex = 0;
};
