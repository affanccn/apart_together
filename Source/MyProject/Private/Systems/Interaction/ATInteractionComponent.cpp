// Copyright Epic Games, Inc. All Rights Reserved.

#include "Systems/Interaction/ATInteractionComponent.h"
#include "Systems/Interaction/ATInteractableInterface.h"
#include "Characters/ATPlayerBase.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "MyProject.h"

UATInteractionComponent::UATInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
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

	if (World->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, TraceChannel, QueryParams))
	{
		AActor* HitActor = HitResult.GetActor();
		if (HitActor && HitActor->Implements<UATInteractableInterface>())
		{
			if (IATInteractableInterface::Execute_CanInteract(HitActor, OwnerPawn))
			{
				NewFocusedActor = HitActor;
				NewPrompt = IATInteractableInterface::Execute_GetInteractionPrompt(HitActor, OwnerPawn);
			}
		}
	}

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

	AActor* TargetActor = CurrentFocusedActor.Get();
	if (TargetActor && TargetActor->Implements<UATInteractableInterface>())
	{
		Server_RequestInteract(TargetActor);
	}
}

void UATInteractionComponent::Server_RequestInteract_Implementation(AActor* TargetActor)
{
	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn || !TargetActor)
	{
		return;
	}

	if (!TargetActor->Implements<UATInteractableInterface>())
	{
		return;
	}

	const float MaxAllowedDistance = InteractionRange + ServerDistanceTolerance;
	const float DistSq = FVector::DistSquared(OwnerPawn->GetActorLocation(), TargetActor->GetActorLocation());
	// Allow slightly wider check for large actors (e.g., doors/cabins) via actor origin vs component bounds
	if (DistSq > FMath::Square(MaxAllowedDistance * 2.0f))
	{
		FVector ClosestPoint = TargetActor->GetActorLocation();
		if (const UPrimitiveComponent* RootPrim = Cast<UPrimitiveComponent>(TargetActor->GetRootComponent()))
		{
			RootPrim->GetClosestPointOnCollision(OwnerPawn->GetActorLocation(), ClosestPoint);
		}
		if (FVector::DistSquared(OwnerPawn->GetActorLocation(), ClosestPoint) > FMath::Square(MaxAllowedDistance))
		{
			UE_LOG(LogApartTogether, Warning, TEXT("Server_RequestInteract rejected for %s: out of range."), *GetNameSafe(TargetActor));
			return;
		}
	}

	if (!IATInteractableInterface::Execute_CanInteract(TargetActor, OwnerPawn))
	{
		return;
	}

	IATInteractableInterface::Execute_Interact(TargetActor, OwnerPawn);
}
