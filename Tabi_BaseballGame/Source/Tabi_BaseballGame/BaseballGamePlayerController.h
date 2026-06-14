// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "BaseballGamePlayerController.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNotificationDelegate, const FString&, Message);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FGameWonDelegate);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FGameResetDelegate);

UCLASS()
class TABI_BASEBALLGAME_API ABaseballGamePlayerController : public APlayerController
{
    GENERATED_BODY()

public:

    UPROPERTY(BlueprintAssignable, Category = "BaseballGame")
    FGameWonDelegate OnGameWon;

    UFUNCTION(Client, Reliable)
    void ClientOnGameWon();

    // 2. 블루프린트에서 가로챌 리셋 이벤트 디스패처
    UPROPERTY(BlueprintAssignable, Category = "BaseballGame")
    FGameResetDelegate OnGameReset;

    // 3. 서버가 클라이언트를 깨울 리셋 RPC
    UFUNCTION(Client, Reliable)
    void ClientOnGameReset();

    UPROPERTY(BlueprintAssignable, Category = "BaseballGame")
    FNotificationDelegate OnNotificationReceived;

    // 클라이언트 UI에서 엔터를 치면 실행되는 메인 입력 제출 창구
    UFUNCTION(BlueprintCallable, Category = "BaseballGame")
    void Submit(const FString& InputString);

    // 서버로 데이터를 안전하게 전달할 RPC 함수
    UFUNCTION(Server, Reliable, WithValidation)
    void ServerSubmitAnswer(const FString& InputString);

    // 알림 메시지를 화면 위젯으로 라우팅하는 Client RPC
    UFUNCTION(Client, Reliable)
    void ClientShowNotification(const FString& Message);
};