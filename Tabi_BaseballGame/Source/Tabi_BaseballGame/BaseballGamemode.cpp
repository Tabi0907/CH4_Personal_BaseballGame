// Fill out your copyright notice in the Description page of Project Settings.


#include "BaseballGamemode.h"
#include "BaseballGamePlayerController.h"
#include "BaseballGamePlayerState.h"
#include "Math/UnrealMathUtility.h" 
#include "GameFramework/GameStateBase.h"

ABaseballGamemode::ABaseballGamemode()
{
    PlayerControllerClass = ABaseballGamePlayerController::StaticClass();
    PlayerStateClass = ABaseballGamePlayerState::StaticClass();

    SecretNumbers.Empty();
}

void ABaseballGamemode::BeginPlay()
{
    Super::BeginPlay();

    GenerateRandomNumbers();
    CurrentPlayerIndex = 0;
    StartTurnTimer();
}

void ABaseballGamemode::GenerateRandomNumbers()
{
    SecretNumbers.Empty();

    TArray<int32> NumberPool;
    for (int32 i = 1; i <= 9; ++i)
    {
        NumberPool.Add(i);
    }

    for (int32 i = 0; i < 3; ++i)
    {
        if (NumberPool.Num() == 0) break;

        int32 RandomIndex = FMath::RandRange(0, NumberPool.Num() - 1);
        SecretNumbers.Add(NumberPool[RandomIndex]);
        NumberPool.RemoveAt(RandomIndex);
    }

    if (SecretNumbers.Num() == 3)
    {
        UE_LOG(LogTemp, Log, TEXT("[SYSTEM] 탈출 보안 코드가 생성되었습니다: %d %d %d"),
            SecretNumbers[0], SecretNumbers[1], SecretNumbers[2]);
    }
}

bool ABaseballGamemode::ValidateInput(const FString& Input)
{
    if (Input.Len() != 3) return false;

    TArray<TCHAR> CheckedDigits;
    for (int32 i = 0; i < 3; ++i)
    {
        TCHAR CurrentChar = Input[i];
        if (CurrentChar < '1' || CurrentChar > '9') return false;
        if (CheckedDigits.Contains(CurrentChar)) return false;
        CheckedDigits.Add(CurrentChar);
    }
    return true;
}

FString ABaseballGamemode::CheckAnswer(const FString& Input)
{
    int32 Strike = 0;
    int32 Ball = 0;

    for (int32 i = 0; i < 3; ++i)
    {
        int32 InputDigit = Input[i] - '0';
        if (SecretNumbers[i] == InputDigit) Strike++;
        else if (SecretNumbers.Contains(InputDigit)) Ball++;
    }

    if (Strike == 0 && Ball == 0) return TEXT("OUT");
    return FString::Printf(TEXT("%dS %dB"), Strike, Ball);
}


void ABaseballGamemode::ProcessPlayerGuess(ABaseballGamePlayerController* RequestingPC, const FString& Guess)
{
    if (!GameState || !RequestingPC) return;

    //  1. [턴 검사 방어벽] 현재 서버가 인정하는 진짜 턴의 주인인지 대조
    APlayerState* CurrentTurnPlayerState = GameState->PlayerArray[CurrentPlayerIndex];
    if (RequestingPC->PlayerState != CurrentTurnPlayerState)
    {
        RequestingPC->ClientShowNotification(TEXT("아직 당신의 차례가 아닙니다! 차례를 기다려주세요."));
        return;
    }

    //  2. [기회 검사] 기회를 다 쓴 유저인지 확인
    ABaseballGamePlayerState* PState = Cast<ABaseballGamePlayerState>(RequestingPC->PlayerState);
    if (!PState || PState->IsOutOfOpportunities())
    {
        RequestingPC->ClientShowNotification(TEXT("더 이상 기회가 없습니다! 탈출 실패..."));
        return;
    }

    //  3. [유효성 규칙 검사] 규칙 확인 (1인 타겟용이므로 유지)
    if (!ValidateInput(Guess))
    {
        RequestingPC->ClientShowNotification(TEXT("다시 입력하세요. (1~9 사이의 중복 없는 3자리 숫자)"));
        return;
    }

    //  4. [타이머 정지] 시한폭탄 해제 (※ 필수 과제 분리 시 이 줄만 주석 처리하면 됨!)
    GetWorldTimerManager().ClearTimer(TurnTimerHandle);

    //  5. 성적 데이터 반영
    PState->IncrementTryCount();
    UE_LOG(LogTemp, Log, TEXT("[%s] 시도 현황: [%d / %d]"), *PState->GetPlayerName(), PState->GetCurrentTry(), PState->GetMaxTry());

    //  6. 판정 결과 계산
    FString ResultStr = CheckAnswer(Guess);
    UE_LOG(LogTemp, Log, TEXT("[%s] 입력: %s -> 결과: %s"), *PState->GetPlayerName(), *Guess, *ResultStr);

    //  7. 멀티플레이어 전체 채팅창에 입력 결과 방송 (헬퍼 축약 완료)
    FString NotificationMsg = FString::Printf(TEXT("[%s] 제출: %s ➡️ 결과: %s [%d / %d]"),
        *PState->GetPlayerName(), *Guess, *ResultStr, PState->GetCurrentTry(), PState->GetMaxTry());

    BroadcastNotification(NotificationMsg);

    //  8. 승리 / 무승부 판정 및 턴 토스 관리
    if (ResultStr == TEXT("3S 0B"))
    {
        HandleWin(PState);
    }
    else
    {
        HandleDraw();

        // 아직 기회가 남아있는 플레이어가 있다면 다음 사람 차례로 토스
        if (HasLivingPlayers())
        {
            AdvanceTurn();
        }
    }
}

void ABaseballGamemode::StartTurnTimer()
{
    GetWorldTimerManager().ClearTimer(TurnTimerHandle);
    GetWorldTimerManager().SetTimer(TurnTimerHandle, this, &ABaseballGamemode::OnTurnTimeout, TurnLimitTime, false);
}

// 제한 시간 초과 시 작동할 패널티 함수
void ABaseballGamemode::OnTurnTimeout()
{
    if (!GameState || GameState->PlayerArray.Num() == 0) return;

    APlayerState* CurrentPS = GameState->PlayerArray[CurrentPlayerIndex];
    if (ABaseballGamePlayerState* BBState = Cast<ABaseballGamePlayerState>(CurrentPS))
    {
        BBState->IncrementTryCount();

        FString TimeoutMessage = FString::Printf(TEXT("시간 초과! [%s]님의 기회가 1회 소진되었습니다. [%d / %d]"),
            *BBState->GetPlayerName(), BBState->GetCurrentTry(), BBState->GetMaxTry());

        BroadcastNotification(TimeoutMessage); // 헬퍼 축약 
    }

    HandleDraw();

    if (HasLivingPlayers()) // 헬퍼 축약 
    {
        AdvanceTurn();
    }
}

// 실제로 차례를 바꾸고 다음 타이머를 작동시키는 함수
void ABaseballGamemode::AdvanceTurn()
{
    if (!GameState || GameState->PlayerArray.Num() == 0) return;

    CurrentPlayerIndex = (CurrentPlayerIndex + 1) % GameState->PlayerArray.Num();

    APlayerState* NextPS = GameState->PlayerArray[CurrentPlayerIndex];
    FString NextPlayerName = NextPS ? NextPS->GetPlayerName() : TEXT("알 수 없음");

    FString TurnMessage = FString::Printf(TEXT("[TURN] 다음 턴: [%s]님의 차례입니다. 코드를 입력하세요!"), *NextPlayerName);

    BroadcastNotification(TurnMessage); // 헬퍼 축약 
    StartTurnTimer();
}

void ABaseballGamemode::HandleWin(ABaseballGamePlayerState* WinnerState)
{
    if (!WinnerState) return;

    FString WinMessage = FString::Printf(TEXT("정답입니다! 탈출 성공! (시도자: %s)"), *WinnerState->GetPlayerName());
    BroadcastNotification(WinMessage); // 헬퍼 축약 

    // UI 애니메이션 등 특수 이벤트 전송 루프
    for (FConstPlayerControllerIterator Iterator = GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
    {
        if (ABaseballGamePlayerController* PC = Cast<ABaseballGamePlayerController>(Iterator->Get()))
        {
            PC->ClientOnGameWon();
        }
    }

    GetWorldTimerManager().SetTimer(ResetTimerHandle, this, &ABaseballGamemode::ResetGame, 5.0f, false);
}

void ABaseballGamemode::HandleDraw()
{
    if (!GameState) return;

    // 전원 생존 기회가 소진되었는지 체크 (헬퍼 역산 축약 완료)
    if (!HasLivingPlayers())
    {
        FString DrawMessage = TEXT("전원 탈출 실패... 무승부! 시스템이 곧 리셋됩니다.");
        MulticastAnnounceResult(DrawMessage);

        GetWorldTimerManager().SetTimer(ResetTimerHandle, this, &ABaseballGamemode::ResetGame, 5.0f, false);
    }
}

void ABaseballGamemode::ResetGame()
{
    UE_LOG(LogTemp, Log, TEXT("[🔒 SYSTEM] 게임을 초기화하고 새 코드를 생성합니다."));

    if (GameState)
    {
        for (APlayerState* PS : GameState->PlayerArray)
        {
            if (ABaseballGamePlayerState* BBState = Cast<ABaseballGamePlayerState>(PS))
            {
                BBState->ResetPlayerStats();
            }
        }
    }

    GenerateRandomNumbers();
    BroadcastNotification(TEXT("시스템 리셋 완료. 새로운 탈출 코드를 입력하세요.")); // 헬퍼 축약 

    for (FConstPlayerControllerIterator Iterator = GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
    {
        if (ABaseballGamePlayerController* PC = Cast<ABaseballGamePlayerController>(Iterator->Get()))
        {
            PC->ClientOnGameReset();
        }
    }

    CurrentPlayerIndex = 0;
    StartTurnTimer();
}

void ABaseballGamemode::MulticastAnnounceResult_Implementation(const FString& Message)
{
    BroadcastNotification(Message); // 헬퍼 축약 
}


void ABaseballGamemode::BroadcastNotification(const FString& Message)
{
    for (FConstPlayerControllerIterator Iterator = GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
    {
        if (ABaseballGamePlayerController* PC = Cast<ABaseballGamePlayerController>(Iterator->Get()))
        {
            PC->ClientShowNotification(Message);
        }
    }
}

bool ABaseballGamemode::HasLivingPlayers() const
{
    if (!GameState) return false;

    for (APlayerState* PS : GameState->PlayerArray)
    {
        if (ABaseballGamePlayerState* BBState = Cast<ABaseballGamePlayerState>(PS))
        {
            if (!BBState->IsOutOfOpportunities())
            {
                return true; // 기회가 남은 생존자가 단 한 명이라도 존재함
            }
        }
    }
    return false; // 모두 전멸함
}