// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Core/ATTypes.h"
#include "ATGameMode.generated.h"

class AATPlayerBase;
class AATPlayerController;

UCLASS()
class MYPROJECT_API AATGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AATGameMode();

	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual UClass* GetDefaultPawnClassForController_Implementation(AController* InController) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

	/** Development-only solo test role switch (no-op in Shipping or when 2+ players are connected). */
	void HandleDebugSwitchRole(AATPlayerController* RequestingPC);

protected:
	EATPlayerRole AssignOrGetRoleForController(AController* Controller);
	AActor* FindPlayerStartByTag(FName TagName) const;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Classes")
	TSubclassOf<AATPlayerBase> EirenPawnClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Classes")
	TSubclassOf<AATPlayerBase> KaelPawnClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Spawning")
	FName EirenSpawnTag = FName("Spawn_Eiren");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Spawning")
	FName KaelSpawnTag = FName("Spawn_Kael");
};
