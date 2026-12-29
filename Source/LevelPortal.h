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

private:
    bool bPortalClick = false;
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
