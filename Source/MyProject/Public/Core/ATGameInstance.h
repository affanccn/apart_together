// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Engine/GameInstance.h"
#include "ATGameInstance.generated.h"

class SWidget;
class UWorld;

/**
 * Custom GameInstance providing a persistent Slate loading screen across
 * ServerTravel / OpenLevel transitions so players never see an unstyled black hitch.
 */
UCLASS()
class MYPROJECT_API UATGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;
	virtual void Shutdown() override;

private:
	void HandlePreLoadMap(const FString& MapName);
	void HandlePostLoadMapWithWorld(UWorld* LoadedWorld);

	void ShowLoadingOverlay(const FString& MapName);
	void BeginFadeOutOverlay();
	void RemoveLoadingOverlayImmediate();
	bool HandleFadeTicker(float DeltaTime);

	static void ResolveChapterLoadingMetadata(
		const FString& MapName,
		FText& OutEyebrow,
		FText& OutTitle,
		FText& OutSubtitle);

	TSharedPtr<SWidget> LoadingOverlayWidget;
	FTSTicker::FDelegateHandle FadeTickerHandle;
	FDelegateHandle PreLoadMapHandle;
	FDelegateHandle PostLoadMapHandle;

	float CurrentOverlayAlpha = 0.0f;
	bool bFadingOut = false;
	static constexpr float FadeOutDurationSeconds = 0.55f;
};
