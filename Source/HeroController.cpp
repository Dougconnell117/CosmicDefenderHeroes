#include "LevelPortal.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/Character.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputKeyEventArgs.h"
#include "NavigationSystem.h"

TSharedRef<SWidget> CreateHeroHUD();

void APortalPlayerController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController() || !GetCharacter())
    {
        return;
    }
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
        HeroHUD = CreateHeroHUD();
        Viewport->AddViewportWidgetContent(HeroHUD.ToSharedRef());
    }
}

void APortalPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
    if (HeroHUD && GetWorld()->GetGameViewport())
    {
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(HeroHUD.ToSharedRef());
    }
    HeroHUD.Reset();
    Super::EndPlay(Reason);
}

bool APortalPlayerController::InputKey(const FInputKeyEventArgs& Params)
{
    if (Params.Key == EKeys::LeftMouseButton)
    {
        if (Params.Event == IE_Released)
        {
            bMovingByClick = false;
        }
        else if (GetCharacter() && (Params.Event == IE_Pressed || Params.Event == IE_DoubleClick))
        {
            bMovingByClick = false;
            AttackTarget.Reset();
            StopMovement();
            FHitResult Hit;
            if (GetHitResultUnderCursor(ECC_Visibility, true, Hit))
            {
                if (ALevelPortal* Portal = Cast<ALevelPortal>(Hit.GetActor()))
                {
                    Portal->Activate(this);
                }
                else if (Hit.GetActor() && Hit.GetActor()->ActorHasTag(TEXT("Enemy")))
                {
                    AttackTarget = Hit.GetActor();
                    UpdateAttackApproach();
                }
                else
                {
                    bMovingByClick = true;
                    MoveToCursor();
                }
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
    if (CameraArm.IsValid())
    {
        CameraArm->TargetArmLength = FMath::FInterpTo(CameraArm->TargetArmLength, DesiredZoom, DeltaTime, 10.f);
    }
    if (!GetCharacter() || GetWorld()->TimeSeconds < NextMoveUpdate)
    {
        return;
    }
    if (bMovingByClick)
    {
        MoveToCursor();
    }
    else if (AttackTarget.IsValid())
    {
        UpdateAttackApproach();
    }
}

void APortalPlayerController::MoveToCursor()
{
    NextMoveUpdate = GetWorld()->TimeSeconds + 0.1f;
    FHitResult Hit;
    auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
    FNavLocation Goal;
    if (!Nav || !GetHitResultUnderCursor(ECC_Visibility, true, Hit) || Cast<ALevelPortal>(Hit.GetActor()) ||
        !Nav->ProjectPointToNavigation(Hit.ImpactPoint, Goal, FVector(200, 200, 250), &GetNavAgentPropertiesRef()))
    {
        return;
    }
    if (!LastDestination.Equals(Goal.Location, 10.f) || !IsFollowingAPath())
    {
        LastDestination = Goal.Location;
        UAIBlueprintHelperLibrary::SimpleMoveToLocation(this, Goal.Location);
    }
}

void APortalPlayerController::UpdateAttackApproach()
{
    NextMoveUpdate = GetWorld()->TimeSeconds + 0.1f;
    const FVector Target = AttackTarget->GetActorLocation();
    const FVector Offset = GetPawn()->GetActorLocation() - Target;
    if (Offset.Size2D() <= 150.f)
    {
        StopMovement();
        return;
    }
    const FVector Goal = Target + Offset.GetSafeNormal2D() * 100.f;
    if (!Goal.Equals(LastDestination, 20.f) || !IsFollowingAPath())
    {
        LastDestination = Goal;
        UAIBlueprintHelperLibrary::SimpleMoveToLocation(this, Goal);
    }
}
