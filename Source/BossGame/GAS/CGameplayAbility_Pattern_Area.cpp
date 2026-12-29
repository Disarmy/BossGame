#include "GAS/CGameplayAbility_Pattern_Area.h"
#include "GAS/CGameplayTags.h"
#include "BossGame.h"
#include "CAoE.h"
#include "CBoss.h"
#include "CPlayer.h"
#include "CAttackData.h"
#include "GameFramework/Character.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"

void UCGameplayAbility_Pattern_Area::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	// 패턴이 끝나거나 취소되면 예고 중인 장판과 패턴 동안 남는 장판을 지움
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
	APawn* Player = Hit.Center != ECPatternHitCenter::Boss ? UGameplayStatics::GetPlayerPawn(Avatar, 0) : nullptr;

	FVector Center = GetHitCenter();
	if (Player && (Hit.Center == ECPatternHitCenter::Player || Hit.Center == ECPatternHitCenter::FollowPlayer)) {
		Center.X = Player->GetActorLocation().X;
		Center.Y = Player->GetActorLocation().Y;
	}
	Center += BossRotation.RotateVector(FVector(Hit.Offset.X, Hit.Offset.Y, 0.0f));

	float BaseYaw = BossRotation.Yaw;
	if (Player && Hit.Center == ECPatternHitCenter::AimPlayer) {
		FVector ToPlayer = Player->GetActorLocation() - Center;
		ToPlayer.Z = 0.0f;
		if (!ToPlayer.IsNearlyZero())
			BaseYaw = ToPlayer.Rotation().Yaw;
	}
	const FRotator HitRotation(0.0f, BaseYaw + Hit.Yaw, 0.0f);

	// 판정은 예고한 자리 그대로
	FCPendingPatternHit& Pending = PendingHits.AddDefaulted_GetRef();
	Pending.Index = Index;
	Pending.Center = Center;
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

	if (Hit.Center == ECPatternHitCenter::FollowPlayer)
		Pending.AoE->Follow(Player, Duration * Hit.FollowRatio);
	else if (Hit.Center == ECPatternHitCenter::AimPlayer)
		Pending.AoE->Aim(Player, Duration * Hit.FollowRatio, Hit.Yaw);
}

void UCGameplayAbility_Pattern_Area::OnPatternHit()
{
	AActor* Avatar = GetAvatarActorFromActorInfo();
	if (!Avatar || PendingHits.IsEmpty()) return;

	// 먼저 깔린 장판부터
	const FCPendingPatternHit Pending = PendingHits[0];
	PendingHits.RemoveAt(0);

	const FCPatternHit& Hit = Hits[Pending.Index];

	const FDataTableRowHandle& HitAttack = GetHitAttack(Hit);

	// 남는 장판은 장판이 멈춘 자리에서 직접 침
	if (Hit.PersistDuration > 0.0f && IsValid(Pending.AoE)) {
		Pending.AoE->Persist(Hit.PersistDuration, Hit.PersistInterval, MakeDamageSpec(DamageEffect, HitAttack));

		ACBoss* Boss = Hit.bKeepAfterPattern ? Cast<ACBoss>(Avatar) : nullptr;
		if (Boss)
			Boss->AddPersistentAoE(Pending.AoE);
		else
			PersistentAoEs.Add(Pending.AoE);
		return;
	}

	UWorld* World = Avatar->GetWorld();

	// 따라간 장판은 멈춘 자리와 방향으로 판정	
	FVector Center;
	FVector Forward;
	GetPendingTransform(Pending, Center, Forward);

	TArray<AActor*> Targets;
	Hit.Area.GetTargets(World, Center, Forward, Avatar, Targets);

	const FCBossAttackData* Row = HitAttack.GetRow<FCBossAttackData>(GetName());
	const bool bGuardable = Row && Row->ResponseTag == CTags::Data_Response_Guard;
	bool bGuarded = false;

	for (AActor* Target : Targets) {
		const ACPlayer* Player = bGuardable ? Cast<ACPlayer>(Target) : nullptr;
		if (Player && Player->IsGuarding(Avatar)) {
			bGuarded = true;
			continue;
		}

		ApplyDamageEffect(Target, DamageEffect, HitAttack);
	}

	if (IsValid(Pending.AoE))
		Pending.AoE->FinishTelegraph();

	// 디버그
	Hit.Area.DrawDebug(World, Center, Forward, !Targets.IsEmpty(), 1.0f);

	// 그로기가 이 패턴을 취소하므로 맨 마지막
	ACBoss* Boss = bGuarded ? Cast<ACBoss>(Avatar) : nullptr;
	if (Boss)
		Boss->OnResponseSuccess();
}

void UCGameplayAbility_Pattern_Area::OnDamaged(const FGameplayEventData& EventData)
{
	if (!EventData.InstigatorTags.HasTag(CTags::Ability_Trait_Counter)) return;

	const AActor* Attacker = EventData.Instigator;
	ACBoss* Boss = Cast<ACBoss>(GetAvatarActorFromActorInfo());
	if (!Attacker || !Boss) return;

	for (const FCPendingPatternHit& Pending : PendingHits) {
		const FCPatternHit& Hit = Hits[Pending.Index];
		const FCBossAttackData* Row = GetHitAttack(Hit).GetRow<FCBossAttackData>(GetName());
		if (!Row || Row->ResponseTag != CTags::Data_Response_Counter) continue;

		FVector Center;
		FVector Forward;
		GetPendingTransform(Pending, Center, Forward);
		if (!Hit.Area.Contains(Center, Forward, Attacker->GetActorLocation(), Attacker->GetSimpleCollisionRadius())) continue;

		// 그로기가 이 패턴을 취소하면서 PendingHits를 비우므로 바로 나감
		Boss->OnResponseSuccess();
		return;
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

void UCGameplayAbility_Pattern_Area::GetPendingTransform(const FCPendingPatternHit& Pending, FVector& OutCenter, FVector& OutForward) const
{
	OutCenter = Pending.Center;
	OutForward = Pending.Forward;
	if (!IsValid(Pending.AoE)) return;

	const FCPatternHit& Hit = Hits[Pending.Index];
	if (Hit.Center == ECPatternHitCenter::FollowPlayer)
		OutCenter = Pending.AoE->GetActorLocation() - FVector(0.0f, 0.0f, 1.0f);
	else if (Hit.Center == ECPatternHitCenter::AimPlayer)
		OutForward = Pending.AoE->GetActorForwardVector();
}

void UCGameplayAbility_Pattern_Area::RemoveAllAoE()
{
	for (const FCPendingPatternHit& Pending : PendingHits) {
		if (IsValid(Pending.AoE))
			Pending.AoE->Deactivate();
	}
	PendingHits.Empty();

	for (ACAoE* AoE : PersistentAoEs) {
		if (IsValid(AoE))
			AoE->Deactivate();
	}
	PersistentAoEs.Empty();
}
