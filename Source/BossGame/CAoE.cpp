#include "CAoE.h"
#include "BossGame.h"
#include "CStencilComponent.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "DrawDebugHelpers.h"

ACAoE::ACAoE()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->SetCastShadow(false);

	StencilComponent = CreateDefaultSubobject<UCStencilComponent>(TEXT("StencilComponent"));
	StencilComponent->SetStencil(EStencilType::KeepColor);
}

void ACAoE::Activate(const FCHitArea& InArea, float Duration, float Interval, const FGameplayEffectSpecHandle& InDamageSpec)
{
	ApplyArea(InArea);
	StartHits(Duration, Interval, InDamageSpec);
}

void ACAoE::Persist(float Duration, float Interval, const FGameplayEffectSpecHandle& InDamageSpec)
{
	// 차오름과 따라가기를 끝내고 다 찬 채로 흐리게 남음
	FillElapsed = FillDuration;
	if (MaterialInstance) {
		MaterialInstance->SetScalarParameterValue(TEXT("Progress"), 1.0f);
		MaterialInstance->SetScalarParameterValue(TEXT("Intensity"), PersistIntensity);
	}

	StartHits(Duration, Interval, InDamageSpec);
}

void ACAoE::Hit()
{
	// 칠 때마다 깜빡임
	if (FlashTime > 0.0f) {
		FlashRemaining = FlashTime;
		if (MaterialInstance)
			MaterialInstance->SetScalarParameterValue(TEXT("Flash"), 1.0f);
		SetActorTickEnabled(true);
	}

	AActor* Source = GetInstigator();
	UAbilitySystemComponent* SourceASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Source);
	if (!SourceASC || !DamageSpec.IsValid()) return;

	const FVector Center = GetActorLocation();

	TArray<AActor*> Targets;
	Area.GetTargets(GetWorld(), Center, GetActorForwardVector(), Source, Targets);

	for (AActor* Target : Targets) {
		if (UAbilitySystemComponent* TargetASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Target))
			SourceASC->ApplyGameplayEffectSpecToTarget(*DamageSpec.Data.Get(), TargetASC);
	}

#if ENABLE_DRAW_DEBUG
	if (CDebug::bDrawHit) {
		const FColor Color = Targets.IsEmpty() ? FColor::Green : FColor::Red;
		DrawDebugCircle(GetWorld(), Center, Area.Radius, 32, Color, false, 0.3f, 0, 2.0f, FVector::ForwardVector, FVector::RightVector, false);
	}
#endif
}

void ACAoE::ApplyArea(const FCHitArea& InArea)
{
	Area = InArea;

	const float Scale = Area.Radius / MeshRadius;
	Mesh->SetWorldScale3D(FVector(Scale, Scale, 1.0f));

	if (MaterialInstance) {
		MaterialInstance->SetScalarParameterValue(TEXT("InnerRatio"), Area.Radius > 0.0f ? Area.InnerRadius / Area.Radius : 0.0f);
		MaterialInstance->SetScalarParameterValue(TEXT("Angle"), Area.Angle);
	}
}

void ACAoE::StartHits(float Duration, float Interval, const FGameplayEffectSpecHandle& InDamageSpec)
{
	DamageSpec = InDamageSpec;

	Hit();

	FTimerManager& Timers = GetWorldTimerManager();
	Timers.SetTimer(HitTimer, this, &ACAoE::Hit, Interval, true);
	Timers.SetTimer(EndTimer, this, &ACAoE::Deactivate, Duration, false);
}

bool ACAoE::UpdateFill(float DeltaSeconds)
{
	// 다 차면 타격 노티파이까지 가득 찬 채로 대기
	if (FillElapsed >= FillDuration) return false;

	FillElapsed += DeltaSeconds;

	if (FollowTarget.IsValid() && FillElapsed <= FollowDuration) {
		if (bAim) {
			FVector ToTarget = FollowTarget->GetActorLocation() - GetActorLocation();
			ToTarget.Z = 0.0f;
			if (!ToTarget.IsNearlyZero())
				SetActorRotation(FRotator(0.0f, ToTarget.Rotation().Yaw + AimYawOffset, 0.0f));
		}
		else {
			FVector Location = FollowTarget->GetActorLocation();
			Location.Z = GetActorLocation().Z;
			SetActorLocation(Location);
		}
	}

	const float Progress = FMath::Clamp(FillElapsed / FillDuration, 0.0f, 1.0f);

	if (MaterialInstance)
		MaterialInstance->SetScalarParameterValue(TEXT("Progress"), Progress);

	return Progress < 1.0f;
}

bool ACAoE::UpdateFlash(float DeltaSeconds)
{
	if (FlashRemaining <= 0.0f) return false;

	FlashRemaining = FMath::Max(FlashRemaining - DeltaSeconds, 0.0f);

	if (MaterialInstance)
		MaterialInstance->SetScalarParameterValue(TEXT("Flash"), FlashRemaining / FlashTime);

	return FlashRemaining > 0.0f;
}

void ACAoE::Telegraph(const FCHitArea& InArea, float InFillDuration, const FGameplayTag& ResponseTag)
{
	ApplyArea(InArea);

	if (MaterialInstance) {
		const FLinearColor* Color = ResponseColors.Find(ResponseTag);
		MaterialInstance->SetVectorParameterValue(TEXT("Color"), Color ? *Color : DefaultColor);
		MaterialInstance->SetScalarParameterValue(TEXT("Progress"), 0.0f);
	}

	FillDuration = FMath::Max(InFillDuration, KINDA_SMALL_NUMBER);
	FillElapsed = 0.0f;
	SetActorTickEnabled(true);
}

void ACAoE::FinishTelegraph()
{
	SetActorTickEnabled(false);
	if (MaterialInstance)
		MaterialInstance->SetScalarParameterValue(TEXT("Progress"), 1.0f);

	if (HitLingerTime > 0.0f)
		GetWorldTimerManager().SetTimer(EndTimer, this, &ACAoE::Deactivate, HitLingerTime, false);
	else
		Deactivate();
}

void ACAoE::Deactivate()
{
	GetWorldTimerManager().ClearAllTimersForObject(this);
	Destroy();
}

void ACAoE::Follow(AActor* InTarget, float InDuration)
{
	FollowTarget = InTarget;
	FollowDuration = InDuration;
	bAim = false;
}

void ACAoE::Aim(AActor* InTarget, float InDuration, float InYawOffset)
{
	FollowTarget = InTarget;
	FollowDuration = InDuration;
	AimYawOffset = InYawOffset;
	bAim = true;
}

void ACAoE::BeginPlay()
{
	Super::BeginPlay();

	MaterialInstance = Mesh->CreateDynamicMaterialInstance(0);
}

void ACAoE::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const bool bFilling = UpdateFill(DeltaSeconds);
	const bool bFlashing = UpdateFlash(DeltaSeconds);

	if (!bFilling && !bFlashing)
		SetActorTickEnabled(false);
}
