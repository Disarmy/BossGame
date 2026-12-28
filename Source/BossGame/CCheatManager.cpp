#include "CCheatManager.h"
#include "CBoss.h"
#include "GAS/CAttributeSet.h"
#include "GAS/CGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "EngineUtils.h"

void UCCheatManager::BossHP(float Ratio)
{
	ACBoss* Boss = FindBoss();
	if (!Boss) return;

	// 0으로 만들어도 사망 처리는 데미지 경로에만 있어서 죽지 않음
	UAbilitySystemComponent* ASC = Boss->GetAbilitySystemComponent();
	const float MaxHP = ASC->GetNumericAttribute(UCAttributeSet::GetMaxHPAttribute());
	ASC->SetNumericAttributeBase(UCAttributeSet::GetHPAttribute(), MaxHP * FMath::Clamp(Ratio, 0.0f, 1.0f));
}

void UCCheatManager::BossGroggyGauge(float Ratio)
{
	ACBoss* Boss = FindBoss();
	if (!Boss) return;

	UAbilitySystemComponent* ASC = Boss->GetAbilitySystemComponent();
	const float MaxGauge = ASC->GetNumericAttribute(UCAttributeSet::GetMaxGroggyGaugeAttribute());
	ASC->SetNumericAttributeBase(UCAttributeSet::GetGroggyGaugeAttribute(), MaxGauge * FMath::Clamp(Ratio, 0.0f, 1.0f));
}

void UCCheatManager::BossResponse()
{
	if (ACBoss* Boss = FindBoss())
		Boss->OnResponseSuccess();
}

void UCCheatManager::BossPattern(const FString& Name)
{
	ACBoss* Boss = FindBoss();
	if (!Boss) return;

	UAbilitySystemComponent* ASC = Boss->GetAbilitySystemComponent();

	FGameplayAbilitySpecHandle Found;
	const FGameplayTagContainer* CooldownTags = nullptr;
	for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
	{
		if (!Spec.Ability || !Spec.Ability->GetAssetTags().HasTagExact(CTags::Ability_Boss_Pattern)) continue;
		if (!Spec.Ability->GetClass()->GetName().Contains(Name)) continue;

		Found = Spec.Handle;
		CooldownTags = Spec.Ability->GetCooldownTags();
		break;
	}

	if (!Found.IsValid()) {
		UE_LOG(LogTemp, Warning, TEXT("BossPattern: no pattern matching %s"), *Name);
		return;
	}

	// 진행 중인 패턴과 쿨타임을 지우고 실행
	FGameplayTagContainer PatternTags(CTags::Ability_Boss_Pattern);
	ASC->CancelAbilities(&PatternTags);
	if (CooldownTags && !CooldownTags->IsEmpty())
		ASC->RemoveActiveEffectsWithGrantedTags(*CooldownTags);

	ASC->TryActivateAbility(Found);
}

void UCCheatManager::BossWeapon(const FString& Name)
{
	ACBoss* Boss = FindBoss();
	if (!Boss) return;

	const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(*FString::Printf(TEXT("State.Weapon.%s"), *Name), false);
	if (!Tag.IsValid()) {
		UE_LOG(LogTemp, Warning, TEXT("BossWeapon: no tag State.Weapon.%s"), *Name);
		return;
	}

	Boss->SetWeaponState(Tag);
}

ACBoss* UCCheatManager::FindBoss() const
{
	for (TActorIterator<ACBoss> It(GetWorld()); It; ++It)
		return *It;

	UE_LOG(LogTemp, Warning, TEXT("Cheat: no boss in world"));
	return nullptr;
}