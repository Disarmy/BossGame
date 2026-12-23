#include "CHitArea.h"
#include "BossGame.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"

bool FCHitArea::Contains(const FVector& Center, const FVector& Forward, const FVector& Point, float TargetRadius) const
{
	FVector ToPoint = Point - Center;
	ToPoint.Z = 0.0f;
	const float Dist = ToPoint.Size();

	if (Dist - TargetRadius > Radius) return false;
	if (Dist + TargetRadius < InnerRadius) return false;
	if (Angle >= 360.0f || Dist <= KINDA_SMALL_NUMBER) return true;

	const float CosHalf = FMath::Cos(FMath::DegreesToRadians(Angle * 0.5f));
	return FVector::DotProduct(Forward, ToPoint / Dist) >= CosHalf;
}

void FCHitArea::GetTargets(const UWorld* World, const FVector& Center, const FVector& Forward, const AActor* Ignore, TArray<AActor*>& OutTargets) const
{
	if (!World) return;

	// 바깥 반지름 구로 후보를 모은 뒤 수학 검사
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(HitArea), false, Ignore);
	World->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity,
		FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(Radius), Params);

	for (const FOverlapResult& Overlap : Overlaps) {
		AActor* Target = Overlap.GetActor();
		if (!Target || OutTargets.Contains(Target)) continue;

		if (Contains(Center, Forward, Target->GetActorLocation(), Target->GetSimpleCollisionRadius()))
			OutTargets.Add(Target);
	}
}

void FCHitArea::DrawDebug(const UWorld* World, const FVector& Center, const FVector& Forward, bool bHit, float LifeTime) const
{
#if ENABLE_DRAW_DEBUG
	if (!World || !CDebug::bDrawHit) return;

	const FColor Color = bHit ? FColor::Red : FColor::Green;

	DrawDebugCircle(World, Center, Radius, 32, Color, false, LifeTime, 0, 2.0f, FVector::ForwardVector, FVector::RightVector, false);
	if (InnerRadius > 0.0f)
		DrawDebugCircle(World, Center, InnerRadius, 32, Color, false, LifeTime, 0, 2.0f, FVector::ForwardVector, FVector::RightVector, false);

	// 부채꼴의 양쪽 경계
	if (Angle < 360.0f) {
		for (const float Sign : { -1.0f, 1.0f }) {
			const FVector Edge = Forward.RotateAngleAxis(Sign * Angle * 0.5f, FVector::UpVector);
			DrawDebugLine(World, Center + Edge * InnerRadius, Center + Edge * Radius, Color, false, LifeTime, 0, 2.0f);
		}
	}
#endif
}