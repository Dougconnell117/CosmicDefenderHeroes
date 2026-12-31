#include "LevelPortal.h"
#include "HeroCombat.h"
#include "HeroEquipment.h"
#include "TrainingEncounter.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputKeyEventArgs.h"
#include "NavigationSystem.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"

TSharedRef<SWidget> CreateHeroHUD(APortalPlayerController* Controller);
TSharedRef<SWidget> CreateCharacterSheet(APortalPlayerController* Controller);
TSharedRef<SWidget> CreatePowers(APortalPlayerController* Controller);

APortalPlayerController::APortalPlayerController()
{
    Combat = CreateDefaultSubobject<UHeroCombat>(TEXT("HeroCombat"));
}

void APortalPlayerController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController() || !GetCharacter())
    {
        return;
    }
    // Start each navigation segment at run speed, including after a dash.
    UCharacterMovementComponent* Movement = GetCharacter()->GetCharacterMovement();
    Movement->GetNavMovementProperties()->bUseAccelerationForPaths = true;
    Movement->GetNavMovementProperties()->bUseFixedBrakingDistanceForPaths = true;
    Movement->GetNavMovementProperties()->FixedPathBrakingDistance = 1.f;
    Movement->MaxAcceleration = Movement->MaxWalkSpeed * 100.f;
    RespawnPoint = GetCharacter()->GetActorTransform();
    Combat->Initialize(this);
    CameraArm = GetCharacter()->FindComponentByClass<USpringArmComponent>();
    if (CameraArm.IsValid())
    {
        CameraArm->bEnableCameraLag = false;
        CameraArm->bUsePawnControlRotation = false;
        CameraArm->SetUsingAbsoluteRotation(true);
        CameraArm->SetWorldRotation(FRotator(-50, 45, 0));
        DesiredZoom = CameraArm->TargetArmLength;
    }
    if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
    {
        HeroHUD = CreateHeroHUD(this);
        Viewport->AddViewportWidgetContent(HeroHUD.ToSharedRef());
    }
}

void APortalPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Powers) TogglePowers();
    if (CharacterSheet) ToggleCharacterSheet();
    if (RespawnPrompt && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(RespawnPrompt.ToSharedRef());
    RespawnPrompt.Reset();
    if (HeroHUD && GetWorld()->GetGameViewport())
    {
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(HeroHUD.ToSharedRef());
    }
    HeroHUD.Reset();
    Super::EndPlay(Reason);
}

void APortalPlayerController::ShowRespawn()
{
    if (Powers) TogglePowers();
    if (CharacterSheet) ToggleCharacterSheet();
    RespawnAt = GetWorld()->TimeSeconds + 30.f;
    PendingLoot.Reset();
    bLeftHeld = bPowerHeld = bShiftHeld = bMovingByClick = bResumeClick = false;
    if (auto* Viewport = GetWorld()->GetGameViewport())
    {
        RespawnPrompt = SNew(SBorder).HAlign(HAlign_Center).VAlign(VAlign_Top)
            .Padding(FMargin(0, 80)).BorderBackgroundColor(FLinearColor::Transparent)
            [
                SNew(SBorder).Padding(20).BorderBackgroundColor(FLinearColor(0.03f,0.04f,0.06f))
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,12)
                    [SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 20)).Text(FText::FromString(TEXT("Roach is knocked out")))]
                    + SVerticalBox::Slot().AutoHeight()
                    [
                        SNew(SButton).HAlign(HAlign_Center).IsFocusable(false).ContentPadding(12)
                        .Text_Lambda([this]
                        {
                            const int32 Seconds = FMath::Max(0, FMath::CeilToInt(RespawnAt - GetWorld()->TimeSeconds));
                            return FText::FromString(FString::Printf(TEXT("Respawn at entrance  [Enter]  %ds"), Seconds));
                        })
                        .OnClicked_Lambda([this] { ConfirmRespawn(); return FReply::Handled(); })
                    ]
                ]
            ];
        Viewport->AddViewportWidgetContent(RespawnPrompt.ToSharedRef(), 20);
    }
}

void APortalPlayerController::ConfirmRespawn()
{
    if (!GetCharacter() || Combat->GetHealth() > 0.f) return;
    GetCharacter()->SetActorTransform(RespawnPoint, false, nullptr, ETeleportType::TeleportPhysics);
    Combat->Respawn();
    if (RespawnPrompt && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(RespawnPrompt.ToSharedRef());
    RespawnPrompt.Reset();
}

void APortalPlayerController::TogglePowers()
{
    auto* Viewport = GetWorld()->GetGameViewport();
    if (!Viewport) return;
    if (Powers)
    {
        Viewport->RemoveViewportWidgetContent(Powers.ToSharedRef());
        Powers.Reset();
        return;
    }
    if (CharacterSheet) ToggleCharacterSheet();
    Powers = CreatePowers(this);
    Viewport->AddViewportWidgetContent(Powers.ToSharedRef(), 10);
}

void APortalPlayerController::ToggleCharacterSheet()
{
    if (Powers) TogglePowers();
    UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
    if (!Viewport) return;
    if (CharacterSheet)
    {
        Viewport->RemoveViewportWidgetContent(CharacterSheet.ToSharedRef());
        CharacterSheet.Reset();
        return;
    }
    CharacterSheet = CreateCharacterSheet(this);
    Viewport->AddViewportWidgetContent(CharacterSheet.ToSharedRef(), 10);
}

bool APortalPlayerController::InputKey(const FInputKeyEventArgs& Params)
{
    if (Combat->GetHealth() <= 0.f)
    {
        if (Params.Key == EKeys::Enter && Params.Event == IE_Pressed) ConfirmRespawn();
        return true;
    }
    if (Combat->IsCombatPreview() && Params.Key == EKeys::F8)
    {
        if (Params.Event == IE_Pressed) Combat->PreviewDamageNumbers();
        return true;
    }
    if (Params.Key == EKeys::P)
    {
        if (Params.Event == IE_Pressed) TogglePowers();
        return true;
    }
    if (Params.Key == EKeys::C)
    {
        if (Params.Event == IE_Pressed) ToggleCharacterSheet();
        return true;
    }
    if (Params.Key == Combat->GetMedkitKey())
    {
        if (Params.Event == IE_Pressed || Params.Event == IE_DoubleClick) Combat->UseMedkit();
        return true;
    }
    const EHeroAbility Ability = Combat->AbilityForKey(Params.Key);
    if (Powers && Params.Key.IsMouseButton() && Params.Event != IE_Released) return true;
    if (Ability == EHeroAbility::EnergyRecovery)
    {
        if (Params.Event == IE_Pressed || Params.Event == IE_DoubleClick) Combat->RecoverEnergy();
        return true;
    }
    if (Ability == EHeroAbility::DashPunch)
    {
        if (Params.Event == IE_Pressed || Params.Event == IE_DoubleClick)
        {
            Combat->BeginDashPunch();
            if (Combat->IsCharging())
            {
                PendingLoot.Reset();
                bMovingByClick = bResumeClick = false;
            }
        }
        else if (Params.Event == IE_Released && Combat->IsCharging())
        {
            FHitResult Aim;
            FVector Direction = FVector::ZeroVector;
            if (GetHitResultUnderCursor(ECC_Visibility, true, Aim))
                Direction = Aim.ImpactPoint - GetPawn()->GetActorLocation();
            else
            {
                FVector Origin, Ray;
                if (DeprojectMousePositionToWorld(Origin, Ray) && !FMath::IsNearlyZero(Ray.Z))
                    Direction = Origin + Ray * ((GetPawn()->GetActorLocation().Z - Origin.Z) / Ray.Z) - GetPawn()->GetActorLocation();
            }
            bResumeClick = Combat->ReleaseDashPunch(Direction);
        }
        return true;
    }
    if (Combat->IsCharging() && Params.Event != IE_Released) return true;
    if (Ability == EHeroAbility::Shield)
    {
        if (Params.Event == IE_Pressed || Params.Event == IE_DoubleClick) Combat->ActivateShield();
        return true;
    }
    const bool bClick = Params.Key == EKeys::LeftMouseButton;
    if (Params.Key == EKeys::LeftShift)
    {
        if (Params.Event == IE_Pressed || Params.Event == IE_Released)
        {
            bShiftHeld = Params.Event == IE_Pressed;
            if (bShiftHeld)
            {
                StopMovement();
                bMovingByClick = false;
                if (!bLeftHeld && !bPowerHeld) Combat->CancelAttack();
            }
            else if (Combat->IsStationary())
            {
                Combat->CancelAttack();
            }
            bResumeClick = bLeftHeld || bPowerHeld;
        }
        return true;
    }
    if (bClick && (Params.Event == IE_Pressed || Params.Event == IE_DoubleClick || Params.Event == IE_Released))
    {
        bLeftHeld = Params.Event != IE_Released;
    }
    if (Ability == EHeroAbility::PowerPunch && (Params.Event == IE_Pressed || Params.Event == IE_DoubleClick || Params.Event == IE_Released))
    {
        bPowerHeld = Params.Event != IE_Released;
    }
    if (bClick || Ability != EHeroAbility::Empty)
    {
        if (Params.Event == IE_Released)
        {
            if (bClick) bMovingByClick = false;
            Combat->ReleaseAbility(Ability);
        }
        else if (GetCharacter() && Combat->GetHealth() > 0.f && !Combat->IsDashing() &&
            (Params.Event == IE_Pressed || Params.Event == IE_DoubleClick))
        {
            FHitResult Hit;
            const bool bHit = GetHitResultUnderCursor(ECC_Visibility, true, Hit);
            PendingLoot.Reset();
            if (Ability == EHeroAbility::Dash)
            {
                if (bHit)
                {
                    Combat->Dash(Hit.ImpactPoint - GetPawn()->GetActorLocation());
                    if (Combat->IsDashing())
                    {
                        bMovingByClick = false;
                        bResumeClick = true;
                    }
                }
                return true;
            }
            bMovingByClick = false;
            if (bShiftHeld && Ability != EHeroAbility::Empty)
            {
                StopMovement();
                if (bHit) Combat->AimStationary(Hit, Ability);
                return true;
            }
            if (bClick && bHit)
            {
                if (ATrainingLoot* Loot = Cast<ATrainingLoot>(Hit.GetActor()))
                {
                    Combat->CancelAttack();
                    StopMovement();
                    PendingLoot = Loot;
                    return true;
                }
                if (ALevelPortal* Portal = Cast<ALevelPortal>(Hit.GetActor()))
                {
                    Combat->CancelAttack();
                    StopMovement();
                    Portal->Activate(this);
                    return true;
                }
            }
            if (bHit && Hit.GetActor() && Hit.GetActor()->ActorHasTag(TEXT("Enemy")) &&
                Ability != EHeroAbility::Empty)
            {
                Combat->SelectTarget(Hit.GetActor(), Ability);
            }
            else if (Ability == EHeroAbility::PowerPunch)
            {
                Combat->RequestPowerPunch();
            }
            else if (bClick)
            {
                Combat->CancelAttack();
                StopMovement();
                bMovingByClick = bHit;
                if (bHit) MoveToCursor();
            }
        }
        return true;
    }
    if (Params.Key == EKeys::MouseScrollUp || Params.Key == EKeys::MouseScrollDown)
    {
        if (Params.Event == IE_Pressed)
        {
            DesiredZoom = FMath::Clamp(DesiredZoom + (Params.Key == EKeys::MouseScrollUp ? -140.f : 140.f), 840.f, 1960.f);
        }
        return true;
    }
    return Super::InputKey(Params);
}

void APortalPlayerController::PlayerTick(float DeltaTime)
{
    Super::PlayerTick(DeltaTime);
    if (RespawnPrompt && GetWorld()->TimeSeconds >= RespawnAt) ConfirmRespawn();
    if (CameraArm.IsValid())
    {
        CameraArm->TargetArmLength = FMath::FInterpTo(CameraArm->TargetArmLength, DesiredZoom, DeltaTime, 10.f);
    }
    if (!GetCharacter() || !IsLocalController() || Combat->GetHealth() <= 0.f)
    {
        return;
    }
    if (bResumeClick && !Combat->IsDashing())
    {
        bResumeClick = false;
        FHitResult Hit;
        const EHeroAbility Held = bPowerHeld ? EHeroAbility::PowerPunch : Combat->AbilityForKey(EKeys::LeftMouseButton);
        if ((bLeftHeld || bPowerHeld) && GetHitResultUnderCursor(ECC_Visibility, true, Hit) && bShiftHeld)
        {
            Combat->AimStationary(Hit, Held);
        }
        else if (Hit.bBlockingHit && !Cast<ALevelPortal>(Hit.GetActor()))
        {
            if (Hit.GetActor() && Hit.GetActor()->ActorHasTag(TEXT("Enemy")))
            {
                Combat->SelectTarget(Hit.GetActor(), Held);
            }
            else if (bLeftHeld)
            {
                bMovingByClick = true;
                MoveToCursor();
            }
        }
    }
    if (Combat->IsStationary())
    {
        FHitResult Hit;
        if (GetHitResultUnderCursor(ECC_Visibility, true, Hit))
        {
            Combat->AimStationary(Hit, EHeroAbility::Empty);
        }
    }
    const bool bFollowingEnemy = bLeftHeld && !bShiftHeld && !Combat->IsStationary() && Combat->GetTarget();
    Combat->Update(DeltaTime);
    if (bFollowingEnemy && !Combat->GetTarget() && !Combat->IsDashing())
    {
        // A kill can clear the target while the original mouse press is still held.
        bMovingByClick = true;
        NextMoveUpdate = 0.f;
    }
    if (PendingLoot.IsValid() && !Combat->IsDashing())
    {
        const FVector Position = PendingLoot->GetActorLocation();
        if (FVector::Dist2D(GetPawn()->GetActorLocation(), Position) <= 150.f)
        {
            PendingLoot->Collect(*Combat->GetEquipment());
            PendingLoot.Reset();
            StopMovement();
        }
        else if (!IsFollowingAPath())
        {
            UAIBlueprintHelperLibrary::SimpleMoveToLocation(this, Position);
        }
    }
    if (bMovingByClick && GetWorld()->TimeSeconds >= NextMoveUpdate)
    {
        MoveToCursor();
    }
}

void APortalPlayerController::MoveToCursor()
{
    NextMoveUpdate = GetWorld()->TimeSeconds + 0.1f;
    FHitResult Hit;
    auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
    FNavLocation Goal;
    if (!Nav || !GetHitResultUnderCursor(ECC_Visibility, true, Hit) || Cast<ALevelPortal>(Hit.GetActor()))
    {
        return;
    }
    // While steering, aim through a card rather than treating it as the destination.
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(GetPawn());
    const FVector Start = Hit.TraceStart;
    const FVector End = Hit.TraceEnd;
    while (Cast<ATrainingLoot>(Hit.GetActor()))
    {
        Query.AddIgnoredActor(Hit.GetActor());
        if (!GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Query)) return;
    }
    if (Cast<ALevelPortal>(Hit.GetActor())) return;
    if (!Nav->ProjectPointToNavigation(Hit.ImpactPoint, Goal, FVector(200, 200, 250), &GetNavAgentPropertiesRef())) return;
    if (!LastDestination.Equals(Goal.Location, 10.f) || !IsFollowingAPath())
    {
        LastDestination = Goal.Location;
        UAIBlueprintHelperLibrary::SimpleMoveToLocation(this, Goal.Location);
    }
}
