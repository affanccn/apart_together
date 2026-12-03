// Copyright Epic Games, Inc. All Rights Reserved.

#include "Systems/Interaction/ATInteractionComponent.h"
#include "Systems/Interaction/ATInteractableInterface.h"
#include "Characters/ATPlayerBase.h"
#include "Camera/CameraComponent.h"
#include "Core/ATPlayerController.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "MyProject.h"
#include "Sound/SoundBase.h"
#include "Systems/Audio/ATAudioSubsystem.h"

UATInteractionComponent::UATInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.05f;
	SetIsReplicatedByDefault(true);
}

void UATInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn || !OwnerPawn->IsLocallyControlled())
	{
		return;
	}

	UpdateFocusTrace();
}

void UATInteractionComponent::UpdateFocusTrace()
{
	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	UWorld* World = GetWorld();
	if (!OwnerPawn || !World)
	{
		return;
	}

	FVector TraceStart = OwnerPawn->GetPawnViewLocation();
	FVector TraceDir = OwnerPawn->GetViewRotation().Vector();

	if (const AATPlayerBase* PlayerBase = Cast<AATPlayerBase>(OwnerPawn))
	{
		if (const UCameraComponent* Camera = PlayerBase->GetFirstPersonCamera())
		{
			TraceStart = Camera->GetComponentLocation();
			TraceDir = Camera->GetForwardVector();
		}
	}

	const FVector TraceEnd = TraceStart + (TraceDir * InteractionRange);

	FHitResult HitResult;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ATInteractionTrace), false, OwnerPawn);

	AActor* NewFocusedActor = nullptr;
	FText NewPrompt = FText::GetEmpty();
	FVector NewHitLocation = FVector::ZeroVector;

	if (World->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, TraceChannel, QueryParams))
	{
		AActor* HitActor = HitResult.GetActor();
		if (HitActor && HitActor->Implements<UATInteractableInterface>())
		{
			if (IATInteractableInterface::Execute_CanInteract(HitActor, OwnerPawn))
			{
				NewFocusedActor = HitActor;
				NewPrompt = IATInteractableInterface::Execute_GetInteractionPrompt(HitActor, OwnerPawn);
				NewHitLocation = HitResult.ImpactPoint;
			}
		}
	}

	LastFocusedHitLocation = NewHitLocation;
	const bool bActorChanged = (CurrentFocusedActor.Get() != NewFocusedActor);
	const bool bPromptChanged = !CurrentPrompt.EqualTo(NewPrompt);

	if (bActorChanged || bPromptChanged)
	{
		CurrentFocusedActor = NewFocusedActor;
		CurrentPrompt = NewPrompt;
		OnFocusedInteractableChanged.Broadcast(NewFocusedActor, NewPrompt);
	}
}

void UATInteractionComponent::TryInteract()
{
	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn || !OwnerPawn->IsLocallyControlled())
	{
		return;
	}

	UpdateFocusTrace();

	AActor* TargetActor = CurrentFocusedActor.Get();
	if (TargetActor && TargetActor->Implements<UATInteractableInterface>())
	{
		UATAudioSubsystem::PlayUISFX(
			this,
			TEXT("/Game/Free_Sounds_Pack/cue/Interface_1-1_Cue.Interface_1-1_Cue"),
			0.28f,
			1.05f);
		if (AATPlayerBase* ATPlayer = Cast<AATPlayerBase>(OwnerPawn))
		{
			ATPlayer->TriggerLocalInteractKick();
			if (AATPlayerController* ATPC = Cast<AATPlayerController>(ATPlayer->GetController()))
			{
				ATPC->PlayRumble(0.22f, 0.10f);
			}
		}
		Server_RequestInteract(TargetActor, LastFocusedHitLocation);
	}
}

void UATInteractionComponent::Server_RequestInteract_Implementation(AActor* TargetActor, FVector_NetQuantize ClientHitLocation)
{
	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	UWorld* World = GetWorld();
	if (!OwnerPawn || !TargetActor || !World)
	{
		return;
	}

	if (!TargetActor->Implements<UATInteractableInterface>())
	{
		return;
	}

	const FVector ViewLoc = OwnerPawn->GetPawnViewLocation();
	const FBox TargetBox = TargetActor->GetComponentsBoundingBox(true);
	const FVector ClosestPoint = TargetBox.IsValid ? TargetBox.GetClosestPointTo(ViewLoc) : TargetActor->GetActorLocation();
	const float MaxAllowedDistance = InteractionRange + ServerDistanceTolerance;

	if (FVector::DistSquared(ViewLoc, ClosestPoint) > FMath::Square(MaxAllowedDistance))
	{
		UE_LOG(LogApartTogether, Warning, TEXT("Server_RequestInteract rejected for %s: out of range."), *GetNameSafe(TargetActor));
		return;
	}

	const FVector TargetCenter = TargetBox.IsValid ? TargetBox.GetCenter() : TargetActor->GetActorLocation();
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ATServerInteractLOS), false, OwnerPawn);

	auto HasClearLineToPoint = [&](const FVector& Dest) -> bool
	{
		FHitResult HitResult;
		const bool bHit = World->LineTraceSingleByChannel(HitResult, ViewLoc, Dest, TraceChannel, QueryParams);
		return !bHit || HitResult.GetActor() == TargetActor;
	};

	const bool bValidClientHit = !ClientHitLocation.IsNearlyZero()
		&& (!TargetBox.IsValid || TargetBox.ExpandBy(35.0f).IsInsideOrOn(ClientHitLocation))
		&& FVector::DistSquared(ViewLoc, ClientHitLocation) <= FMath::Square(MaxAllowedDistance);

	if (!HasClearLineToPoint(TargetCenter) && !HasClearLineToPoint(ClosestPoint) && (!bValidClientHit || !HasClearLineToPoint(ClientHitLocation)))
	{
		UE_LOG(LogApartTogether, Warning, TEXT("Server_RequestInteract rejected for %s: blocked by geometry."), *GetNameSafe(TargetActor));
		return;
	}

	if (!IATInteractableInterface::Execute_CanInteract(TargetActor, OwnerPawn))
	{
		return;
	}

	IATInteractableInterface::Execute_Interact(TargetActor, OwnerPawn);
	if (AATPlayerBase* ATPlayer = Cast<AATPlayerBase>(OwnerPawn))
	{
		ATPlayer->Multicast_PlayInteractGesture();
	}
}
