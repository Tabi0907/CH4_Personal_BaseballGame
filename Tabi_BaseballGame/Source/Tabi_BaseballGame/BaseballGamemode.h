// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "BaseballGamemode.generated.h"

class ABaseballGamePlayerController;
class ABaseballGamePlayerState;

UCLASS()
class TABI_BASEBALLGAME_API ABaseballGamemode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ABaseballGamemode();

    virtual void BeginPlay() override;

    // 랜덤 정답 생성
    void GenerateRandomNumbers();

    // 입력값 규칙 검사
    bool ValidateInput(const FString& Input);

    // 스트라이크 / 볼 판정 계산기
    FString CheckAnswer(const FString& Input);

    // 승리 및 무승부 처리
    void HandleWin(ABaseballGamePlayerState* WinnerState);
    void HandleDraw();

    // 게임 초기화
    void ResetGame();

    // 턴제 총괄 핵심 지휘 함수 (플레이어 컨트롤러가 호출함)
    void ProcessPlayerGuess(ABaseballGamePlayerController* RequestingPC, const FString& Guess);

    // 턴제 타이머 제어 함수들
    void StartTurnTimer();
    void OnTurnTimeout();
    void AdvanceTurn();

    UFUNCTION(NetMulticast, Reliable)
    void MulticastAnnounceResult(const FString& Message);

protected:
    // 정답 숫자가 저장되는 배열
    TArray<int32> SecretNumbers;

    // [도전과제] 에디터 디테일 패널에서 수정 가능한 제한 시간 (기본값 30초)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TurnSettings")
    float TurnLimitTime = 30.0f;

    // 타이머 핸들러 및 현재 차례 유저 인덱스
    FTimerHandle TurnTimerHandle;
    FTimerHandle ResetTimerHandle;
    int32 CurrentPlayerIndex = 0;

private:
    // 📢 [리팩토링] 모든 유저에게 시스템 메시지를 전송하는 헬퍼 함수
    void BroadcastNotification(const FString& Message);

    // 👥 [리팩토링] 아직 탈출 기회가 남아있는 플레이어가 있는지 확인하는 헬퍼 함수
    bool HasLivingPlayers() const;
};