#include "CBoss.h"
#include "CTypes.h"
#include "CAoE.h"
#include "CStencilComponent.h"
#include "GAS/CAttributeSet.h"
#include "GAS/CGameplayTags.h"
#include "AIController.h"
#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StateTreeAIComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

ACBoss::ACBoss()
{
	StencilComponent->SetStencil(EStencilType::Boss);

	// 위치 고정
	GetCharacterMovement()->MaxWalkSpeed = 0.0f;

	// AI 포커스 방향으로 RotationRate만큼 회전
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->bUseControllerDesiredRotation = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 120.0f, 0.0f);

	// 커서 트레이스가 보스 몸을 통과해 바닥에 찍히도록
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Cursor, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Cursor, ECR_Ignore);

	// 플레이어 클릭 이동 경로가 보스를 돌아가게 함
	GetCapsuleComponent()->SetCanEverAffectNavigation(true);
	GetCapsuleComponent()->bDynamicObstacle = true;

	// 무기 부여
	RightWeapon = CreateWeaponComponent(TEXT("RightWeapon"), TEXT("RightWeaponSocket"));
	LeftWeapon = CreateWeaponComponent(TEXT("LeftWeapon"), TEXT("LeftWeaponSocket"));
}

void ACBoss::ApplyKnockback(const FVector& Origin, float Distance, float Duration)
{
	// 넉백 없음
}

float ACBoss::GetMinHP() const
{	
	// 전환이 끝날 때까지 문턱에서 멈춤
	if (Phase != 1) return 0.0f;

	return AbilitySystemComponent->GetNumericAttribute(UCAttributeSet::GetMaxHPAttribute()) * PhaseHPRatio;
}

void ACBoss::FinishPhaseChange()
{
	if (!bPhaseChanging) return;

	bPhaseChanging = false;
	Phase = 2;

	// 전환 중에 다 깎였으면 그로기 대신 다시 채움
	if (AbilitySystemComponent->GetNumericAttribute(UCAttributeSet::GetGroggyGaugeAttribute()) <= 0.0f)
		ResetGroggyGauge();

	if (AAIController* AIController = Cast<AAIController>(GetController()))
		if (UStateTreeAIComponent* StateTree = AIController->FindComponentByClass<UStateTreeAIComponent>())
			StateTree->SendStateTreeEvent(CTags::Event_Boss_NextPhase);
}

void ACBoss::ResetGroggyGauge()
{
	AbilitySystemComponent->SetNumericAttributeBase(UCAttributeSet::GetGroggyGaugeAttribute(),
		AbilitySystemComponent->GetNumericAttribute(UCAttributeSet::GetMaxGroggyGaugeAttribute()));
}

void ACBoss::OnResponseSuccess()
{
	if (bPhaseChanging || IsDead()) return;
	if (AbilitySystemComponent->HasMatchingGameplayTag(CTags::State_Groggy)) return;

	const float MaxGauge = AbilitySystemComponent->GetNumericAttribute(UCAttributeSet::GetMaxGroggyGaugeAttribute());
	const float Gauge = AbilitySystemComponent->GetNumericAttribute(UCAttributeSet::GetGroggyGaugeAttribute());
	const float NewGauge = FMath::Max(Gauge - MaxGauge * ResponseGroggyRatio, 0.0f);

	// 0이 되면 OnGroggyGaugeChanged가 긴 그로기를 실행
	AbilitySystemComponent->SetNumericAttributeBase(UCAttributeSet::GetGroggyGaugeAttribute(), NewGauge);
	if (NewGauge <= 0.0f) return;

	if (!ShortGroggyAbility || !AbilitySystemComponent->TryActivateAbilityByClass(ShortGroggyAbility))
		UE_LOG(LogTemp, Warning, TEXT("%s: short groggy ability failed"), *GetName());
}

void ACBoss::SetWeaponState(const FGameplayTag& NewState)
{
	if (WeaponState.IsValid())
		AbilitySystemComponent->SetLooseGameplayTagCount(WeaponState, 0);

	WeaponState = NewState;
	AbilitySystemComponent->SetLooseGameplayTagCount(WeaponState, 1);

	ApplyWeaponMeshes();
}

void ACBoss::AddPersistentAoE(ACAoE* AoE)
{
	// 시간이 다 돼서 사라진 장판은 정리
	PersistentAoEs.RemoveAll([](const TWeakObjectPtr<ACAoE>& Ptr) { return !Ptr.IsValid(); });
	PersistentAoEs.Add(AoE);
}

void ACBoss::RemoveAllPersistentAoE()
{
	for (const TWeakObjectPtr<ACAoE>& AoE : PersistentAoEs) {
		if (AoE.IsValid())
			AoE->Deactivate();
	}
	PersistentAoEs.Empty();
}

void ACBoss::BeginPlay()
{
	Super::BeginPlay();

	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UCAttributeSet::GetHPAttribute())
		.AddUObject(this, &ACBoss::OnHPChanged);

	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UCAttributeSet::GetGroggyGaugeAttribute())
		.AddUObject(this, &ACBoss::OnGroggyGaugeChanged);

	SetWeaponState(CTags::State_Weapon_Bare);
}

void ACBoss::OnHPChanged(const FOnAttributeChangeData& Data)
{
	if (Phase != 1 || bPhaseChanging || IsDead()) return;
	if (Data.NewValue > GetMinHP()) return;

	bPhaseChanging = true;

	if (!PhaseChangeAbility || !AbilitySystemComponent->TryActivateAbilityByClass(PhaseChangeAbility)) {
		UE_LOG(LogTemp, Warning, TEXT("%s: phase change ability failed, skipping to next phase"), *GetName());
		FinishPhaseChange();
	}
}

void ACBoss::OnGroggyGaugeChanged(const FOnAttributeChangeData& Data)
{
	// 0이 되는 순간에만
	if (Data.NewValue > 0.0f || Data.OldValue <= 0.0f) return;
	if (bPhaseChanging || IsDead()) return;

	if (!LongGroggyAbility || !AbilitySystemComponent->TryActivateAbilityByClass(LongGroggyAbility)) {
		UE_LOG(LogTemp, Warning, TEXT("%s: long groggy ability failed, resetting gauge"), *GetName());
		ResetGroggyGauge();
	}
}

void ACBoss::ApplyWeaponMeshes()
{
	const FCBossWeaponMeshes* Meshes = WeaponMeshes.Find(WeaponState);
	UStaticMesh* Right = Meshes ? Meshes->RightHand.Get() : nullptr;
	UStaticMesh* Left = Meshes ? Meshes->LeftHand.Get() : nullptr;

	RightWeapon->SetStaticMesh(Right);
	RightWeapon->SetVisibility(Right != nullptr);
	LeftWeapon->SetStaticMesh(Left);
	LeftWeapon->SetVisibility(Left != nullptr);
}

UStaticMeshComponent* ACBoss::CreateWeaponComponent(FName Name, FName Socket)
{
	UStaticMeshComponent* WeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	WeaponMesh->SetupAttachment(GetMesh(), Socket);
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponMesh->SetCanEverAffectNavigation(false);

	// 보스는 실루엣이지만 망치는 색 유지
	WeaponMesh->ComponentTags.Add(UCStencilComponent::KeepOwnStencilTag);
	WeaponMesh->SetRenderCustomDepth(true);
	WeaponMesh->SetCustomDepthStencilValue(static_cast<uint8>(EStencilType::KeepColor));

	return WeaponMesh;
}
