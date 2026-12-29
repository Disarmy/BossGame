#include "CPlayer.h"
#include "CBoss.h"
#include "CStencilComponent.h"
#include "CSpringArmComponent.h"
#include "GAS/CGameplayAbility.h"
#include "GAS/CGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "MotionWarpingComponent.h"
#include "EngineUtils.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/CameraComponent.h"

ACPlayer::ACPlayer()
{
	SpringArm = CreateDefaultSubobject<UCSpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(RootComponent);
	SpringArm->SetUsingAbsoluteRotation(true);
	SpringArm->SetRelativeRotation(FRotator(-45.0f, 0.0f, 0.0f));
	SpringArm->TargetArmLength = 1800.0f;
	SpringArm->bDoCollisionTest = false;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
	Camera->bUsePawnControlRotation = false;

	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 720.0f, 0.0f);

	MotionWarping = CreateDefaultSubobject<UMotionWarpingComponent>(TEXT("MotionWarping"));

	StencilComponent->SetStencil(EStencilType::Player);
}

void ACPlayer::BeginPlay()
{
	Super::BeginPlay();

	// 보스맵이면 화면 중심을 보스 쪽으로
	for (TActorIterator<ACBoss> It(GetWorld()); It; ++It)
	{
		SpringArm->SetFocusActor(*It);
		break;
	}
}

void ACPlayer::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);   // 여기서 ASC 초기화, 기본 Ability 부여 CUnit

	if (bSkillsGiven) return; // 한번만
	bSkillsGiven = true;

	for (const TPair<FGameplayTag, TSubclassOf<UCGameplayAbility>>& Pair : DefaultSkills)
		EquipSkill(Pair.Key, Pair.Value);
}

void ACPlayer::EquipSkill(FGameplayTag SlotTag, TSubclassOf<UCGameplayAbility> SkillClass)
{
	if (!AbilitySystemComponent || !SlotTag.IsValid()) return;

	// 슬롯에 있던 스킬 찾기
	FGameplayAbilitySpecHandle OldHandle;
	for (const FGameplayAbilitySpec& Spec : AbilitySystemComponent->GetActivatableAbilities()) {
		if (Spec.GetDynamicSpecSourceTags().HasTagExact(SlotTag)) {
			OldHandle = Spec.Handle;
			break;
		}
	}

	// 순회가 끝난 뒤 해제
	if (OldHandle.IsValid())
		AbilitySystemComponent->ClearAbility(OldHandle);

	if (!SkillClass) return;

	FGameplayAbilitySpec NewSpec(SkillClass, 1, INDEX_NONE, this);
	NewSpec.GetDynamicSpecSourceTags().AddTag(SlotTag);
	AbilitySystemComponent->GiveAbility(NewSpec);
}

bool ACPlayer::IsGuarding(const AActor* Attacker) const
{
	if (!Attacker || !AbilitySystemComponent->HasMatchingGameplayTag(CTags::State_Guard)) return false;

	FVector ToAttacker = Attacker->GetActorLocation() - GetActorLocation();
	ToAttacker.Z = 0.0f;
	if (!ToAttacker.Normalize()) return true;

	const float CosHalf = FMath::Cos(FMath::DegreesToRadians(GuardAngle * 0.5f));
	return FVector::DotProduct(GetActorForwardVector(), ToAttacker) >= CosHalf;
}
