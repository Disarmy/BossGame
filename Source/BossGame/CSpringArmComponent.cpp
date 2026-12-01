#include "CSpringArmComponent.h"
#include "CUnit.h"

void UCSpringArmComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	CurrentOffset = FMath::VInterpTo(CurrentOffset, GetDesiredOffset(), DeltaTime, FocusInterpSpeed);

	// 이동이 끝난 뒤(PostPhysics)라 이번 프레임의 플레이어 위치 기준
	if (AActor* Owner = GetOwner())
		SetWorldLocation(Owner->GetActorLocation() + CurrentOffset);

	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

void UCSpringArmComponent::SetFocusActor(AActor* InFocusActor)
{
	FocusActor = InFocusActor;
}

FVector UCSpringArmComponent::GetDesiredOffset() const
{
	const AActor* Focus = FocusActor.Get();
	const AActor* Owner = GetOwner();
	if (!Focus || !Owner) return FVector::ZeroVector;

	// 대상이 죽으면 플레이어 중심으로
	const ACUnit* FocusUnit = Cast<ACUnit>(Focus);
	if (FocusUnit && FocusUnit->IsDead()) return FVector::ZeroVector;

	FVector ToFocus = Focus->GetActorLocation() - Owner->GetActorLocation();
	ToFocus.Z = 0.0f;

	return (ToFocus * FocusRatio).GetClampedToMaxSize(MaxFocusOffset);
}