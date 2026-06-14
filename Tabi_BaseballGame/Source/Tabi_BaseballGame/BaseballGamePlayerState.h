// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "BaseballGamePlayerState.generated.h"

UCLASS()
class TABI_BASEBALLGAME_API ABaseballGamePlayerState : public APlayerState
{
    GENERATED_BODY()

public:
    ABaseballGamePlayerState();

    // UI에서 현재/최대 시도 횟수를 보기 위한 Getter 함수
    UFUNCTION(BlueprintCallable, Category = "EscapeGame")
    int32 GetCurrentTry() const { return CurrentTry; }

    UFUNCTION(BlueprintCallable, Category = "EscapeGame")
    int32 GetMaxTry() const { return MaxTry; }

    // 시도 횟수 1 증가
    void IncrementTryCount();

    // 기회를 모두 소모했는지 확인
    bool IsOutOfOpportunities() const;

    // 게임 재시작 시 데이터 초기화
    void ResetPlayerStats();

private:
    // 플레이어별 시도 횟수 및 최대 기회 수치
    int32 CurrentTry;
    int32 MaxTry;
};
