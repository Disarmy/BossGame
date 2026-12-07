#include "GAS/CGameplayAbility_Pattern_Area.h"
#include "BossGame.h"
#include "CAoE.h"
#include "CAttackData.h"
#include "GameFramework/Character.h"
#include "Components/CapsuleComponent.h"
#include "DrawDebugHelpers.h"

void UCGameplayAbility_Pattern_Area::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	// 타격 전에 패턴이 끝나거나 취소되면 장판도 같이 사라짐
	RemoveAllAoE();
	NextHitIndex = 0;

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UCGameplayAbility_Pattern_Area::OnPatternHitBegin(float Duration)
{
	AActor* Avatar = GetAvatarActorFromActorInfo();
	if (!Avatar) return;

	if (!Hits.IsValidIndex(NextHitIndex)) {
		UE_LOG(LogTemp, Warning, TEXT("%s: more Pattern Hit notifies than Hits (%d)"), *GetName(), Hits.Num());
		return;
	}

	const int32 Index = NextHitIndex++;
	const FCPatternHit& Hit = Hits[Index];

	const FRotator BossRotation(0.0f, Avatar->GetActorRotation().Yaw, 0.0f);
	const FRotator HitRotation(0.0f, BossRotation.Yaw + Hit.Yaw, 0.0f);

	// 판정은 예고한 자리 그대로
	FCPendingPatternHit& Pending = PendingHits.AddDefaulted_GetRef();
	Pending.Index = Index;
	Pending.Center = GetHitCenter() + BossRotation.RotateVector(FVector(Hit.Offset.X, Hit.Offset.Y, 0.0f));
	Pending.Forward = HitRotation.Vector();

	if (!AoEClass) return;

	FActorSpawnParameters Params;
	Params.Owner = Avatar;
	Params.Instigator = Cast<APawn>(Avatar);

	// 바닥과 겹치지 않게 살짝 띄움
	const FVector Location = Pending.Center + FVector(0.0f, 0.0f, 1.0f);

	Pending.AoE = Avatar->GetWorld()->SpawnActor<ACAoE>(AoEClass, Location, HitRotation, Params);
	if (!Pending.AoE) return;

	const FCBossAttackData* Row = GetHitAttack(Hit).GetRow<FCBossAttackData>(GetName());
	Pending.AoE->Telegraph(Hit.Area, Duration, Row ? Row->ResponseTag : FGameplayTag());
}

void UCGameplayAbility_Pattern_Area::OnPatternHit()
{
	AActor* Avatar = GetAvatarActorFromActorInfo();
	if (!Avatar || PendingHits.IsEmpty()) return;

	// 먼저 깔린 장판부터
	const FCPendingPatternHit Pending = PendingHits[0];
	PendingHits.RemoveAt(0);

	const FCPatternHit& Hit = Hits[Pending.Index];
	UWorld* World = Avatar->GetWorld();

	TArray<AActor*> Targets;
	Hit.Area.GetTargets(World, Pending.Center, Pending.Forward, Avatar, Targets);

	const FDataTableRowHandle& HitAttack = GetHitAttack(Hit);
	for (AActor* Target : Targets)
		ApplyDamageEffect(Target, DamageEffect, HitAttack);

	if (IsValid(Pending.AoE))
		Pending.AoE->FinishTelegraph();

	if (CDebug::bDrawHit) {
		const FColor Color = Targets.IsEmpty() ? FColor::Green : FColor::Red;
		DrawDebugCircle(World, Pending.Center, Hit.Area.Radius, 32, Color, false, 1.0f, 0, 2.0f, FVector::ForwardVector, FVector::RightVector, false);
		if (Hit.Area.InnerRadius > 0.0f)
			DrawDebugCircle(World, Pending.Center, Hit.Area.InnerRadius, 32, Color, false, 1.0f, 0, 2.0f, FVector::ForwardVector, FVector::RightVector, false);
	}
}

FVector UCGameplayAbility_Pattern_Area::GetHitCenter() const
{
	const AActor* Avatar = GetAvatarActorFromActorInfo();
	FVector Center = Avatar ? Avatar->GetActorLocation() : FVector::ZeroVector;

	if (const ACharacter* Character = Cast<ACharacter>(Avatar))
		Center.Z -= Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

	return Center;
}

const FDataTableRowHandle& UCGameplayAbility_Pattern_Area::GetHitAttack(const FCPatternHit& Hit) const
{
	return Hit.Attack.IsNull() ? Attack : Hit.Attack;
}

void UCGameplayAbility_Pattern_Area::RemoveAllAoE()
{
	for (const FCPendingPatternHit& Pending : PendingHits) {
		if (IsValid(Pending.AoE))
			Pending.AoE->Deactivate();
	}

	PendingHits.Empty();
}
