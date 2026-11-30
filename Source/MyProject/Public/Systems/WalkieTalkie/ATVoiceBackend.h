// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "MyProject.h"
#include "ATVoiceBackend.generated.h"

UINTERFACE(MinimalAPI, BlueprintType)
class UATVoiceBackend : public UInterface
{
	GENERATED_BODY()
};

/**
 * Abstract voice transport interface so AC_WalkieTalkie stays decoupled from
 * specific voice SDKs (Placeholder PTT today, EOS / Steam Voice later).
 */
class MYPROJECT_API IATVoiceBackend
{
	GENERATED_BODY()

public:
	virtual void InitializeVoice(UObject* WorldContextObject) = 0;
	virtual void StartCapture() = 0;
	virtual void StopCapture() = 0;
	virtual void SetChannelId(FName NewChannelId) = 0;
	virtual bool IsCapturing() const = 0;
	virtual FName GetBackendName() const = 0;
};

/**
 * Default placeholder voice backend used until EOS / Steam Voice is integrated.
 */
UCLASS(BlueprintType)
class MYPROJECT_API UATPlaceholderVoiceBackend : public UObject, public IATVoiceBackend
{
	GENERATED_BODY()

public:
	virtual void InitializeVoice(UObject* WorldContextObject) override
	{
		bInitialized = true;
		UE_LOG(LogApartTogether, Log, TEXT("PlaceholderVoiceBackend initialized."));
	}

	virtual void StartCapture() override
	{
		if (!bCapturing)
		{
			bCapturing = true;
			UE_LOG(LogApartTogether, Verbose, TEXT("PlaceholderVoiceBackend: StartCapture on channel '%s'."), *CurrentChannelId.ToString());
		}
	}

	virtual void StopCapture() override
	{
		if (bCapturing)
		{
			bCapturing = false;
			UE_LOG(LogApartTogether, Verbose, TEXT("PlaceholderVoiceBackend: StopCapture on channel '%s'."), *CurrentChannelId.ToString());
		}
	}

	virtual void SetChannelId(FName NewChannelId) override
	{
		CurrentChannelId = NewChannelId;
	}

	virtual bool IsCapturing() const override
	{
		return bCapturing;
	}

	virtual FName GetBackendName() const override
	{
		return FName("PlaceholderPTT");
	}

private:
	bool bInitialized = false;
	bool bCapturing = false;
	FName CurrentChannelId = NAME_None;
};
