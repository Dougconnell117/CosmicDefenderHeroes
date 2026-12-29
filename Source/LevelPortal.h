#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "LevelPortal.generated.h"

UCLASS(Blueprintable)
class APortalPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    virtual bool InputKey(const FInputKeyEventArgs& Params) override;
    virtual void PlayerTick(float DeltaTime) override;
    AActor* GetAttackTarget() const { return AttackTarget.Get(); }

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    void MoveToCursor();
    void UpdateAttackApproach();
    TWeakObjectPtr<AActor> AttackTarget;
    TWeakObjectPtr<class USpringArmComponent> CameraArm;
    TSharedPtr<class SWidget> HeroHUD;
    FVector LastDestination = FVector::ZeroVector;
    float DesiredZoom = 1400.f;
    float NextMoveUpdate = 0.f;
    bool bMovingByClick = false;
};

UCLASS(Abstract, Blueprintable)
class ALevelPortal : public AActor
{
    GENERATED_BODY()

public:
    void Activate(APlayerController* Player);

protected:
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    void ShowConfirmation(APlayerController* Player);
    void CloseConfirmation();
    void Travel();
    TSharedPtr<class SWidget> Confirmation;
    bool bTravelling = false;
};
