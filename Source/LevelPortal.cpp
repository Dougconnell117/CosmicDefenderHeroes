#include "LevelPortal.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Modules/ModuleManager.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "UObject/UnrealType.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, CosmicDefenderHeroes, "CosmicDefenderHeroes");

#define LOCTEXT_NAMESPACE "LevelPortal"

void ALevelPortal::SpawnBossExit(const FVector& Location)
{
    auto* Exit = GetWorld()->SpawnActor<ALevelPortal>(GetClass(), Location, GetActorRotation());
    if (!Exit) return;
    if (auto* Route = FindFProperty<FStrProperty>(GetClass(), TEXT("DestinationLevel")))
        Route->SetPropertyValue_InContainer(Exit, TEXT("/Game/Levels/MainBase"));
    if (auto* Tag = FindFProperty<FNameProperty>(GetClass(), TEXT("DestinationSpawnTag")))
        Tag->SetPropertyValue_InContainer(Exit, Tag->GetPropertyValue_InContainer(this));
}

void ALevelPortal::Activate(APlayerController* Player)
{
    if (bTravelling || Confirmation)
    {
        return;
    }
    if (UGameplayStatics::GetCurrentLevelName(this) == TEXT("TrainingRoom"))
    {
        ShowConfirmation(Player);
    }
    else
    {
        Travel();
    }
}

void ALevelPortal::Travel()
{
    // The existing Blueprint owns the instance-editable route fields.
    const auto* Level = FindFProperty<FStrProperty>(GetClass(), TEXT("DestinationLevel"));
    const auto* Spawn = FindFProperty<FNameProperty>(GetClass(), TEXT("DestinationSpawnTag"));
    const FString Map = Level ? Level->GetPropertyValue_InContainer(this) : FString();
    if (!FPackageName::IsValidLongPackageName(Map) || !FPackageName::DoesPackageExist(Map))
    {
        UE_LOG(LogTemp, Warning, TEXT("Invalid portal destination: %s"), *Map);
        return;
    }
    // Unreal passes the URL fragment to FindPlayerStart, which falls back to the usual start.
    const FName Tag = Spawn ? Spawn->GetPropertyValue_InContainer(this) : NAME_None;
    const FString URL = Tag.IsNone() ? Map : Map + TEXT("#") + Tag.ToString();
    bTravelling = true;
    UGameplayStatics::OpenLevel(this, FName(*URL));
}

void ALevelPortal::ShowConfirmation(APlayerController* Player)
{
    UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
    if (!Viewport)
    {
        return;
    }
    Confirmation = SNew(SBorder)
        .BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.65f))
        .HAlign(HAlign_Center).VAlign(VAlign_Center)
        [
            SNew(SBorder).Padding(24.f)
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 16)
                [
                    SNew(STextBlock).Text(LOCTEXT("Warning", "Leaving will reset the Training Room encounter."))
                ]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().Padding(4)
                    [
                        SNew(SButton).HAlign(HAlign_Center).ContentPadding(10)
                        .Text(LOCTEXT("Return", "Return to Main Base"))
                        .OnClicked_Lambda([this]()
                        {
                            CloseConfirmation();
                            Travel();
                            return FReply::Handled();
                        })
                    ]
                    + SHorizontalBox::Slot().Padding(4)
                    [
                        SNew(SButton).HAlign(HAlign_Center).ContentPadding(10)
                        .Text(LOCTEXT("Stay", "Stay"))
                        .OnClicked_Lambda([this]()
                        {
                            CloseConfirmation();
                            return FReply::Handled();
                        })
                    ]
                ]
            ]
        ];
    Viewport->AddViewportWidgetContent(Confirmation.ToSharedRef(), 100);
    Player->SetInputMode(FInputModeUIOnly());
}

void ALevelPortal::CloseConfirmation()
{
    if (!Confirmation)
    {
        return;
    }
    if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
    {
        Viewport->RemoveViewportWidgetContent(Confirmation.ToSharedRef());
    }
    Confirmation.Reset();
    if (APlayerController* Player = UGameplayStatics::GetPlayerController(this, 0))
    {
        Player->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
    }
}

void ALevelPortal::EndPlay(const EEndPlayReason::Type Reason)
{
    CloseConfirmation();
    Super::EndPlay(Reason);
}

#undef LOCTEXT_NAMESPACE
