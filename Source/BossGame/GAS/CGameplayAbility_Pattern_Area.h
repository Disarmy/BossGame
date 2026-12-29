#pragma once

#include "CoreMinimal.h"
#include "GAS/CGameplayAbility_Pattern.h"
#include "CHitArea.h"
#include "CGameplayAbility_Pattern_Area.generated.h"

class ACAoE;

// 장판 중심을 어디에 둘지
UENUM(BlueprintType)
enum class ECPatternHitCenter : uint8
{
	Boss,
	Player,			// HitBegin 순간의 플레이어 위치에 고정
	FollowPlayer,	// 차오르는 동안 따라가다 멈춘 자리
	AimPlayer		// 중심은 보스, 차오르는 동안 플레이어 쪽으로
};

USTRUCT(BlueprintType)
struct FCPatternHit
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FCHitArea Area;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ECPatternHitCenter Center = ECPatternHitCenter::Boss;

	// 차오르는 시간 중 따라가는 비율, 남은 시간은 멈춰서 피할 틈을 줌
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0", ClampMax = "1",
		EditCondition = "Center == ECPatternHitCenter::FollowPlayer || Center == ECPatternHitCenter::AimPlayer", EditConditionHides))
	float FollowRatio = 0.7f;

	// 중심에서 보스 방향 기준으로 옮김, X 앞쪽, Y 오른쪽
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector2D Offset = FVector2D::ZeroVector;

	// 범위 방향만 돌림 (보스 정면 기준, AimPlayer는 플레이어 기준, 오른쪽이 +)
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Yaw = 0.0f;

	// 예고가 끝난 뒤 남아서 주기적으로 치는 시간, 0이면 한 번 치고 사라짐 (AoE Class가 있어야 남음)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0"))
	float PersistDuration = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0.1", EditCondition = "PersistDuration > 0", EditConditionHides))
	float PersistInterval = 1.0f;

	// 패턴이 끝나도 남고 긴 그로기 때 지움
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (EditCondition = "PersistDuration > 0", EditConditionHides))
	bool bKeepAfterPattern = false;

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
	virtual void OnDamaged(const FGameplayEventData& EventData) override;

private:
	FVector GetHitCenter() const;
	const FDataTableRowHandle& GetHitAttack(const FCPatternHit& Hit) const;
	void GetPendingTransform(const FCPendingPatternHit& Pending, FVector& OutCenter, FVector& OutForward) const;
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

	// 패턴 동안 남는 장판
	UPROPERTY()
	TArray<TObjectPtr<ACAoE>> PersistentAoEs;

	int32 NextHitIndex = 0;
};
