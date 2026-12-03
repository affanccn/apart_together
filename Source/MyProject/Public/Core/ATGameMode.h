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
	virtual void Logout(AController* Exiting) override;
	virtual UClass* GetDefaultPawnClassForController_Implementation(AController* InController) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

	/** Development-only solo test role switch (no-op in Shipping or when 2+ players are connected). */
	void HandleDebugSwitchRole(AATPlayerController* RequestingPC);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Progression")
	void TravelToChapter2Authority();

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Progression")
	void TravelToChapter3Authority();

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Progression")
	void TravelToChapter4Authority();

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Progression")
	void TravelToChapter5Authority();

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Progression")
	void TravelToNextChapterAuthority();

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Progression")
	bool TravelToChapterByIndexAuthority(int32 ChapterIndex);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Progression")
	void HandlePlayerFallRespawn(AATPlayerBase* FallenPlayer);

protected:
	bool ExecuteServerTravelAuthority(const FString& MapPath);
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

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Progression")
	FString Chapter1MapPath = TEXT("/Game/ApartTogether/Levels/Ch01_Awakening/Lvl_Ch01_Awakening");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Progression")
	FString Chapter2MapPath = TEXT("/Game/ApartTogether/Levels/Ch02_GearHall/Lvl_Ch02_GearHall");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Progression")
	FString Chapter3MapPath = TEXT("/Game/ApartTogether/Levels/Ch03_Labyrinth/Lvl_Ch03_Labyrinth");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Progression")
	FString Chapter4MapPath = TEXT("/Game/ApartTogether/Levels/Ch04_DividingMachine/Lvl_Ch04_DividingMachine");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Progression")
	FString Chapter5MapPath = TEXT("/Game/ApartTogether/Levels/Ch05_FinalTransfer/Lvl_Ch05_FinalTransfer");

private:
	bool bTravelInProgress = false;
};
