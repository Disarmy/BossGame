#include "Animation/ANC_SetWeapon.h"
#include "CBoss.h"
#include "Components/SkeletalMeshComponent.h"

void UANC_SetWeapon::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	// 에디터 미리보기에서는 보스가 아니라 무시됨
	if (ACBoss* Boss = MeshComp ? Cast<ACBoss>(MeshComp->GetOwner()) : nullptr)
		Boss->SetWeaponState(WeaponState);
}

FString UANC_SetWeapon::GetNotifyName_Implementation() const
{
	return WeaponState.IsValid() ? FString::Printf(TEXT("SetWeapon %s"), *WeaponState.GetTagName().ToString()) : TEXT("SetWeapon");
}