// Copyright Epic Games, Inc. All Rights Reserved.

#include "Tabi_BaseballGameGameMode.h"
#include "Tabi_BaseballGameCharacter.h"
#include "UObject/ConstructorHelpers.h"

ATabi_BaseballGameGameMode::ATabi_BaseballGameGameMode()
{
	// set default pawn class to our Blueprinted character
	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnBPClass(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"));
	if (PlayerPawnBPClass.Class != NULL)
	{
		DefaultPawnClass = PlayerPawnBPClass.Class;
	}
}
