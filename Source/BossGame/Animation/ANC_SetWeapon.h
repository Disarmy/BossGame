#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "GameplayTagContainer.h"
#include "ANC_SetWeapon.generated.h"

UCLASS(meta = (DisplayName = "Set Weapon"))
class BOSSGAME_API UANC_SetWeapon : public UAnimNotify
{
	GENERATED_BODY()

public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override;

protected:
	UPROPERTY(EditAnywhere, Category = "Weapon", meta = (Categories = "State.Weapon"))
	FGameplayTag WeaponState;
};