// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch01/ATSymbolWall.h"
#include "Characters/ATPlayerBase.h"
#include "Components/StaticMeshComponent.h"
#include "Core/ATGameState.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Systems/Notebook/ATNotebookComponent.h"

AATSymbolWall::AATSymbolWall()
{
	RequiredRole = EATPlayerRole::Eiren;
	DefaultPromptText = FText::FromString(TEXT("Duvar Sembollerini \u0130ncele & Not Defterine Kaydet [E]"));

	SymbolSequence = {
		EATSymbolId::Gear,
		EATSymbolId::Steam,
		EATSymbolId::Scale,
		EATSymbolId::Key
	};

	for (int32 Index = 0; Index < 4; ++Index)
	{
		const FName CompName(*FString::Printf(TEXT("PlaqueMesh_%d"), Index));
		UStaticMeshComponent* Plaque = CreateDefaultSubobject<UStaticMeshComponent>(CompName);
		Plaque->SetupAttachment(SceneRoot);
		Plaque->SetRelativeLocation(FVector(0.f, (Index - 1.5f) * 65.f, 0.f));
		Plaque->SetCollisionProfileName(TEXT("BlockAllDynamic"));
		PlaqueMeshes.Add(Plaque);
	}
}

void AATSymbolWall::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplySymbolMaterials();
}

void AATSymbolWall::BeginPlay()
{
	Super::BeginPlay();
	ApplySymbolMaterials();
}

void AATSymbolWall::ApplySymbolMaterials()
{
	for (int32 Index = 0; Index < PlaqueMeshes.Num(); ++Index)
	{
		UStaticMeshComponent* Plaque = PlaqueMeshes[Index];
		if (!Plaque || !SymbolMaterials.IsValidIndex(Index) || !SymbolMaterials[Index])
		{
			continue;
		}
		Plaque->SetMaterial(0, SymbolMaterials[Index]);
	}
}

bool AATSymbolWall::CanInteract_Implementation(APawn* InstigatorPawn) const
{
	if (!Super::CanInteract_Implementation(InstigatorPawn))
	{
		return false;
	}

	const AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(InstigatorPawn);
	return PlayerCharacter && PlayerCharacter->HasNotebookAccess();
}

FText AATSymbolWall::GetInteractionPrompt_Implementation(APawn* InstigatorPawn) const
{
	return CanInteract_Implementation(InstigatorPawn) ? DefaultPromptText : FText::GetEmpty();
}

FATNotebookEntry AATSymbolWall::MakeArchaeologicalEntryForSymbol(EATSymbolId SymbolId, int32 OrderIndex)
{
	FATNotebookEntry Entry;
	Entry.RelatedSymbol = SymbolId;
	Entry.SequenceIndex = FMath::Max(0, OrderIndex - 1);

	switch (SymbolId)
	{
	case EATSymbolId::Gear:
		Entry.EntryId = FName(TEXT("Ch01_Sym_SunRing"));
		Entry.Title = FText::FromString(FString::Printf(TEXT("%d. Kaz\u0131ma \u2014 Yedi Di\u015Fli G\u00FCne\u015F \u00C7ark\u0131"), OrderIndex));
		Entry.Description = FText::FromString(TEXT("Ta\u015F \u00E7er\u00E7eve i\u00E7inde yedi \u00E7\u0131k\u0131nt\u0131l\u0131 g\u00FCne\u015F halkas\u0131; merkezinde oyulmu\u015F bir nokta var."));
		break;
	case EATSymbolId::Steam:
		Entry.EntryId = FName(TEXT("Ch01_Sym_TriplePlume"));
		Entry.Title = FText::FromString(FString::Printf(TEXT("%d. Kaz\u0131ma \u2014 Y\u00FCkselen \u00DC\u00E7l\u00FC S\u00FCtun"), OrderIndex));
		Entry.Description = FText::FromString(TEXT("Alttaki \u00E7anaktan yukar\u0131 do\u011Fru k\u0131vr\u0131larak incelen \u00FC\u00E7 dalgal\u0131 bu\u011Fu \u015Feridi."));
		break;
	case EATSymbolId::Scale:
		Entry.EntryId = FName(TEXT("Ch01_Sym_TwinBowls"));
		Entry.Title = FText::FromString(FString::Printf(TEXT("%d. Kaz\u0131ma \u2014 \u0130ki Kefeli Denge Kiri\u015Fi"), OrderIndex));
		Entry.Description = FText::FromString(TEXT("Orta eksenden as\u0131l\u0131, biri hafif\u00E7e a\u015Fa\u011F\u0131 e\u011Filmi\u015F iki yar\u0131m ay \u00E7ana\u011F\u0131."));
		break;
	case EATSymbolId::Key:
		Entry.EntryId = FName(TEXT("Ch01_Sym_NotchedRod"));
		Entry.Title = FText::FromString(FString::Printf(TEXT("%d. Kaz\u0131ma \u2014 \u00C7entikli M\u00FCh\u00FCr Mili"), OrderIndex));
		Entry.Description = FText::FromString(TEXT("\u00DCstte yuvarlak halka, altta iki k\u0131sa yan \u00E7entik ta\u015F\u0131yan uzun dikey \u00E7ubuk."));
		break;
	default:
		Entry.EntryId = FName(*FString::Printf(TEXT("Ch01_Sym_Unknown_%d"), OrderIndex));
		Entry.Title = FText::FromString(TEXT("Belirsiz Kaz\u0131ma"));
		Entry.Description = FText::FromString(TEXT("Ta\u015F \u00FCzerinde silik bir i\u015Faret."));
		break;
	}

	return Entry;
}

void AATSymbolWall::Interact_Implementation(APawn* InstigatorPawn)
{
	if (!HasAuthority() || !CanInteract_Implementation(InstigatorPawn))
	{
		return;
	}

	AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(InstigatorPawn);
	UATNotebookComponent* Notebook = PlayerCharacter ? PlayerCharacter->GetNotebookComponent() : nullptr;
	if (!Notebook)
	{
		return;
	}

	bool bAddedAny = false;
	for (int32 Index = 0; Index < SymbolSequence.Num(); ++Index)
	{
		const FATNotebookEntry Entry = MakeArchaeologicalEntryForSymbol(SymbolSequence[Index], Index + 1);
		bAddedAny |= Notebook->AddEntryAuthority(Entry);
	}

	if (!bHasBroadcastDiscovery && (bAddedAny || Notebook->GetEntries().Num() > 0))
	{
		bHasBroadcastDiscovery = true;
		if (AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
		{
			GS->Multicast_BroadcastDialogue(
				FText::FromString(TEXT("EIREN")),
				FText::FromString(TEXT("Duvardaki d\u00F6rt kaz\u0131may\u0131 not defterine ge\u00E7irdim. Kael, [Tab / J] ile bakt\u0131\u011F\u0131m \u015Fekilleri sana telsizden tarif edeyim.")),
				5.0f);
		}
	}
}
