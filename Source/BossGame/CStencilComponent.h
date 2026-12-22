#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CTypes.h"
#include "CStencilComponent.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class BOSSGAME_API UCStencilComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UCStencilComponent();

protected:
	virtual void BeginPlay() override;

public:
	void SetStencil(EStencilType Type);

	void Refresh() { SetStencil(StencilType); }

public:
	static inline const FName KeepOwnStencilTag = TEXT("KeepOwnStencil");

private:
	UPROPERTY(EditAnywhere, Category = "Stencil")
	EStencilType StencilType = EStencilType::None;
};
