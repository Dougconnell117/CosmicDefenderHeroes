#include "LevelPortal.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SSlider.h"
#include "Components/TextRenderComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Animation/AnimSequence.h"
#include "Materials/MaterialInterface.h"
#include "Kismet/GameplayStatics.h"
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
#include "NavMesh/NavMeshBoundsVolume.h"
#include "EngineUtils.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"

TSharedRef<SWidget> CreateHeroHUD(APortalPlayerController* Controller);
TSharedRef<SWidget> CreateCharacterSheet(APortalPlayerController* Controller);
TSharedRef<SWidget> CreateVendorPage(APortalPlayerController* Controller);
TSharedRef<SWidget> CreateBankPage(APortalPlayerController* Controller);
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
    if (UGameplayStatics::GetCurrentLevelName(this) == TEXT("MainBase"))
    {
        SpawnVendor();
        SpawnBank();
        if (auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
            for (TActorIterator<ANavMeshBoundsVolume> It(GetWorld()); It; ++It)
                Nav->OnNavigationBoundsUpdated(*It);
    }
    CameraArm = GetCharacter()->FindComponentByClass<USpringArmComponent>();
    if (CameraArm.IsValid())
    {
        CameraArm->bEnableCameraLag = false;
        CameraArm->bUsePawnControlRotation = false;
        CameraArm->SetUsingAbsoluteRotation(true);
        CameraArm->SetWorldRotation(FRotator(-50, 45, 0));
        DesiredZoom = CameraArm->TargetArmLength;
        NormalCameraTargetOffset = CameraArm->TargetOffset;
    }
    if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
    {
        HeroHUD = CreateHeroHUD(this);
        Viewport->AddViewportWidgetContent(HeroHUD.ToSharedRef());
    }
}

void APortalPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Roster) ToggleRoster();
    CloseBank();
    if (OptionsPage) ToggleOptions();
    CloseVendor();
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
    if (Roster) ToggleRoster();
    CloseBank();
    if (OptionsPage) ToggleOptions();
    CloseVendor();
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
                    [SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 20)).Text(FText::FromString(Combat->GetEquipment()->HeroName().ToString() + TEXT(" is knocked out")))]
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
    CloseBank();
    CloseVendor();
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

void APortalPlayerController::SpawnBank()
{
    auto* Actor = GetWorld()->SpawnActor<AStaticMeshActor>(FVector(-650,-730,70), FRotator::ZeroRotator);
    if (!Actor) return;
    Bank = Actor;
    auto* Body = Actor->GetStaticMeshComponent();
    Body->SetMobility(EComponentMobility::Movable);
    Body->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
    Body->SetWorldScale3D(FVector(1.1,1.5,1.4));
    Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Body->SetCollisionResponseToAllChannels(ECR_Ignore);
    Body->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    Body->SetCanEverAffectNavigation(false);
    auto* Label = NewObject<UTextRenderComponent>(Actor);
    Label->SetupAttachment(Body);
    Label->SetAbsolute(false,true,true);
    Label->SetRelativeLocation(FVector(0,0,70));
    Label->SetWorldRotation(FRotator(40,225,0));
    Label->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
    Label->SetWorldSize(26);
    Label->SetTextRenderColor(FColor(100,210,255));
    Label->SetText(FText::FromString(TEXT("Bank")));
    Label->RegisterComponent();
}

void APortalPlayerController::CloseBank()
{
    if (!BankPage) return;
    if (auto* Viewport = GetWorld()->GetGameViewport())
        Viewport->RemoveViewportWidgetContent(BankPage.ToSharedRef());
    BankPage.Reset();
}

void APortalPlayerController::SpawnVendor()
{
    auto* Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Characters/Blackstar/SM_Blackstar.SM_Blackstar"));
    if (!Mesh) return;
    FVector Location(-650, -450, 200);
    FHitResult Floor;
    if (GetWorld()->LineTraceSingleByChannel(Floor, Location + FVector(0,0,500), Location - FVector(0,0,500), ECC_WorldStatic))
        Location.Z = Floor.ImpactPoint.Z;
    auto* Actor = GetWorld()->SpawnActor<AStaticMeshActor>(Location, FRotator(0,135,0));
    if (!Actor) return;
    Vendor = Actor;
    auto* Body = Actor->GetStaticMeshComponent();
    Body->SetMobility(EComponentMobility::Movable);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetCanEverAffectNavigation(false);
    Body->SetStaticMesh(Mesh);
    Body->SetWorldScale3D(FVector(2));
    auto* ClickTarget = NewObject<UBoxComponent>(Actor);
    ClickTarget->SetupAttachment(Body);
    ClickTarget->SetRelativeLocation(FVector(0,0,48));
    ClickTarget->SetBoxExtent(FVector(24,18,48));
    ClickTarget->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    ClickTarget->SetCollisionResponseToAllChannels(ECR_Ignore);
    ClickTarget->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    ClickTarget->SetCanEverAffectNavigation(false);
    ClickTarget->RegisterComponent();
    auto* Comic = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Characters/Blackstar/M_BlackstarComic.M_BlackstarComic"));
    if (Comic) Body->SetMaterial(0, Comic);
    auto* Model = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Blackstar/SKM_Blackstar.SKM_Blackstar"));
    auto* Idle = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/Blackstar/A_StandingIdle.A_StandingIdle"));
    if (Model && Idle)
    {
        Body->SetVisibility(false);
        auto* Pose = NewObject<USkeletalMeshComponent>(Actor);
        Pose->SetupAttachment(Body);
        Pose->SetAbsolute(false, false, true);
        Pose->SetSkeletalMeshAsset(Model);
        const auto Bounds = Model->GetBounds();
        const float Scale = 190.f / (2.f * Bounds.BoxExtent.Z);
        Pose->SetWorldScale3D(FVector(Scale));
        Pose->SetRelativeLocation(FVector(0, 0, (Bounds.BoxExtent.Z - Bounds.Origin.Z) * Scale / 2.f));
        Pose->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Pose->SetCanEverAffectNavigation(false);
        Pose->SetMaterial(0, Comic ? Comic : Body->GetMaterial(0));
        Pose->RegisterComponent();
        Pose->PlayAnimation(Idle, true);
    }
    auto* Name = NewObject<UTextRenderComponent>(Actor);
    Name->SetupAttachment(Body);
    Name->SetAbsolute(false,true,true);
    Name->SetRelativeLocation(FVector(0,0,108));
    Name->SetWorldRotation(FRotator(40,225,0));
    Name->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
    Name->SetWorldSize(24);
    Name->SetTextRenderColor(FColor(255,195,70));
    Name->SetText(FText::FromString(TEXT("Gear Vendor")));
    Name->RegisterComponent();
}

void APortalPlayerController::UpdateVendor()
{
    if (BankPage && (!Bank.IsValid() || FVector::Dist2D(GetPawn()->GetActorLocation(), Bank->GetActorLocation()) > 300.f))
        CloseBank();
    const bool bNearby = Vendor.IsValid() && FVector::Dist2D(GetPawn()->GetActorLocation(), Vendor->GetActorLocation()) <= 300.f;
    if (!bNearby) CloseVendor();
}

void APortalPlayerController::CloseVendor()
{
    CloseDonation();
    if (!VendorPage) return;
    if (auto* Viewport = GetWorld()->GetGameViewport())
        Viewport->RemoveViewportWidgetContent(VendorPage.ToSharedRef());
    VendorPage.Reset();
}

void APortalPlayerController::CloseDonation()
{
    if (!DonationPrompt) return;
    if (auto* Viewport = GetWorld()->GetGameViewport())
        Viewport->RemoveViewportWidgetContent(DonationPrompt.ToSharedRef());
    DonationPrompt.Reset();
}

void APortalPlayerController::RequestDonation(int32 Index)
{
    auto* Gear = Combat->GetEquipment();
    if (!VendorPage || DonationPrompt || !Gear->GetBag().IsValidIndex(Index)) return;
    if (Gear->GetVendorProgress().IsMax()) return;
    const auto& Item = Gear->GetBag()[Index];
    if (!Gear->WarnOnSetDonation() || Item.SetName.IsNone())
    {
        Gear->Donate(Index);
        return;
    }
    auto* Viewport = GetWorld()->GetGameViewport();
    if (!Viewport) return;
    const int32 Revision = Gear->GetBagRevision();
    DonationPrompt = SNew(SBorder).HAlign(HAlign_Center).VAlign(VAlign_Center)
        .BorderBackgroundColor(FLinearColor(0,0,0,.65f))
        .OnMouseButtonDown_Lambda([](const FGeometry&,const FPointerEvent&) { return FReply::Handled(); })
        [
            SNew(SBorder).Padding(24).BorderBackgroundColor(FLinearColor(.015f,.025f,.04f))
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,12)
                [SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",18))
                    .ColorAndOpacity(FLinearColor(1,.5f,.08f)).Text(FText::FromString(TEXT("Donate set piece?")))]
                + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,8)
                [SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%s   •   +%d reputation"),*Item.GetName(),Item.BlingValue)))]
                + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,18)
                [SNew(STextBlock).Text(FText::FromString(TEXT("This donation is permanent.")))]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().Padding(4)
                    [SNew(SButton).IsFocusable(false).Text(FText::FromString(TEXT("Cancel")))
                        .OnClicked_Lambda([this] { CloseDonation(); return FReply::Handled(); })]
                    + SHorizontalBox::Slot().Padding(4)
                    [SNew(SButton).IsFocusable(false).Text(FText::FromString(TEXT("Donate")))
                        .OnClicked_Lambda([this,Index,Revision]
                        {
                            auto* Current = Combat->GetEquipment();
                            if (VendorPage && Current->GetBagRevision() == Revision) Current->Donate(Index);
                            CloseDonation();
                            return FReply::Handled();
                        })]
                ]
            ]
        ];
    Viewport->AddViewportWidgetContent(DonationPrompt.ToSharedRef(), 40);
}

TSharedRef<SWidget> APortalPlayerController::CreateBindingsPage()
{
    const TCHAR* Names[] = {TEXT("Action slot 1"), TEXT("Action slot 2"), TEXT("Action slot 3"),
        TEXT("Action slot 4"), TEXT("Action slot 5"), TEXT("Action slot 6"), TEXT("Travel power"),
        TEXT("Ultimate"), TEXT("Medkit"), TEXT("Powers"), TEXT("Character sheet")};
    auto Rows = SNew(SVerticalBox);
    Rows->AddSlot().AutoHeight().Padding(0,0,0,12)
        [SNew(STextBlock).Text(FText::FromString(TEXT("Keybindings"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",18))];
    for (int32 i = 0; i < UHeroCombat::BindingCount; ++i)
    {
        Rows->AddSlot().AutoHeight().Padding(0,2)
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
            [SNew(STextBlock).Text(FText::FromString(Names[i]))]
            + SHorizontalBox::Slot().FillWidth(1)
            [SNew(SButton).IsFocusable(false)
                .Text_Lambda([this,i] { return BindingToChange == i ? FText::FromString(TEXT("Press a key")) : Combat->GetBinding(i).GetDisplayName(); })
                .OnClicked_Lambda([this,i] { BindingToChange = i; return FReply::Handled(); })]
        ];
    }
    Rows->AddSlot().AutoHeight().Padding(0,10)
        [SNew(STextBlock).Text(FText::FromString(TEXT("Used keys swap assignments. Esc cancels a change.")))];
    Rows->AddSlot().AutoHeight()
    [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1)
        [SNew(SButton).IsFocusable(false).Text(FText::FromString(TEXT("Restore defaults")))
            .OnClicked_Lambda([this] { BindingToChange = INDEX_NONE; Combat->ResetBindings(); return FReply::Handled(); })]
        + SHorizontalBox::Slot().FillWidth(1)
        [SNew(SButton).IsFocusable(false).Text(FText::FromString(TEXT("Back")))
            .OnClicked_Lambda([this] { ToggleOptions(); ToggleOptions(); return FReply::Handled(); })]
    ];
    return SNew(SBorder).HAlign(HAlign_Center).VAlign(VAlign_Center).BorderBackgroundColor(FLinearColor(0,0,0,.55f))
        [SNew(SBorder).Padding(24).BorderBackgroundColor(FLinearColor(.02f,.03f,.05f))[Rows]];
}

void APortalPlayerController::ToggleOptions()
{
    auto* Viewport = GetWorld()->GetGameViewport();
    if (!Viewport) return;
    if (OptionsPage)
    {
        Viewport->RemoveViewportWidgetContent(OptionsPage.ToSharedRef());
        OptionsPage.Reset();
        BindingToChange = INDEX_NONE;
        bShowingBindings = false;
        return;
    }
    const TWeakObjectPtr<UHeroEquipment> Gear = Combat->GetEquipment();
    const auto TestLevel = MakeShared<int32>(Combat->GetLevel());
    OptionsPage = SNew(SBorder).HAlign(HAlign_Center).VAlign(VAlign_Center)
        .BorderBackgroundColor(FLinearColor(0,0,0,.55f))
        .OnMouseButtonDown_Lambda([](const FGeometry&,const FPointerEvent&) { return FReply::Handled(); })
        [
            SNew(SBorder).Padding(24).BorderBackgroundColor(FLinearColor(.02f,.03f,.05f))
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,16)
                [SNew(STextBlock).Text(FText::FromString(TEXT("Game options"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",18))]
                + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,12)
                [SNew(SButton).IsFocusable(false).Text(FText::FromString(TEXT("Keybindings")))
                    .OnClicked_Lambda([this]
                    {
                        ToggleOptions();
                        bShowingBindings = true;
                        OptionsPage = CreateBindingsPage();
                        GetWorld()->GetGameViewport()->AddViewportWidgetContent(OptionsPage.ToSharedRef(), 30);
                        return FReply::Handled();
                    })]
                + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,16)
                [
                    SNew(SCheckBox).IsFocusable(false)
                    .IsChecked(Gear->WarnOnSetDonation() ? ECheckBoxState::Checked : ECheckBoxState::Unchecked)
                    .OnCheckStateChanged_Lambda([Gear](ECheckBoxState State)
                    {
                        if (Gear.IsValid()) Gear->SetDonationWarning(State == ECheckBoxState::Checked);
                    })
                    [SNew(STextBlock).Text(FText::FromString(TEXT("Confirm set piece donations")))]
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,8)
                [
                    SNew(STextBlock).Text_Lambda([TestLevel]
                    {
                        return FText::FromString(FString::Printf(TEXT("Test level   %d / 60"), *TestLevel));
                    })
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,8)
                [
                    SNew(SSlider).MinValue(1).MaxValue(60).StepSize(1).MouseUsesStep(true)
                    .Value_Lambda([TestLevel] { return float(*TestLevel); })
                    .OnValueChanged_Lambda([TestLevel](float Value) { *TestLevel = FMath::RoundToInt(Value); })
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,8)
                [SNew(STextBlock).Text(FText::FromString(TEXT("Testing disables autosave until you restart the game.")))]
                + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,12)
                [
                    SNew(SButton).IsFocusable(false).Text(FText::FromString(TEXT("Apply test level")))
                    .OnClicked_Lambda([this,TestLevel]
                    {
                        if (Combat->CanEditPowers())
                        {
                            CloseVendor();
                            PendingLoot.Reset();
                            bMovingByClick = bResumeClick = false;
                            Combat->SetTestLevel(*TestLevel);
                            ToggleOptions();
                        }
                        return FReply::Handled();
                    })
                    .IsEnabled_Lambda([this] { return Combat->CanEditPowers(); })
                ]
                + SVerticalBox::Slot().AutoHeight()
                [SNew(SButton).IsFocusable(false).Text(FText::FromString(TEXT("Close  [Esc]")))
                    .OnClicked_Lambda([this] { ToggleOptions(); return FReply::Handled(); })]
            ]
        ];
    Viewport->AddViewportWidgetContent(OptionsPage.ToSharedRef(), 30);
}

void APortalPlayerController::ToggleRoster()
{
    auto* Viewport = GetWorld()->GetGameViewport();
    if (!Viewport) return;
    if (Roster)
    {
        Viewport->RemoveViewportWidgetContent(Roster.ToSharedRef());
        Roster.Reset();
        return;
    }
    if (!Combat->CanEditPowers()) return;
    CloseBank();
    CloseVendor();
    if (Powers) TogglePowers();
    if (CharacterSheet) ToggleCharacterSheet();
    StopMovement();
    PendingLoot.Reset();
    bMovingByClick = bResumeClick = false;
    auto Rows = SNew(SVerticalBox);
    Rows->AddSlot().AutoHeight().Padding(0,0,0,14)
        [SNew(STextBlock).Text(FText::FromString(TEXT("Roster"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",20))];
    auto Cards = SNew(SHorizontalBox);
    Rows->AddSlot().AutoHeight()[Cards];
    for (const auto Hero : {EHeroId::Roach,EHeroId::Hyper,EHeroId::Rose})
    {
        const bool bCurrent = Combat->GetEquipment()->GetHero() == Hero;
        const FString Name = Hero == EHeroId::Roach ? TEXT("Roach") : Hero == EHeroId::Hyper ? TEXT("Hyper") : TEXT("Rose");
        const FString Path = Hero == EHeroId::Roach ? TEXT("/Game/Characters/Roach/Gear/T_Helmet.T_Helmet")
            : FString::Printf(TEXT("/Game/Characters/%s/T_Portrait.T_Portrait"),*Name);
        auto Portrait = MakeShared<FSlateBrush>();
        auto Texture = MakeShared<TStrongObjectPtr<UTexture2D>>(LoadObject<UTexture2D>(nullptr,*Path));
        Portrait->SetResourceObject(Texture->Get());
        Portrait->DrawAs = ESlateBrushDrawType::Image;
        Cards->AddSlot().AutoWidth().Padding(4)
        [
            SNew(SButton).IsFocusable(false).ContentPadding(12)
            .OnClicked_Lambda([this,Hero]
            {
                ToggleRoster();
                if (Combat->GetEquipment()->GetHero() != Hero && Combat->CanEditPowers())
                {
                    Combat->SwitchHero(Hero);
                    auto* GameViewport = GetWorld()->GetGameViewport();
                    GameViewport->RemoveViewportWidgetContent(HeroHUD.ToSharedRef());
                    HeroHUD = CreateHeroHUD(this);
                    GameViewport->AddViewportWidgetContent(HeroHUD.ToSharedRef());
                }
                return FReply::Handled();
            })
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight()
                [SNew(SBox).WidthOverride(152).HeightOverride(152)
                    [SNew(SImage).Image_Lambda([Portrait,Texture]() -> const FSlateBrush*
                        { return Texture->IsValid() ? &Portrait.Get() : nullptr; })]]
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,8)
                [SNew(STextBlock).Text(FText::FromString(bCurrent ? Name + TEXT("   •   Active") : Name))]
            ]
        ];
    }
    Roster = SNew(SBorder).HAlign(HAlign_Center).VAlign(VAlign_Center)
        .BorderBackgroundColor(FLinearColor(0,0,0,.55f))
        [SNew(SBorder).Padding(24).BorderBackgroundColor(FLinearColor(.02f,.03f,.05f))[Rows]];
    Viewport->AddViewportWidgetContent(Roster.ToSharedRef(),30);
}

void APortalPlayerController::ToggleCharacterSheet()
{
    CloseBank();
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
    if (bShowingBindings && Params.Event != IE_Released)
    {
        if (Params.Event == IE_Pressed && !Params.Key.IsMouseButton())
        {
            if (BindingToChange != INDEX_NONE)
            {
                if (UHeroCombat::IsBindable(Params.Key)) Combat->SetBinding(BindingToChange, Params.Key);
                if (Params.Key == EKeys::Escape || UHeroCombat::IsBindable(Params.Key)) BindingToChange = INDEX_NONE;
            }
            else if (Params.Key == EKeys::Escape) { ToggleOptions(); ToggleOptions(); }
        }
        return true;
    }
    if (Combat->IsLanding()) return true;
    if (Params.Key == EKeys::T && !OptionsPage && !DonationPrompt)
    {
        if (Params.Event == IE_Pressed) ToggleRoster();
        return true;
    }
    if (Roster)
    {
        if (Params.Key == EKeys::Escape && Params.Event == IE_Pressed) ToggleRoster();
        return true;
    }
    if (Params.Key == Combat->GetBinding(UHeroCombat::PowersMenu))
    {
        if (Params.Event == IE_Pressed) TogglePowers();
        return true;
    }
    if (DonationPrompt && Params.Event != IE_Released)
    {
        if (Params.Key == EKeys::Escape && Params.Event == IE_Pressed) CloseDonation();
        return true;
    }
    if (Params.Key == EKeys::Escape)
    {
        if (BankPage)
        {
            if (Params.Event == IE_Pressed) CloseBank();
            return true;
        }
        if (Params.Event == IE_Pressed) ToggleOptions();
        return true;
    }
    if (OptionsPage && Params.Event != IE_Released) return true;
    if (Params.Key == Combat->GetBinding(UHeroCombat::SheetMenu))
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
    if (Params.Key == Combat->GetBinding(UHeroCombat::Travel) || Params.Key == Combat->GetBinding(UHeroCombat::Ultimate) || Ability >= EHeroAbility::Pursuit || (!Combat->IsRoach() && Ability >= EHeroAbility::Shield))
    {
        const auto Power = Params.Key == Combat->GetBinding(UHeroCombat::Travel) ? EHeroAbility::Run :
            Params.Key == Combat->GetBinding(UHeroCombat::Ultimate) ? EHeroAbility::Ultimate : Ability;
        if (Params.Event == IE_Released) Combat->ReleaseAbility(Power);
        else if (Params.Event == IE_Pressed || Params.Event == IE_DoubleClick)
        {
            FHitResult Hit;
            GetHitResultUnderCursor(ECC_Visibility, true, Hit);
            FVector Origin, Ray;
            if (DeprojectMousePositionToWorld(Origin,Ray) && !FMath::IsNearlyZero(Ray.Z))
                Combat->SetPowerAim(Origin + Ray * ((GetPawn()->GetActorLocation().Z - Origin.Z) / Ray.Z));
            if (Combat->CastPower(Power,Hit.GetActor()) && (Combat->IsOrbiting() || Combat->HasPowerTarget() || (!Combat->IsRoach() && (Power == EHeroAbility::Pursuit || Power == EHeroAbility::Heavy || Combat->IsCharging()))))
            {
                bMovingByClick = bResumeClick = false;
                PendingLoot.Reset();
            }
        }
        return true;
    }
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
    if ((Combat->IsCharging() || Combat->IsOrbiting()) && Params.Event != IE_Released) return true;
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
                Combat->SetMobileAim(false);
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
        if (Combat->IsHyper() && bPowerHeld && !Combat->IsDashing())
        {
            if (!Combat->CanShootMoving() || bShiftHeld) StopMovement();
            PendingLoot.Reset();
            bMovingByClick = bResumeClick = false;
            Combat->CancelAttack();
            FHitResult Aim;
            FVector Origin, Ray;
            if (DeprojectMousePositionToWorld(Origin, Ray) && !FMath::IsNearlyZero(Ray.Z))
                Aim.ImpactPoint = Origin + Ray * ((GetPawn()->GetActorLocation().Z - Origin.Z) / Ray.Z);
            else Aim.ImpactPoint = GetPawn()->GetActorLocation() + GetPawn()->GetActorForwardVector()*1000.f;
            Combat->AimStationary(Aim, Ability);
            Combat->SetMobileAim(Combat->CanShootMoving() && !bShiftHeld);
            return true;
        }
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
                if (Bank.IsValid() && Hit.GetActor() == Bank.Get())
                {
                    if (FVector::Dist2D(GetPawn()->GetActorLocation(), Bank->GetActorLocation()) > 300.f)
                        MoveToCursor();
                    else if (!BankPage)
                    {
                        Combat->CancelAttack();
                        StopMovement();
                        CloseVendor();
                        if (Powers) TogglePowers();
                        if (CharacterSheet) ToggleCharacterSheet();
                        BankPage = CreateBankPage(this);
                        GetWorld()->GetGameViewport()->AddViewportWidgetContent(BankPage.ToSharedRef(), 10);
                    }
                    return true;
                }
                if (Vendor.IsValid() && Hit.GetActor() == Vendor.Get())
                {
                    CloseBank();
                    if (FVector::Dist2D(GetPawn()->GetActorLocation(), Vendor->GetActorLocation()) <= 300.f)
                    {
                        Combat->CancelAttack();
                        StopMovement();
                        if (!CharacterSheet) ToggleCharacterSheet();
                        if (!VendorPage)
                        {
                            VendorPage = CreateVendorPage(this);
                            GetWorld()->GetGameViewport()->AddViewportWidgetContent(VendorPage.ToSharedRef(), 10);
                        }
                    }
                    else MoveToCursor();
                    return true;
                }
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
                Combat->SetMobileAim(Combat->CanShootMoving() && !bShiftHeld);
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
    if (CameraArm.IsValid() && !Combat->IsOrbiting())
        CameraArm->TargetArmLength = FMath::FInterpTo(CameraArm->TargetArmLength, DesiredZoom, DeltaTime, 10.f);
    if (!GetCharacter() || !IsLocalController() || Combat->GetHealth() <= 0.f)
    {
        return;
    }
    UpdateVendor();
    if (bResumeClick && !Combat->IsDashing())
    {
        bResumeClick = false;
        FHitResult Hit;
        const EHeroAbility Held = bPowerHeld ? EHeroAbility::PowerPunch : Combat->AbilityForKey(EKeys::LeftMouseButton);
        if (Combat->IsHyper() && bPowerHeld)
        {
            FVector Origin, Ray;
            if (DeprojectMousePositionToWorld(Origin, Ray) && !FMath::IsNearlyZero(Ray.Z))
            {
                Hit.ImpactPoint = Origin + Ray * ((GetPawn()->GetActorLocation().Z - Origin.Z) / Ray.Z);
                Combat->AimStationary(Hit, Held);
                Combat->SetMobileAim(Combat->CanShootMoving() && !bShiftHeld);
            }
        }
        else if ((bLeftHeld || bPowerHeld) && GetHitResultUnderCursor(ECC_Visibility, true, Hit) && bShiftHeld)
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
    if (!Combat->IsRoach() && !Combat->IsStationary())
    {
        FVector Origin, Ray;
        if (DeprojectMousePositionToWorld(Origin,Ray) && !FMath::IsNearlyZero(Ray.Z))
            Combat->SetPowerAim(Origin + Ray * ((GetPawn()->GetActorLocation().Z - Origin.Z) / Ray.Z));
    }
    if (Combat->IsStationary())
    {
        FHitResult Hit;
        if (Combat->IsHyper())
        {
            FVector Origin, Ray;
            if (DeprojectMousePositionToWorld(Origin, Ray) && !FMath::IsNearlyZero(Ray.Z))
            {
                Hit.ImpactPoint = Origin + Ray * ((GetPawn()->GetActorLocation().Z - Origin.Z) / Ray.Z);
                Combat->AimStationary(Hit, EHeroAbility::Empty);
            }
        }
        else if (GetHitResultUnderCursor(ECC_Visibility, true, Hit))
        {
            Combat->AimStationary(Hit, EHeroAbility::Empty);
        }
    }
    const bool bFollowingEnemy = bLeftHeld && !bShiftHeld && !Combat->IsStationary() && Combat->GetTarget();
    Combat->Update(DeltaTime);
    if (CameraArm.IsValid())
    {
        // TargetOffset is world-space. Cancel the orbit displacement after combat moves Roach.
        CameraArm->TargetOffset = NormalCameraTargetOffset;
        if (Combat->IsOrbiting())
            CameraArm->TargetOffset += Combat->GetStormCenter() - GetCharacter()->GetActorLocation();
    }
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
