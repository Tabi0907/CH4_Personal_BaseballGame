// Fill out your copyright notice in the Description page of Project Settings.


#include "BaseballGamePlayerController.h"
#include "BaseballGamemode.h"
#include "BaseballGamePlayerState.h"
#include "Engine/Engine.h"

bool ABaseballGamePlayerController::ServerSubmitAnswer_Validate(const FString& InputString)
{
    // 빈 값 검사 보류 방어벽
    return !InputString.IsEmpty();
}

void ABaseballGamePlayerController::ServerSubmitAnswer_Implementation(const FString& InputString)
{
    // 1. 서버에만 독점 권한이 있는 권위형(Auth) 게임모드 안전하게 가져오기
    ABaseballGamemode* GameMode = Cast<ABaseballGamemode>(GetWorld()->GetAuthGameMode());
    if (!GameMode) return;

    // 2. 게임모드의 통합 총괄 매니저 함수에게 턴 판정, 데이터 변경 권한을 전적으로 위임함
    // "나(this)라는 플레이어가 이 글자(InputString)를 적어 보냈으니 룰에 맞춰 처리해 줘!"
    GameMode->ProcessPlayerGuess(this, InputString);
}

void ABaseballGamePlayerController::ClientShowNotification_Implementation(const FString& Message)
{
    // C++ 마이크를 통해 델리게이트를 수신 대기 중인 UI 블루프린트 위젯들에게 전달
    OnNotificationReceived.Broadcast(Message);
}

void ABaseballGamePlayerController::Submit(const FString& InputString)
{
    // 로컬 위젯 인풋 컴포넌트에서 들어온 데이터를 안전하게 서버 RPC 통로 속으로 토스
    ServerSubmitAnswer(InputString);
}

void ABaseballGamePlayerController::ClientOnGameWon_Implementation()
{
    // 로컬 화면(블루프린트)에 승리 무전 송신!
    OnGameWon.Broadcast();
}

void ABaseballGamePlayerController::ClientOnGameReset_Implementation()
{
    // 로컬 화면(블루프린트)에 리셋 무전 송신!
    OnGameReset.Broadcast();
}