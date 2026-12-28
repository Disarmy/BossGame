#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CheatManager.h"
#include "CCheatManager.generated.h"

class ACBoss;

UCLASS()
class BOSSGAME_API UCCheatManager : public UCheatManager
{
	GENERATED_BODY()
	
public:
	// 최대 HP 비율로 설정
	UFUNCTION(Exec)
	void BossHP(float Ratio);

	// 최대 무력화 게이지 비율로 설정
	UFUNCTION(Exec)
	void BossGroggyGauge(float Ratio);

	// 대응 성공 처리
	UFUNCTION(Exec)
	void BossResponse();

	// 클래스 이름에 Name이 들어간 패턴을 쿨타임 무시하고 실행
	UFUNCTION(Exec)
	void BossPattern(const FString& Name);

	// 무기 상태 변경
	UFUNCTION(Exec)
	void BossWeapon(const FString& Name);

private:
	ACBoss* FindBoss() const;
};
