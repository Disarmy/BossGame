#include "CUnit.h"
#include "CStencilComponent.h"
#include "CWeapon.h"
#include "GAS/CAttributeSet.h"
#include "GAS/CGameplayTags.h"
#include "GAS/CGameplayAbility.h"
#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

ACUnit::ACUnit()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	StencilComponent = CreateDefaultSubobject<UCStencilComponent>(TEXT("StencilComponent"));
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AttributeSet = CreateDefaultSubobject<UCAttributeSet>(TEXT("AttributeSet"));
}

UAbilitySystemComponent* ACUnit::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void ACUnit::Die(AActor* Killer)
{
	// 이미 사망
	if (IsDead()) return;

	AbilitySystemComponent->AddLooseGameplayTag(CTags::State_Dead);
	AbilitySystemComponent->CancelAllAbilities();

	if (AController* UnitController = GetController())
		UnitController->StopMovement();

	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision); 

	if (DeathMontage)
		PlayAnimMontage(DeathMontage);

	ReceiveDie(Killer);
}

void ACUnit::ApplyKnockback(const FVector& Origin, float Distance, float Duration)
{
	if (Duration <= 0.0f) return;

	FVector Direction = GetActorLocation() - Origin;
	Direction.Z = 0.0f;

	// 공격자와 같은 위치면 뒤로
	if (!Direction.Normalize())
		Direction = -GetActorForwardVector();

	// 연달아 맞으면 새 넉백으로 덮어씀
	KnockbackVelocity = Direction * (Distance / Duration);
	KnockbackTimeLeft = Duration;
	SetActorTickEnabled(true);
}

float ACUnit::GetMinHP() const
{
	return 0.0f;
}

void ACUnit::BeginPlay()
{
	Super::BeginPlay();
	
	if (WeaponClass) {
		EquipWeapon(WeaponClass);
	}
}

void ACUnit::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	InitAbilitySystem();
}

void ACUnit::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (KnockbackTimeLeft <= 0.0f) {
		SetActorTickEnabled(false);
		return;
	}

	const float Step = FMath::Min(DeltaSeconds, KnockbackTimeLeft);
	KnockbackTimeLeft -= Step;
	AddActorWorldOffset(KnockbackVelocity * Step, true);
}

void ACUnit::EquipWeapon(TSubclassOf<ACWeapon> EquipWeaponClass)
{
	if (EquipWeaponClass == nullptr) return;

	DropWeapon(); // 이전 무기 정리

	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.Instigator = this;

	Weapon = GetWorld()->SpawnActor<ACWeapon>(EquipWeaponClass, GetActorTransform(), Params);
	if (!IsValid(Weapon)) return;

	Weapon->AttachWeapon(this);

	StencilComponent->Refresh();
}

void ACUnit::DropWeapon()
{
	if (IsValid(Weapon))
		Weapon->Destroy();

	Weapon = nullptr;
}

bool ACUnit::IsDead() const
{
	return AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(CTags::State_Dead);
}

void ACUnit::InitAbilitySystem()
{
	AbilitySystemComponent->InitAbilityActorInfo(this, this);

	if (bDefaultGiven) return;
	bDefaultGiven = true;

	for (const TSubclassOf<UGameplayAbility>& AbilityClass : DefaultAbilities)
	{
		if (!AbilityClass) continue;

		FGameplayAbilitySpec Spec(AbilityClass, 1, INDEX_NONE, this);

		// 입력 매칭은 Spec 태그로
		const UCGameplayAbility* CDO = Cast<UCGameplayAbility>(AbilityClass->GetDefaultObject());
		if (CDO && CDO->GetInputTag().IsValid())
			Spec.GetDynamicSpecSourceTags().AddTag(CDO->GetInputTag());

		AbilitySystemComponent->GiveAbility(Spec);
	}

	FGameplayEffectContextHandle Context = AbilitySystemComponent->MakeEffectContext();
	Context.AddSourceObject(this);

	for (const TSubclassOf<UGameplayEffect>& EffectClass : DefaultEffects)
	{
		if (EffectClass == nullptr)
			continue;

		FGameplayEffectSpecHandle Spec = AbilitySystemComponent->MakeOutgoingSpec(EffectClass, 1.0f, Context);
		if (Spec.IsValid())
			AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
	}
}


