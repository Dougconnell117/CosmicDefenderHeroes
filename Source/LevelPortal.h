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
    APortalPlayerController();
    virtual bool InputKey(const FInputKeyEventArgs& Params) override;
    virtual void PlayerTick(float DeltaTime) override;
    class UHeroCombat* GetCombat() const { return Combat; }
    bool IsSheetOpen() const { return CharacterSheet.IsValid(); }
    bool IsVendorOpen() const { return VendorPage.IsValid(); }
    void CloseVendor();
    void CloseBank();
    void RequestDonation(int32 Index);
    void CloseDonation();
    void ToggleOptions();
    void ToggleCharacterSheet();
    void TogglePowers();
    void ToggleRoster();
    void ShowRespawn();

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    void MoveToCursor();
    void SpawnVendor();
    void SpawnBank();
    TWeakObjectPtr<AActor> Bank;
    TSharedPtr<class SWidget> BankPage;
    void UpdateVendor();
    TWeakObjectPtr<AActor> Vendor;
    TSharedPtr<class SWidget> VendorPage;
    TSharedPtr<class SWidget> DonationPrompt;
    TSharedPtr<class SWidget> OptionsPage;
    int32 BindingToChange = INDEX_NONE;
    bool bShowingBindings = false;
    TSharedRef<class SWidget> CreateBindingsPage();
    UPROPERTY()
    TObjectPtr<class UHeroCombat> Combat;
    TWeakObjectPtr<class USpringArmComponent> CameraArm;
    FVector NormalCameraTargetOffset = FVector::ZeroVector;
    TSharedPtr<class SWidget> HeroHUD;
    TSharedPtr<class SWidget> CharacterSheet;
    TSharedPtr<class SWidget> Powers;
    TSharedPtr<class SWidget> Roster;
    TSharedPtr<class SWidget> RespawnPrompt;
    FTransform RespawnPoint;
    float RespawnAt = 0.f;
    void ConfirmRespawn();
    TWeakObjectPtr<class ATrainingLoot> PendingLoot;
    FVector LastDestination = FVector::ZeroVector;
    float DesiredZoom = 1400.f;
    float NextMoveUpdate = 0.f;
    bool bMovingByClick = false;
    bool bLeftHeld = false;
    bool bPowerHeld = false;
    bool bShiftHeld = false;
    bool bResumeClick = false;
};

UCLASS(Abstract, Blueprintable)
class ALevelPortal : public AActor
{
    GENERATED_BODY()

public:
    void Activate(APlayerController* Player);
    void SpawnBossExit(const FVector& Location);

protected:
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    void ShowConfirmation(APlayerController* Player);
    void CloseConfirmation();
    void Travel();
    TSharedPtr<class SWidget> Confirmation;
    bool bTravelling = false;
};
