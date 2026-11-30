#include "CBoss.h"
#include "CTypes.h"
#include "CStencilComponent.h"
#include "GAS/CAttributeSet.h"
#include "GAS/CGameplayTags.h"
#include "AIController.h"
#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StateTreeAIComponent.h"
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

	if (AAIController* AIController = Cast<AAIController>(GetController()))
		if (UStateTreeAIComponent* StateTree = AIController->FindComponentByClass<UStateTreeAIComponent>())
			StateTree->SendStateTreeEvent(CTags::Event_Boss_NextPhase);
}

void ACBoss::SetWeaponState(const FGameplayTag& NewState)
{
	if (WeaponState.IsValid())
		AbilitySystemComponent->SetLooseGameplayTagCount(WeaponState, 0);

	WeaponState = NewState;
	AbilitySystemComponent->SetLooseGameplayTagCount(WeaponState, 1);
}

void ACBoss::BeginPlay()
{
	Super::BeginPlay();

	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UCAttributeSet::GetHPAttribute())
		.AddUObject(this, &ACBoss::OnHPChanged);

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
