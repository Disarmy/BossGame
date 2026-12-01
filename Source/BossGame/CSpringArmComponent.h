#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SpringArmComponent.h"
#include "CSpringArmComponent.generated.h"

UCLASS()
class BOSSGAME_API UCSpringArmComponent : public USpringArmComponent
{
	GENERATED_BODY()
	
public:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void SetFocusActor(AActor* InFocusActor);

private:
	FVector GetDesiredOffset() const;

protected:
	// 플레이어에서 대상까지 거리 중 화면 중심을 옮길 비율
	UPROPERTY(EditAnywhere, Category = "Focus", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FocusRatio = 0.6f;

	// 대상이 멀어도 플레이어가 화면 밖으로 나가지 않게
	UPROPERTY(EditAnywhere, Category = "Focus")
	float MaxFocusOffset = 600.0f;

	UPROPERTY(EditAnywhere, Category = "Focus")
	float FocusInterpSpeed = 4.0f;

private:
	TWeakObjectPtr<AActor> FocusActor;
	FVector CurrentOffset = FVector::ZeroVector;
};
