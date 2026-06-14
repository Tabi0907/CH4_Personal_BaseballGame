// Fill out your copyright notice in the Description page of Project Settings.


#include "BaseballGamePlayerState.h"

ABaseballGamePlayerState::ABaseballGamePlayerState()
{
    // [요구사항] 각 플레이어에게 기본 3회의 기회 부여
    CurrentTry = 0;
    MaxTry = 3;
}

void ABaseballGamePlayerState::IncrementTryCount()
{
    // 올바른 입력일 때 세션에서 1씩 증가시킬 함수
    CurrentTry++;
}

bool ABaseballGamePlayerState::IsOutOfOpportunities() const
{
    return CurrentTry >= MaxTry;
}

void ABaseballGamePlayerState::ResetPlayerStats()
{
    CurrentTry = 0;
}

