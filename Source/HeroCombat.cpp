#include "HeroCombat.h"
#include "HeroEquipment.h"
#include "Engine/LocalPlayer.h"
#include "TrainingEncounter.h"
#include "LevelPortal.h"
#include "EngineUtils.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Misc/ConfigCacheIni.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    const FVector PracticeCenter(3000, 0, 0);
    const FVector MovingCenter(4900, 0, 0);
    constexpr float PracticeHalfSize = 800.f;
}

ATrainingTarget::ATrainingTarget()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    Tags.Add(TEXT("Enemy"));
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    Visual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Target"));
    Visual->SetupAttachment(RootComponent);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder"));
    Visual->SetStaticMesh(Cylinder.Object);
    Visual->SetRelativeScale3D(FVector(0.95, 0.95, 1.85));
    Visual->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Visual->SetCollisionResponseToAllChannels(ECR_Ignore);
    Visual->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    Visual->SetCanEverAffectNavigation(false);
    Visual->SetGenerateOverlapEvents(false);
    Manny = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("PracticeManny"));
    Manny->SetupAttachment(RootComponent);
    Manny->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Manny->SetRelativeLocation(FVector(0, 0, -93));
    Manny->SetVisibility(false);
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> Mesh(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Idle(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle"));
    Manny->SetSkeletalMesh(Mesh.Object);
    Manny->SetAnimationMode(EAnimationMode::AnimationSingleNode);
    Manny->SetAnimation(Idle.Object);
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Walk(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd"));
    WalkClip = Walk.Object;
}

void ATrainingTarget::MakePracticeTarget()
{
    bPracticeTarget = true;
    Visual->SetVisibility(false);
    Manny->SetVisibility(true);
    Manny->Play(true);
}

float ATrainingTarget::TakeDamage(float Amount, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer)
{
    if (Health <= 0.f || Amount <= 0.f)
    {
        return 0.f;
    }
    const float Applied = bPracticeTarget ? Amount : FMath::Min(Amount, Health);
    if (!bPracticeTarget) Health -= Applied;
    LastDamage = Applied;
    DamageUntil = GetWorld()->TimeSeconds + 0.5f;
    if (bPracticeTarget)
        return Super::TakeDamage(Applied, Event, EventInstigator, Causer);
    if (Health == 0.f)
    {
        SetActorHiddenInGame(true);
        SetActorEnableCollision(false);
        GetWorldTimerManager().SetTimer(ResetTimer, this, &ATrainingTarget::ResetTarget, 3.f);
    }
    else
    {
        HitTime = 0.2f;
        SetActorTickEnabled(true);
    }
    Super::TakeDamage(Applied, Event, EventInstigator, Causer);
    return Applied;
}

void ATrainingTarget::SetPracticeMovement(int32 Route)
{
    PracticeRoute = Route;
    RouteOrigin = GetActorLocation();
    if (Route < 4)
    {
        Manny->PlayAnimation(WalkClip, true);
    }
    SetActorTickEnabled(true);
}

void ATrainingTarget::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (PracticeRoute != INDEX_NONE)
    {
        RouteTime += DeltaSeconds;
        if (PracticeRoute == 4)
        {
            const float Side = FMath::FloorToInt(RouteTime / 12.f) % 2 ? 1.f : -1.f;
            SetActorLocation(RouteOrigin + FVector(0, Side * 440.f, 0));
        }
        else
        {
            const float Angle = RouteTime * .85f + PracticeRoute * PI / 2.f;
            SetActorLocation(RouteOrigin + FVector(185.f * FMath::Cos(Angle),185.f * FMath::Sin(Angle),0));
            SetActorRotation(FRotator(0,FMath::RadiansToDegrees(Angle) + 90.f,0));
        }
        return;
    }
    HitTime = FMath::Max(0.f, HitTime - DeltaSeconds);
    Visual->SetRelativeRotation(FRotator(12.f * FMath::Sin(HitTime * PI / 0.2f), 0, 0));
    if (HitTime == 0.f)
    {
        SetActorTickEnabled(false);
    }
}

void ATrainingTarget::ResetTarget()
{
    Health = MaxHealth;
    SetActorHiddenInGame(false);
    SetActorEnableCollision(true);
}

UHeroCombat::UHeroCombat()
{
    LoadHeroAssets();
    static ConstructorHelpers::FObjectFinder<UAnimSequence> First(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Second(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_02"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Third(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_03"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Charged(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_ChargedAttack"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> DashAnimation(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jump/MM_Dash"));
    Attacks = {First.Object, Second.Object, Third.Object};
    PunchClip = Charged.Object;
    DashClip = DashAnimation.Object;
    static ConstructorHelpers::FObjectFinder<UTexture2D> BasicArt(TEXT("/Game/Characters/Roach/Icons/T_BasicPunch"));
    static ConstructorHelpers::FObjectFinder<UTexture2D> PunchArt(TEXT("/Game/Characters/Roach/Icons/T_PowerPunch"));
    static ConstructorHelpers::FObjectFinder<UTexture2D> ShieldArt(TEXT("/Game/Characters/Roach/Icons/T_Shield"));
    static ConstructorHelpers::FObjectFinder<UTexture2D> DashArt(TEXT("/Game/Characters/Roach/Icons/T_Dash"));
    BasicIcon = BasicArt.Object;
    PunchIcon = PunchArt.Object;
    ShieldIcon = ShieldArt.Object;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShieldSurface(TEXT("/Game/Characters/Roach/M_RoachShield"));
    ShieldMesh = Sphere.Object;
    ShieldMaterial = ShieldSurface.Object;
    DashIcon = DashArt.Object;
    static ConstructorHelpers::FObjectFinder<UAnimSequence> RoseHold(TEXT("/Game/Characters/Rose/A_RoseDoubleBlastHold"));
    RoseDoubleBlastHold = RoseHold.Object;
    static ConstructorHelpers::FObjectFinder<UTexture2D> DashPunchArt(TEXT("/Game/Characters/Roach/Icons/T_DashPunch"));
    static ConstructorHelpers::FObjectFinder<UTexture2D> RecoveryArt(TEXT("/Game/Characters/Roach/Icons/T_EnergyRecovery"));
    DashPunchIcon = DashPunchArt.Object;
    RecoveryIcon = RecoveryArt.Object;
    const auto LoadIcon = [](const TCHAR* Name)
    {
        const FString Asset = FString(Name).Replace(TEXT(" "), TEXT(""));
        const FString Path = FString::Printf(TEXT("/Game/Characters/Roach/Icons/T_%s"), *Asset);
        ConstructorHelpers::FObjectFinderOptional<UTexture2D> Art(*Path);
        return Art.Get();
    };
    for (int32 Index = int32(EHeroAbility::Pursuit); Index < int32(EHeroAbility::Count); ++Index)
        PowerIcons.Add(LoadIcon(Power(EHeroAbility(Index)).Name));
    for (int32 Index = 0; Index < 15; ++Index)
        TalentIcons.Add(LoadIcon(Talent(ERoachTalent(Index)).Name));
    for (int32 Index = 1; Index <= 18; ++Index)
    {
        const FString Path = FString::Printf(TEXT("/Game/Characters/Rose/Icons/T_RosePower_%02d"), Index);
        RosePowerIcons.Add(ConstructorHelpers::FObjectFinderOptional<UTexture2D>(*Path).Get());
    }
    for (int32 Index = 1; Index <= 15; ++Index)
    {
        const FString Path = FString::Printf(TEXT("/Game/Characters/Rose/Icons/T_RoseTalent_%02d"), Index);
        RoseTalentIcons.Add(ConstructorHelpers::FObjectFinderOptional<UTexture2D>(*Path).Get());
    }
}

UTexture2D* UHeroCombat::GetSlotIcon(const FHeroSlot& Slot) const
{
    if (IsRose())
    {
        // Rose uses the shared hand-painted icon language until her bespoke art pass lands.
        static const EHeroAbility RoseIconMap[] = {
            EHeroAbility::Basic, EHeroAbility::PowerPunch, EHeroAbility::Dash,
            EHeroAbility::Shield, EHeroAbility::DashPunch, EHeroAbility::EnergyRecovery,
            EHeroAbility::Pursuit, EHeroAbility::Storm, EHeroAbility::Rebound,
            EHeroAbility::Frenzy, EHeroAbility::Relentless, EHeroAbility::Heavy,
            EHeroAbility::Challenge, EHeroAbility::Payback, EHeroAbility::Storm,
            EHeroAbility::Storm, EHeroAbility::Storm, EHeroAbility::Ultimate
        };
        const int32 Index = FMath::Clamp(int32(Slot.Ability), 0, UE_ARRAY_COUNT(RoseIconMap)-1);
        const EHeroAbility Source = RoseIconMap[Index];
        if (Source == EHeroAbility::Basic) return BasicIcon;
        if (Source == EHeroAbility::PowerPunch) return PunchIcon;
        if (Source == EHeroAbility::Dash) return DashIcon;
        if (Source == EHeroAbility::Shield) return ShieldIcon;
        if (Source == EHeroAbility::DashPunch) return DashPunchIcon;
        if (Source == EHeroAbility::EnergyRecovery) return RecoveryIcon;
        const int32 PowerIndex = int32(Source) - int32(EHeroAbility::Pursuit);
        return RosePowerIcons.IsValidIndex(PowerIndex) ? RosePowerIcons[PowerIndex].Get() : nullptr;
    }
    if (IsHyper())
    {
        if (Slot.Ability == EHeroAbility::Basic) return HyperPowerIcons[0];
        if (Slot.Ability == EHeroAbility::PowerPunch) return HyperPowerIcons[1];
        if (Slot.Ability == EHeroAbility::Dash) return HyperPowerIcons[2];
        return nullptr;
    }
    switch (Slot.Ability)
    {
        case EHeroAbility::Basic: return BasicIcon;
        case EHeroAbility::PowerPunch: return PunchIcon;
        case EHeroAbility::Dash: return DashIcon;
        case EHeroAbility::Shield: return ShieldIcon;
        case EHeroAbility::DashPunch: return DashPunchIcon;
        case EHeroAbility::EnergyRecovery: return RecoveryIcon;
        case EHeroAbility::Empty: return nullptr;
        default:
            const int32 Index = int32(Slot.Ability) - int32(EHeroAbility::Pursuit);
            return PowerIcons.IsValidIndex(Index) ? PowerIcons[Index].Get() : nullptr;
    }
}

UTexture2D* UHeroCombat::GetTalentIcon(int32 Index) const
{
    if (IsRose())
    {
        // Reuse the readable silhouette set for Rose talents; each talent still has its own slot.
        static const int32 RoseTalentMap[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14 };
        const int32 Source = RoseTalentMap[FMath::Clamp(Index, 0, UE_ARRAY_COUNT(RoseTalentMap)-1)];
        return RoseTalentIcons.IsValidIndex(Source) ? RoseTalentIcons[Source].Get() : nullptr;
    }
    return TalentIcons.IsValidIndex(Index) ? TalentIcons[Index].Get() : nullptr;
}

void UHeroCombat::SpawnPracticeRoom()
{
    bHasPracticeRoom = true;
    for (int32 Index = 0; Index < 8; ++Index)
    {
        const FVector Offset = FRotator(0, Index * 45, 0).Vector() * 400.f;
        const FVector Position = PracticeCenter + Offset + FVector(0, 0, 95);
        if (auto* Dummy = GetWorld()->SpawnActor<ATrainingTarget>(Position, (-Offset).Rotation()))
            Dummy->MakePracticeTarget();
    }
    for (int32 Index = 0; Index < 5; ++Index)
    {
        const FVector Offset = Index == 4 ? FVector::ZeroVector :
            FVector(Index < 2 ? -420 : 420, Index % 2 ? 400 : -400, 0);
        if (auto* Dummy = GetWorld()->SpawnActor<ATrainingTarget>(MovingCenter + Offset + FVector(0,0,95), FRotator::ZeroRotator))
        {
            Dummy->MakePracticeTarget();
            Dummy->SetPracticeMovement(Index);
        }
    }
}

void UHeroCombat::UpdatePracticeRoom()
{
    const FVector Offset = Controller->GetCharacter()->GetActorLocation() - PracticeCenter;
    const bool bInside = Offset.X >= -PracticeHalfSize && Offset.X <= MovingCenter.X - PracticeCenter.X + PracticeHalfSize
        && FMath::Abs(Offset.Y) <= PracticeHalfSize;
    if (bInside == bInPractice || IsStormActive() || IsDashing() || IsUltimateActive()) return;
    CancelAttack();
    bFrenzy = false;
    RunStart = -1.f;
    if (PracticeSlots.IsEmpty())
    {
        PracticeSlots = GetDefault<UHeroCombat>()->Slots;
        ApplyBindings(false);
        if (!IsRoach()) FillHeroSlots(PracticeSlots);
        else
        {
        PracticeSlots[2].Ability = EHeroAbility::Shield;
        PracticeSlots[3].Ability = EHeroAbility::DashPunch;
        PracticeSlots[4].Ability = EHeroAbility::EnergyRecovery;
        PracticeSlots[5].Ability = EHeroAbility::Storm;
        PracticeSlots[6].Ability = EHeroAbility::Frenzy;
        }
    }
    Swap(Slots, PracticeSlots);
    bInPractice = bInside;
}

namespace
{
    constexpr const TCHAR* BindingSection = TEXT("CosmicDefenderHeroes.Keybindings");
    const TCHAR* BindingNames[] = {TEXT("Slot1"), TEXT("Slot2"), TEXT("Slot3"), TEXT("Slot4"), TEXT("Slot5"),
        TEXT("Slot6"), TEXT("Travel"), TEXT("Ultimate"), TEXT("Medkit"), TEXT("Powers"), TEXT("Character")};
}

bool UHeroCombat::IsBindable(FKey Key)
{
    return Key.IsValid() && Key != EKeys::T && !Key.IsMouseButton() && !Key.IsGamepadKey() && !Key.IsModifierKey()
        && !Key.IsAxis1D() && !Key.IsAxis2D() && !Key.IsAxis3D() && Key != EKeys::Escape
        && Key != EKeys::Enter && Key != EKeys::F8 && Key != EKeys::Tilde;
}

void UHeroCombat::LoadBindings()
{
    const auto& Defaults = GetDefault<UHeroCombat>()->Slots;
    for (int32 i = SlotA; i <= SlotH; ++i) Bindings[i] = Defaults[i + 1].Key;
    Bindings[Travel] = EKeys::E;
    Bindings[Ultimate] = EKeys::U;
    Bindings[Medkit] = MedkitKey;
    Bindings[PowersMenu] = EKeys::P;
    Bindings[SheetMenu] = EKeys::C;
    for (int32 i = 0; i < BindingCount; ++i)
    {
        FString Name;
        if (!GConfig->GetString(BindingSection, BindingNames[i], Name, GGameUserSettingsIni)) continue;
        const FKey Key{FName(*Name)};
        if (!IsBindable(Key)) continue;
        for (int32 j = 0; j < BindingCount; ++j)
            if (Bindings[j] == Key) Swap(Bindings[i], Bindings[j]);
        Bindings[i] = Key;
    }
    ApplyBindings(false);
}

void UHeroCombat::ApplyBindings(bool bSave)
{
    for (int32 i = SlotA; i <= SlotH; ++i)
    {
        if (Slots.IsValidIndex(i + 1)) Slots[i + 1].Key = Bindings[i];
        if (PracticeSlots.IsValidIndex(i + 1)) PracticeSlots[i + 1].Key = Bindings[i];
    }
    if (!bSave) return;
    for (int32 i = 0; i < BindingCount; ++i)
        GConfig->SetString(BindingSection, BindingNames[i], *Bindings[i].ToString(), GGameUserSettingsIni);
    GConfig->Flush(false, GGameUserSettingsIni);
}

void UHeroCombat::SetBinding(int32 Index, FKey Key)
{
    if (Index < 0 || Index >= BindingCount || !IsBindable(Key)) return;
    for (int32 i = 0; i < BindingCount; ++i)
        if (Bindings[i] == Key) Swap(Bindings[i], Bindings[Index]);
    Bindings[Index] = Key;
    ApplyBindings(true);
}

void UHeroCombat::ResetBindings()
{
    GConfig->EmptySection(BindingSection, GGameUserSettingsIni);
    LoadBindings();
    GConfig->Flush(false, GGameUserSettingsIni);
}

void UHeroCombat::Initialize(APortalPlayerController* Owner)
{
    LoadBindings();
    Controller = Owner;
    Equipment = Owner->GetLocalPlayer()->GetSubsystem<UHeroEquipment>();
    OriginalAnimClass = Owner->GetCharacter()->GetMesh()->GetAnimClass();
    RoachMesh = Owner->GetCharacter()->GetMesh()->GetSkeletalMeshAsset();
    MeshOffset = Owner->GetCharacter()->GetMesh()->GetRelativeLocation();
    OriginalMeshScale = Owner->GetCharacter()->GetMesh()->GetRelativeScale3D();
    ApplyHeroModel();
    ReloadProgress();
    if (UGameplayStatics::GetCurrentLevelName(this) == TEXT("MainBase"))
    {
        const FVector Position = Owner->GetCharacter()->GetActorLocation() + FVector(0, 220, 0);
        SpawnPracticeRoom();
        if (auto* Terminal = GetWorld()->SpawnActor<AQuestTerminal>(Position, FRotator(0, 225, 0)))
            Terminal->Refresh(*Equipment);
    }
    Health = GetMaxHealth();
    Energy = GetMaxEnergy();
    if (ShieldMaterial)
    {
        ShieldMaterial->CacheShaders();
        ShieldGlow = UMaterialInstanceDynamic::Create(ShieldMaterial, this);
    }
    MaxDashCharges = FMath::Max(1, MaxDashCharges);
    DashRechargeSeconds = FMath::Max(0.01f, DashRechargeSeconds);
    DashCharges = MaxDashCharges;
    Controller->GetCharacter()->OnTakeAnyDamage.AddDynamic(this, &UHeroCombat::OnHeroDamaged);
    RestoreLoadout();
    if (UGameplayStatics::GetCurrentLevelName(this) == TEXT("TrainingRoom"))
    {
        if (FParse::Param(FCommandLine::Get(), TEXT("RoachLevel60")))
            SetTestLevel(60);

        bCombatPreview = FParse::Param(FCommandLine::Get(), TEXT("CombatPreview"));
        if (IsRoach() && bCombatPreview && Level < DashPunchLevel)
        {
            for (auto& Slot : Slots)
            {
                if (Slot.Ability != EHeroAbility::Empty) continue;
                Slot.Ability = EHeroAbility::DashPunch;
                UE_LOG(LogTemp, Display, TEXT("Combat preview: Dash Punch assigned to %s"), *Slot.Key.ToString());
                break;
            }
        }
        GetWorld()->SpawnActor<ATrainingTarget>(FVector(-1820, 350, 93), FRotator::ZeroRotator);
        if (IsRoach() && bCombatPreview && Level < RecoveryLevel)
        {
            for (auto& Slot : Slots)
            {
                if (Slot.Ability != EHeroAbility::Empty) continue;
                Slot.Ability = EHeroAbility::EnergyRecovery;
                UE_LOG(LogTemp, Display, TEXT("Combat preview: Energy Recovery assigned to %s"), *Slot.Key.ToString());
                break;
            }
        }
        ATrainingKnight::SpawnEncounter(Controller);
        if (bCombatPreview && FParse::Param(FCommandLine::Get(), TEXT("KitChecks")))
        {
            FTimerHandle TestTimer;
            GetWorld()->GetTimerManager().SetTimer(TestTimer,this,&UHeroCombat::RunKitChecks,8.f,false);
        }
    }
}

void UHeroCombat::UnlockShield()
{
    for (FHeroSlot& Slot : Slots)
        if (Slot.Key == GetBinding(SlotS) && Slot.Ability == EHeroAbility::Empty) Slot.Ability = EHeroAbility::Shield;
}

bool UHeroCombat::CanEditPowers() const
{
    if (Health <= 0 || IsLanding() || MovePower != EHeroAbility::Empty || IsStormActive() || IsUltimateActive() || bFrenzy || PendingPower != EHeroAbility::Empty || IsAttacking() || IsDashing() || IsCharging() || (GetTarget() && !bInPractice)) return false;
    for (TActorIterator<ATrainingKnight> It(GetWorld()); It; ++It)
        if (It->IsEngaged()) return false;
    return true;
}

void UHeroCombat::AssignPower(EHeroAbility Ability, int32 Destination)
{
    if (!CanEditPowers() || !IsUnlocked(Ability) || Ability == EHeroAbility::Run || Ability == EHeroAbility::Ultimate) return;
    if (IsRoach() && Ability == EHeroAbility::DashPunch && !HasDashPunch()) return;
    if (IsRoach() && Ability == EHeroAbility::EnergyRecovery && !HasRecovery()) return;
    const int32 Source = Slots.IndexOfByPredicate([Ability](const FHeroSlot& Slot) { return Slot.Ability == Ability; });
    if (Slots.IsValidIndex(Destination))
    {
        if (Slots.IsValidIndex(Source)) Swap(Slots[Source].Ability, Slots[Destination].Ability);
        else Slots[Destination].Ability = Ability;
    }
    else if (Slots.IsValidIndex(Source)) Slots[Source].Ability = EHeroAbility::Empty;
    else return;
    if (bInPractice) return;
    Equipment->Loadout.Reset();
    for (const FHeroSlot& Slot : Slots) Equipment->Loadout.Add(uint8(Slot.Ability));
    Equipment->SaveProgress();
}

EHeroAbility UHeroCombat::AbilityForKey(FKey Key) const
{
    for (const FHeroSlot& Slot : Slots)
    {
        if (Slot.Key == Key)
        {
            return Slot.Ability;
        }
    }
    return EHeroAbility::Empty;
}

float UHeroCombat::GetMedkitCooldown() const
{
    return FMath::Max(0.f, MedkitReady - GetWorld()->TimeSeconds);
}

void UHeroCombat::RecoverEnergy()
{
    const bool bHeal = HasTalent(ERoachTalent::ReinforcedRecovery) && !IsUltimateActive();
    if (!HasRecovery() || Health <= 0.f || (Energy >= GetMaxEnergy() && (!bHeal || Health >= GetMaxHealth())) || IsCharging() || IsDashing()
        || GetCooldownSeconds(EHeroAbility::EnergyRecovery) > 0.f) return;
    Energy = FMath::Min(GetMaxEnergy(), Energy + 150.f);
    RecoveryReady = GetWorld()->TimeSeconds + 12.f;
    if (bHeal)
    {
        RecoveryHeals = 5;
        RecoveryHealTick = GetWorld()->TimeSeconds + 1.f;
    }
}

void UHeroCombat::UseMedkit()
{
    if ((IsRoach() && IsUltimateActive()) || Health <= 0.f || Health >= GetMaxHealth() || GetMedkitCooldown() > 0.f) return;
    const bool bMedic = IsRose() && HasChoice(5);
    Health = FMath::Min(GetMaxHealth(), Health + GetMaxHealth() * (MedkitHealFraction + (bMedic ? .1f : 0.f)));
    if (bMedic) MedkitGuardEnd = GetWorld()->TimeSeconds + 4.f;
    MedkitReady = GetWorld()->TimeSeconds + MedkitCooldown;
}

void UHeroCombat::ActivateShield()
{
    if (!IsUnlocked(EHeroAbility::Shield) || Health <= 0.f || GetCooldownSeconds(EHeroAbility::Shield) > 0.f) return;
    const float Now = GetWorld()->TimeSeconds;
    ShieldReady = Now + ShieldCooldown;
    if (HasTalent(ERoachTalent::HardenedShell)) HardenedEnd = Now + 3.f;
    ApplyShield(GetShieldCapacity(), ShieldDuration);
}

void UHeroCombat::ApplyShield(float Capacity, float Duration)
{
    bOverflowShield = false;
    ShieldPoints = Capacity;
    ShieldDurationActive = Duration;
    ShieldExpires = GetWorld()->TimeSeconds + Duration;
    KineticEnergy = 0.f;
    if (!ShieldShell && ShieldMesh && ShieldGlow)
    {
        ACharacter* Hero = Controller->GetCharacter();
        ShieldShell = NewObject<UStaticMeshComponent>(Hero);
        ShieldShell->SetupAttachment(Hero->GetRootComponent());
        ShieldShell->SetStaticMesh(ShieldMesh);
        ShieldShell->SetCollisionProfileName(TEXT("NoCollision"));
        ShieldShell->SetCollisionResponseToAllChannels(ECR_Ignore);
        ShieldShell->SetGenerateOverlapEvents(false);
        ShieldShell->SetCanEverAffectNavigation(false);
        ShieldShell->SetCastShadow(false);
        ShieldShell->SetRelativeLocation(FVector(0, 0, 8));
        ShieldShell->SetRelativeScale3D(FVector(1.65, 1.55, 2.3));
        ShieldShell->SetMaterial(0, ShieldGlow);
        ShieldShell->RegisterComponent();
    }
    if (ShieldShell && ShieldGlow)
    {
        ShieldGlow->SetScalarParameterValue(TEXT("Glow"), 1.f);
        ShieldShell->SetVisibility(!IsOrbiting());
    }
}

float UHeroCombat::GetShieldPoints() const
{
    return GetWorld()->TimeSeconds < ShieldExpires ? ShieldPoints : 0.f;
}

void UHeroCombat::OnHeroDamaged(AActor*, float Damage, const UDamageType* Type, AController*, AActor* Causer)
{
    if (Health <= 0.f || Damage <= 0.f) return;
    if (IsRoach() && IsUltimateActive())
    {
        StoredDamage += Damage;
        if (IsValid(Causer)) Attackers.Add(Causer);
    }
    if (IsOrbiting() || HasDecoy()) return;
    if (IsRose()) HandleCounterforce();
    if (GetWorld()->TimeSeconds < HardenedEnd) Damage *= .8f;
    const bool bShielded = GetShieldPoints() > 0.f;
    if (!bShielded || !Equipment->ShieldFirst())
    {
        if (FMath::FRand() < GetDodgeChance()) { HandleDodge(Causer); return; }
        Damage *= 1.f - GetDamageReduction();
        if (FMath::FRand() < Equipment->RatingFraction(EHeroStat::DeflectRating))
        {
            Damage *= 0.5f;
            if (IsValid(Causer) && Causer->ActorHasTag(TEXT("Enemy")))
                HitEnemy(Causer, 0.f, EHeroAbility::Empty, Damage);
        }
    }
    if (bShielded)
    {
        const bool bPoison = Type && Type->IsA<URoachPoisonDamage>();
        // The breaking hit is fully absorbed. Only later hits can reach health.
        PaybackDamage = FMath::Min(GetShieldCapacity(), PaybackDamage + Damage);
        if (HasTalent(ERoachTalent::KineticReturn))
        {
            const float Restore = FMath::Min(100.f - KineticEnergy, Damage * .5f);
            KineticEnergy += Restore;
            Energy = FMath::Min(GetMaxEnergy(), Energy + Restore);
        }
        ShieldPoints = FMath::Max(0.f, ShieldPoints - Damage * (bPoison ? 0.5f : 1.f));
        if (ShieldPoints == 0.f && HasTalent(ERoachTalent::Counterattack)) bCounterattack = true;
        if (ShieldPoints == 0.f && ShieldShell) ShieldShell->SetVisibility(false);
        return;
    }
    Health = FMath::Clamp(Health - Damage, IsRoach() && IsUltimateActive() ? 1.f : 0.f, GetMaxHealth());
    if (Health == 0.f)
    {
        CancelAttack();
        Controller->StopMovement();
        ResetPowers();
        DashRemaining = 0.f;
        ChargeStart = -1.f;
        DashPunchDamage = 0.f;
        DashHits.Reset();
        DashMontage = nullptr;
        WaveEnd = 0.f;
        auto* Hero = Controller->GetCharacter();
        auto* Mesh = Hero->GetMesh();
        Hero->GetCharacterMovement()->StopMovementImmediately();
        if (auto* Anim = Mesh->GetAnimInstance()) Anim->StopAllMontages(0.f);

        KneelingPose = NewObject<UPoseableMeshComponent>(Hero);
        KneelingPose->SetupAttachment(Mesh);
        KneelingPose->SetSkinnedAssetAndUpdate(Mesh->GetSkinnedAsset());
        KneelingPose->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        KneelingPose->RegisterComponent();
        for (int32 Index = 0; Index < Mesh->GetNumMaterials(); ++Index)
            KneelingPose->SetMaterial(Index, Mesh->GetMaterial(Index));

        // Manny faces +Y. Rotate from the reference pose in component space.
        const auto Bend = [this](FName Bone, float Degrees)
        {
            const auto Space = EBoneSpaces::ComponentSpace;
            FTransform Joint = KneelingPose->GetBoneTransformByName(Bone, Space);
            Joint.SetRotation(FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Degrees)) * Joint.GetRotation());
            KneelingPose->SetBoneTransformByName(Bone, Joint, Space);
            KneelingPose->RefreshBoneTransforms();
        };
        KneelingPose->RefreshBoneTransforms();
        KneelingPose->SetBoneLocationByName(TEXT("pelvis"), FVector(0, 2, 50), EBoneSpaces::ComponentSpace);
        KneelingPose->RefreshBoneTransforms();
        Bend(TEXT("thigh_l"), 82.f);
        Bend(TEXT("calf_l"), -78.f);
        Bend(TEXT("foot_l"), -4.f);
        Bend(TEXT("thigh_r"), 10.f);
        Bend(TEXT("calf_r"), -95.f);
        Bend(TEXT("foot_r"), 40.f);
        Bend(TEXT("spine_01"), -22.f);
        Bend(TEXT("head"), -14.f);
        Mesh->SetVisibility(false);
        Controller->ShowRespawn();
    }
}

void UHeroCombat::Respawn()
{
    if (Health > 0.f) return;
    if (KneelingPose)
    {
        KneelingPose->DestroyComponent();
        KneelingPose = nullptr;
    }
    Controller->GetCharacter()->GetMesh()->SetVisibility(true);
    Health = GetMaxHealth();
    Energy = GetMaxEnergy();
    DashCharges = MaxDashCharges;
    NextAttack = ShieldReady = MedkitReady = 0.f;
}

void UHeroCombat::CollectTrainingXP()
{
    AddXP(GetXPRequired() * 0.015f);
}

float UHeroCombat::GetXPRequired() const
{
    return 2000.f * FMath::Pow(1.75f, static_cast<float>(Level - 1));
}

void UHeroCombat::ReloadProgress()
{
    Level = Equipment->HeroLevel;
    XP = Equipment->XP;
    LevelProgress = Level == 60 ? 1.f : XP / GetXPRequired();
}

void UHeroCombat::SetTestLevel(int32 NewLevel)
{
    if (bInPractice) Swap(Slots, PracticeSlots);
    bInPractice = false;
    PracticeSlots.Reset();
    ResetPowers();
    Equipment->StartLevelTest(NewLevel);
    ReloadProgress();
    CancelAttack();
    Controller->StopMovement();
    if (Slots.Num() != 8) Slots = GetDefault<UHeroCombat>()->Slots;
    for (auto& Slot : Slots)
    {
        if (!IsUnlocked(Slot.Ability))
            Slot.Ability = EHeroAbility::Empty;
    }
    const auto EnsurePower = [&](EHeroAbility Ability, FKey Preferred)
    {
        if (Slots.ContainsByPredicate([Ability](const FHeroSlot& Slot) { return Slot.Ability == Ability; })) return;
        auto* Free = Slots.FindByPredicate([Preferred](const FHeroSlot& Slot)
        {
            return Slot.Key == Preferred && Slot.Ability == EHeroAbility::Empty;
        });
        if (!Free) Free = Slots.FindByPredicate([](const FHeroSlot& Slot) { return Slot.Ability == EHeroAbility::Empty; });
        if (Free) Free->Ability = Ability;
    };
    if (!IsRoach()) FillHeroSlots(Slots);
    else
    {
        EnsurePower(EHeroAbility::Basic, EKeys::LeftMouseButton);
        EnsurePower(EHeroAbility::PowerPunch, GetBinding(SlotA));
        EnsurePower(EHeroAbility::Dash, EKeys::RightMouseButton);
        if (Level >= 2) EnsurePower(EHeroAbility::Shield, GetBinding(SlotS));
        if (Level >= DashPunchLevel) EnsurePower(EHeroAbility::DashPunch, GetBinding(SlotD));
        if (Level >= RecoveryLevel) EnsurePower(EHeroAbility::EnergyRecovery, GetBinding(SlotF));
        if (Level >= 30) EnsurePower(EHeroAbility::Storm, GetBinding(SlotG));
        if (Level >= 6) EnsurePower(EHeroAbility::Frenzy, GetBinding(SlotH));
    }
    Equipment->Loadout.Reset();
    for (const auto& Slot : Slots) Equipment->Loadout.Add(uint8(Slot.Ability));
    Health = GetMaxHealth();
    Energy = GetMaxEnergy();
    ShieldPoints = ShieldExpires = ShieldReady = DashPunchReady = RecoveryReady = MedkitReady = 0.f;
    DashCharges = MaxDashCharges;
}

void UHeroCombat::AddXP(float Amount)
{
    if (Amount <= 0.f || Level >= 60) return;
    const float OldHealthCap = GetMaxHealth();
    XP += Amount;
    while (Level < 60 && XP >= GetXPRequired())
    {
        XP -= GetXPRequired();
        ++Level;
    }
    if (Equipment->HeroLevel != Level)
    {
        if (Health > 0.f) Health += GetMaxHealth() - OldHealthCap;
        if (!IsRose() && !IsHyper() && Equipment->HeroLevel < 2 && Level >= 2)
        {
            UnlockShield();
            if (!Equipment->Loadout.IsEmpty())
            {
                Equipment->Loadout.Reset();
                for (const FHeroSlot& Slot : Slots) Equipment->Loadout.Add(uint8(Slot.Ability));
            }
        }
        Equipment->HeroLevel = Level;
        if (!IsRoach() && Equipment->Loadout.IsEmpty()) FillHeroSlots(bInPractice ? PracticeSlots : Slots);
        Equipment->RefreshStock();
    }
    Equipment->XP = XP;
    Equipment->SaveProgress();
    LevelProgress = Level == 60 ? 1.f : FMath::Clamp(XP / GetXPRequired(), 0.f, 1.f);
}

float UHeroCombat::GetMaxHealth() const
{
    if (IsRose())
    {
        float Total = FMath::Lerp(100.f, 36000.f, (Level-1)/59.f);
        for (const auto& Item : Equipment->GetWorn()) Total += 2500.f * (Item.ItemLevel-1)/59.f;
        Total += 100.f * Equipment->GetBonusAttribute(EHeroAttribute::Constitution);
        return Total * (Equipment->IsTank() ? 1.1f : 1.f);
    }
    return 100.f * GetLevelHealthScale() + 10.f * Equipment->GetBonusAttribute(EHeroAttribute::Constitution);
}

float UHeroCombat::GetMaxEnergy() const
{
    return 500.f + 10.f * Equipment->GetBonusAttribute(EHeroAttribute::Intelligence);
}

FString UHeroCombat::GetBasicDamageRange() const
{
    return FString::Printf(TEXT("%d-%d"), FMath::RoundToInt(Equipment->GetAttackDamage(BasicDamageMin)),
        FMath::RoundToInt(Equipment->GetAttackDamage(BasicDamageMax)));
}

bool UHeroCombat::ApproachTarget(AActor* Enemy, float Range)
{
    const FVector Here = Controller->GetPawn()->GetActorLocation();
    const FVector Destination = Enemy->GetActorLocation();
    const float Now = GetWorld()->TimeSeconds;
    if (!bChasing || FVector::Dist2D(Here, LastChasePosition) > 10.f)
    {
        LastChasePosition = Here;
        ChaseProgressTime = Now;
    }
    if (Now - ChaseProgressTime > 1.5f) return false;
    if (bChasing && Now < NextChaseUpdate && FVector::Dist2D(ChaseGoal,Destination) < 100.f) return true;
    if (bChasing && Controller->IsFollowingAPath() && FVector::Dist2D(ChaseGoal,Destination) < 20.f) return true;
    auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
    FNavLocation Goal;
    const FVector Aim = Destination + (Here - Destination).GetSafeNormal2D() * FMath::Min(85.f,Range * .6f);
    if (!Nav || !Nav->ProjectPointToNavigation(Aim, Goal, FVector(120,120,250), &Controller->GetNavAgentPropertiesRef())) return false;
    auto* Path = UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(),Here,Goal.Location,Controller->GetPawn());
    if (!Path || !Path->IsValid() || Path->IsPartial()) return false;
    ChaseGoal = Destination;
    NextChaseUpdate = Now + .12f;
    bChasing = true;
    UAIBlueprintHelperLibrary::SimpleMoveToLocation(Controller,Goal.Location);
    return true;
}

void UHeroCombat::StopPowerChase()
{
    if (bChasing) Controller->StopMovement();
    bChasing = false;
    bFrenzy = false;
    PendingPower = EHeroAbility::Empty;
    PowerTarget.Reset();
}

void UHeroCombat::CancelAttack()
{
    StopPowerChase();
    HeldPower = EHeroAbility::Empty;
    bBasicHeld = false;
    bPunchHeld = false;
    bStationary = bMobileAim = false;
    Queued = Swing = EHeroAbility::Empty;
    Target.Reset();
}

void UHeroCombat::ReleaseAbility(EHeroAbility Ability)
{
    if (HeldPower == Ability) HeldPower = EHeroAbility::Empty;
    if (!IsRoach() && PendingPower == Ability) StopPowerChase();
    if (IsHyper() && Ability == EHeroAbility::Relentless && IsCharging()) ReleaseDeadeye();
    if (IsRose() && Ability == EHeroAbility::Rebound) bFrenzy = false;
    if (Ability == EHeroAbility::Run) RunStart = -1.f;
    if (Ability == EHeroAbility::Frenzy && (bFrenzy || PendingPower == Ability)) StopPowerChase();
    if (Ability == EHeroAbility::Basic)
    {
        bBasicHeld = false;
        if (!IsRoach() && !bPunchHeld) CancelAttack();
    }
    if (Ability == EHeroAbility::PowerPunch)
    {
        bPunchHeld = false;
        if (!IsRoach()) CancelAttack();
    }
}

void UHeroCombat::AimStationary(const FHitResult& Hit, EHeroAbility Ability)
{
    bStationary = true;
    AimPoint = Hit.ImpactPoint;
    if (IsHyper() && bPunchHeld)
    {
        const FVector Direction = (AimPoint - Controller->GetPawn()->GetActorLocation()).GetSafeNormal2D();
        if (!Direction.IsNearlyZero()) Controller->GetPawn()->SetActorRotation(Direction.Rotation());
    }
    AActor* Enemy = Hit.GetActor();
    Target = IsValid(Enemy) && Enemy->ActorHasTag(TEXT("Enemy")) && !Enemy->IsHidden() ? Enemy : nullptr;
    if (Ability == EHeroAbility::Basic)
    {
        bBasicHeld = true;
        Queued = Ability;
    }
    else if (Ability == EHeroAbility::PowerPunch)
    {
        RequestPowerPunch();
    }
}

void UHeroCombat::SelectTarget(AActor* Enemy, EHeroAbility Ability)
{
    if (!IsValid(Enemy) || !Enemy->ActorHasTag(TEXT("Enemy")) || Enemy->IsHidden() || IsDashing() || Health <= 0.f)
    {
        return;
    }
    if (Target.Get() != Enemy)
    {
        CancelAttack();
        Target = Enemy;
    }
    if (Ability == EHeroAbility::Basic)
    {
        bBasicHeld = true;
        Queued = Ability;
    }
    else
    {
        RequestPowerPunch();
    }
}

void UHeroCombat::RequestPowerPunch()
{
    bPunchHeld = (bStationary || Target.IsValid()) && !IsDashing() && Health > 0.f;
    if (!HasResources(EHeroAbility::PowerPunch))
    {
        FlashUntil = GetWorld()->TimeSeconds + 0.45f;
    }
    else if (bPunchHeld)
    {
        Queued = EHeroAbility::PowerPunch;
    }
}

bool UHeroCombat::InRange() const
{
    return Target.IsValid() && FVector::DistSquared2D(Controller->GetPawn()->GetActorLocation(), Target->GetActorLocation())
        <= FMath::Square(GetAttackRange());
}

UAnimMontage* UHeroCombat::PlayAnimation(UAnimSequence* Clip, float Duration)
{
    if (UAnimInstance* Anim = Controller->GetCharacter()->GetMesh()->GetAnimInstance(); Anim && Clip)
    {
        // Navigation and the swept dash own displacement. Extract montage motion without moving the pawn.
        Anim->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);
        return Anim->PlaySlotAnimationAsDynamicMontage(Clip, TEXT("DefaultSlot"), 0.05f, 0.08f, Clip->GetPlayLength() / Duration);
    }
    return nullptr;
}

void UHeroCombat::StartAttack()
{
    const float Now = GetWorld()->TimeSeconds;
    const float AttackInterval = 1.f / FMath::Max(0.1f, GetAttackSpeed());
    Swing = Queued;
    Queued = EHeroAbility::Empty;
    NextAttack = Now + AttackInterval;
    HitAt = Now + AttackInterval * (Swing == EHeroAbility::Basic ? 0.35f : 0.55f);
    const FVector Direction = (bStationary || bMobileAim ? AimPoint : Target->GetActorLocation()) - Controller->GetPawn()->GetActorLocation();
    if (!Direction.IsNearlyZero(0.01f))
    {
        Controller->GetPawn()->SetActorRotation(FRotator(0, Direction.Rotation().Yaw, 0));
    }
    if (!IsRoach())
    {
        RunStart = -1.f;
        HitAt = Now;
        ResolveHit();
        return;
    }
    if (Swing == EHeroAbility::PowerPunch)
    {
        PlayAnimation(PunchClip, AttackInterval);
    }
    else
    {
        PlayAnimation(Attacks[ComboIndex], AttackInterval);
        ComboIndex = (ComboIndex + 1) % Attacks.Num();
    }
}

void UHeroCombat::ResolveHit()
{
    if (IsHyper()) { FireArrows(); return; }
    if (IsRose()) { FireRoseBasic(); return; }
    const EHeroAbility Attack = Swing;
    APawn* Pawn = Controller->GetPawn();
    const FVector Origin = Pawn->GetActorLocation();
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(Pawn);
    const bool bBasic = Attack == EHeroAbility::Basic;
    if (!bBasic && ((!bStationary && !InRange()) || !HasResources(Attack)))
    {
        Swing = EHeroAbility::Empty;
        return;
    }
    TSet<AActor*> Enemies;
    if (bBasic)
    {
        if (InRange()) Enemies.Add(Target.Get());
    }
    else
    {
        PunchMultiplier = bCounterattack ? 1.5f : bMomentum ? 1.4f : 1.f;
        if (!bCounterattack && GetRelentlessRemaining() <= 0.f) Energy -= PunchCost;
        if (bMomentum) MomentumDefenseEnd = GetWorld()->TimeSeconds + 3.f;
        bCounterattack = bMomentum = false;
        WaveOrigin = Origin;
        WaveDirection = Pawn->GetActorForwardVector().GetSafeNormal2D();
        WaveEnd = GetWorld()->TimeSeconds + WaveDuration;
        TArray<FOverlapResult> Overlaps;
        GetWorld()->OverlapMultiByChannel(Overlaps, Origin, FQuat::Identity, ECC_Visibility,
            FCollisionShape::MakeSphere(WaveRange), Query);
        const float MinDot = FMath::Cos(FMath::DegreesToRadians(WaveHalfAngle));
        for (const FOverlapResult& Overlap : Overlaps)
        {
            AActor* Enemy = Overlap.GetActor();
            if (!IsValid(Enemy) || !Enemy->ActorHasTag(TEXT("Enemy"))) continue;
            const FVector Offset = Enemy->GetActorLocation() - Origin;
            if (Offset.SizeSquared() <= FMath::Square(WaveRange) &&
                FVector::DotProduct(Offset.GetSafeNormal2D(), WaveDirection) >= MinDot)
            {
                Enemies.Add(Enemy);
            }
        }
    }
    bool bLanded = false;
    for (AActor* Enemy : Enemies)
    {
        if (!IsValid(Enemy) || Enemy->IsHidden()) continue;
        FHitResult Hit;
        if (GetWorld()->LineTraceSingleByChannel(Hit, Origin, Enemy->GetActorLocation(), ECC_Visibility, Query)
            && Hit.GetActor() != Enemy && (!Hit.GetActor() || !Hit.GetActor()->ActorHasTag(TEXT("Enemy")))) continue;
        const int32 Roll = bBasic ? FMath::RandRange(BasicDamageMin, BasicDamageMax)
                                  : FMath::RandRange(PunchDamageMin, PunchDamageMax);
        bLanded |= HitEnemy(Enemy, Roll, Attack);
    }
    Swing = EHeroAbility::Empty;
    if (bLanded)
    {
        const FHeroStats& Stats = Equipment->GetTotal();
        if (!IsUltimateActive()) Health = FMath::Min(GetMaxHealth(), Health + Stats[EHeroStat::HealthOnHit]);
        const float Recovery = Stats[EHeroStat::EnergyOnHit] - (bBasic ? 0.f : Equipment->GetBase()[EHeroStat::EnergyOnHit]);
        Energy = FMath::Min(GetMaxEnergy(), Energy + Recovery);
    }
    if (!bStationary && (!Target.IsValid() || Target->IsHidden() || !Target->ActorHasTag(TEXT("Enemy"))))
    {
        CancelAttack();
    }
}

bool UHeroCombat::HitEnemy(AActor* Enemy, float BaseDamage, EHeroAbility Ability, float Extra)
{
    FDamageNumber Number;
    Number.Location = Enemy->GetActorLocation() + FVector(0,0,120);
    Number.Time = GetWorld()->TimeSeconds;
    const bool bForced = bForcedBrutal || (Ability == EHeroAbility::Storm && HasTalent(ERoachTalent::BrutalStorm));
    const float Damage = Equipment->RollDamage(BaseDamage, bForced ? -1.f : FMath::FRand(), bForced ? -1.f : FMath::FRand(),
        &Number.bCritical, &Number.bBrutal, IsRoach() && IsUltimateActive() ? .15f : 0.f, DamageModifier(Ability, Enemy), Extra, GetRelentlessCritBonus());
    Number.Damage = UGameplayStatics::ApplyDamage(Enemy, Damage, Controller, Controller->GetPawn(), nullptr);
    if (Number.Damage <= 0.f) return false;
    for (int32 Attempt = 0; Attempt < 10; ++Attempt)
    {
        Number.Offset = FVector2D(FMath::FRandRange(-65.f,65.f), FMath::FRandRange(-30.f,20.f));
        if (!DamageNumbers.ContainsByPredicate([&Number](const FDamageNumber& Other)
        {
            return FVector::DistSquared(Other.Location, Number.Location) < FMath::Square(180.f)
                && FVector2D::Distance(Other.Offset, Number.Offset) < 42.f;
        })) break;
    }
    DamageNumbers.Add(Number);
    return true;
}

void UHeroCombat::Update(float DeltaTime)
{
    if (Bow.Num()) Bow[0]->SetWorldRotation(Controller->GetCharacter()->GetActorQuat() * FRotator(0,0,45).Quaternion());
    UpdateHyperAnimation();
    UpdateArrows();
    if (IsLanding()) { UpdateLanding(DeltaTime); return; }
    const float Now = GetWorld()->TimeSeconds;
    DamageNumbers.RemoveAll([Now](const FDamageNumber& Number) { return Now - Number.Time >= 1.2f; });
    if (Health <= 0.f) return;
    Health = FMath::Min(Health, GetMaxHealth());
    Energy = FMath::Min(GetMaxEnergy(), Energy + DeltaTime * Equipment->GetBonusAttribute(EHeroAttribute::Intelligence));
    UCharacterMovementComponent* Movement = Controller->GetCharacter()->GetCharacterMovement();
    if (bHasPracticeRoom) UpdatePracticeRoom();
    UpdatePowers(DeltaTime);
    const float Speed = GetMovementSpeed();
    if (Movement->MaxWalkSpeed != Speed)
    {
        Movement->MaxWalkSpeed = Speed;
        Movement->MaxAcceleration = Speed * 100.f;
    }
    if (ShieldShell && ShieldGlow && (ShieldShell->IsVisible() || IsOrbiting()))
    {
        if (GetShieldPoints() <= 0.f)
        {
            ShieldShell->SetVisibility(false);
        }
        else
        {
            const float Age = Now - (ShieldExpires - ShieldDurationActive);
            ShieldGlow->SetScalarParameterValue(TEXT("Glow"), 1.f - 0.75f * FMath::SmoothStep(0.f, 0.5f, Age));
        }
    }
    while (DashCharges < MaxDashCharges && Now >= NextDashRecharge)
    {
        ++DashCharges;
        NextDashRecharge += DashRechargeSeconds;
    }
    if (IsCharging() || IsOrbiting()) return;
    if (IsDashing())
    {
        if (DashRemaining > 0.f) UpdateDash(DeltaTime);
        return;
    }
    DashMontage = nullptr;
    if (bFrenzy || PendingPower != EHeroAbility::Empty || MovePower != EHeroAbility::Empty) return;
    if (HeldPower != EHeroAbility::Empty && Now >= NextAttack)
    {
        const auto Ability = HeldPower;
        auto* Enemy = Target.Get();
        if (CastHeroPower(Ability,Enemy)) NextAttack = Now + 1.f / FMath::Max(.1f,GetAttackSpeed());
        return;
    }
    if (!bStationary && (!Target.IsValid() || Target->IsHidden() || !Target->ActorHasTag(TEXT("Enemy"))))
    {
        CancelAttack();
        return;
    }
    if (Swing != EHeroAbility::Empty && Now >= HitAt)
    {
        ResolveHit();
    }
    if (!bStationary && Target.IsValid() && (bPunchHeld || bBasicHeld || Queued != EHeroAbility::Empty) && !InRange())
    {
        if (bMobileAim && Controller->IsFollowingAPath()) return;
        if (!ApproachTarget(Target.Get(), GetAttackRange())) CancelAttack();
        return;
    }
    if ((!bStationary && !Target.IsValid()) || Now < NextAttack)
    {
        return;
    }
    if (Queued == EHeroAbility::Empty && bPunchHeld && HasResources(EHeroAbility::PowerPunch))
    {
        Queued = EHeroAbility::PowerPunch;
    }
    if (Queued == EHeroAbility::Empty && bBasicHeld)
    {
        Queued = EHeroAbility::Basic;
    }
    if (Queued == EHeroAbility::Empty)
    {
        return;
    }
    if (bStationary || InRange())
    {
        bChasing = false;
        if (!bMobileAim) Controller->StopMovement();
        StartAttack();
    }
}

bool UHeroCombat::IsDashing() const
{
    if (DashRemaining > 0.f) return true;
    if (!DashMontage || !Controller || !Controller->GetCharacter()) return false;
    const UAnimInstance* Anim = Controller->GetCharacter()->GetMesh()->GetAnimInstance();
    return Anim && Anim->Montage_IsPlaying(DashMontage);
}

bool UHeroCombat::HasResources(EHeroAbility Ability) const
{
    if (!IsRoach()) return Energy >= GetPowerCost(Ability) * (IsRose() && Ability == EHeroAbility::Rebound ? .25f : 1.f);
    if (GetRelentlessRemaining() > 0.f) return true;
    if (Ability == EHeroAbility::PowerPunch) return bCounterattack || Energy >= PunchCost;
    if (Ability == EHeroAbility::DashPunch) return Energy >= DashPunchCost;
    if (Ability == EHeroAbility::Frenzy) return Energy > 0.f;
    return Energy >= Power(Ability).Energy;
}

float UHeroCombat::GetChargeFraction() const
{
    return IsCharging() ? FMath::Clamp((GetWorld()->TimeSeconds - ChargeStart) / (IsHyper() && HasChoice(6) ? .75f : ChargeDuration), 0.f, 1.f) : 0.f;
}

void UHeroCombat::PreviewDamageNumbers()
{
    if (!bCombatPreview) return;
    const FVector Location = Controller->GetPawn()->GetActorLocation() + FVector(0,0,120);
    const float Now = GetWorld()->TimeSeconds;
    DamageNumbers.Add({Location, FVector2D(-80,0), Now, 30, false, false});
    DamageNumbers.Add({Location, FVector2D(0,0), Now, 45, true, false});
    DamageNumbers.Add({Location, FVector2D(80,0), Now, 90, true, true});
}

void UHeroCombat::BeginDashPunch()
{
    if (!HasDashPunch() || Health <= 0 || IsCharging() || IsDashing() || IsStormActive()
        || !HasResources(EHeroAbility::DashPunch) || GetCooldownSeconds(EHeroAbility::DashPunch) > 0) return;
    Controller->StopMovement();
    CancelAttack();
    ChargeStart = GetWorld()->TimeSeconds;
}

bool UHeroCombat::ReleaseDashPunch(const FVector& Direction)
{
    if (!IsCharging()) return false;
    const float Fraction = GetChargeFraction();
    ChargeStart = -1.f;
    if (Direction.IsNearlyZero(0.01) || Health <= 0 || !HasResources(EHeroAbility::DashPunch)) return false;
    if (GetRelentlessRemaining() <= 0.f) Energy -= DashPunchCost;
    DashPunchReady = GetWorld()->TimeSeconds + 10.f;
    DashPunchDamage = FMath::Lerp(10.f, 45.f, Fraction);
    DashHits.Reset();
    DashDirection = Direction.GetSafeNormal2D();
    DashRemaining = DashDuration;
    Controller->GetPawn()->SetActorRotation(DashDirection.Rotation());
    DashMontage = PlayAnimation(DashClip, DashDuration);
    return true;
}

void UHeroCombat::HitDashPath(const FVector& Start, const FVector& End)
{
    TArray<FHitResult> Hits;
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(Controller->GetPawn());
    GetWorld()->SweepMultiByObjectType(Hits, Start, End, FQuat::Identity,
        FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllObjects), FCollisionShape::MakeSphere(55.f), Query);
    for (const FHitResult& Hit : Hits)
    {
        AActor* Enemy = Hit.GetActor();
        if (!IsValid(Enemy) || !Enemy->ActorHasTag(TEXT("Enemy")) || Enemy->IsHidden() || DashHits.Contains(Enemy)) continue;
        FHitResult Obstacle;
        if (GetWorld()->LineTraceSingleByChannel(Obstacle, Hit.Location, Enemy->GetActorLocation(), ECC_Visibility, Query)
            && Obstacle.GetActor() != Enemy && (!Obstacle.GetActor() || !Obstacle.GetActor()->ActorHasTag(TEXT("Enemy")))) continue;
        DashHits.Add(Enemy);
        if (HitEnemy(Enemy, DashPunchDamage, EHeroAbility::DashPunch))
        {
            if (HasTalent(ERoachTalent::Slipstream) && DashHits.Num() == 1)
                ApplyShield(GetMaxHealth() * .1f,3.f);
            if (HasTalent(ERoachTalent::Intercept))
                if (auto* Knight = Cast<ATrainingKnight>(Enemy)) Knight->Taunt(3.f);
        }
    }
}

void UHeroCombat::Dash(const FVector& Direction)
{
    if (DashCharges <= 0 || IsCharging() || IsDashing() || IsOrbiting() || MovePower != EHeroAbility::Empty || Direction.IsNearlyZero(0.01) || Health <= 0.f)
    {
        return;
    }
    Controller->StopMovement();
    CancelAttack();
    DashDirection = Direction.GetSafeNormal2D();
    DashRemaining = DashDuration;
    if (DashCharges == MaxDashCharges)
    {
        NextDashRecharge = GetWorld()->TimeSeconds + DashRechargeSeconds;
    }
    --DashCharges;
    if (IsHyper() && HasChoice(4)) ReadyTimes[int32(EHeroAbility::Frenzy)] -= 2.f;
    bMomentum = HasTalent(ERoachTalent::Momentum);
    Controller->GetPawn()->SetActorRotation(DashDirection.Rotation());
    DashMontage = PlayAnimation(IsHyper() ? ArcherClips[6].Get() : DashClip.Get(), DashDuration);
}

void UHeroCombat::UpdateDash(float DeltaTime)
{
    const float Step = FMath::Min(DeltaTime, DashRemaining);
    auto* Movement = Controller->GetCharacter()->GetCharacterMovement();
    const FVector Start = Controller->GetPawn()->GetActorLocation();
    const FVector Velocity = DashDirection * ((DashPunchDamage > 0.f ? DashPunchRange : DashDistance) / DashDuration);
    FVector Delta = Velocity * Step;
    if (Movement->IsMovingOnGround() && Movement->CurrentFloor.IsWalkableFloor())
    {
        const FVector Normal = Movement->CurrentFloor.HitResult.ImpactNormal;
        Delta.Z = -FVector::DotProduct(Delta, Normal) / FMath::Max(Normal.Z, 0.01);
    }
    FHitResult Hit;
    const FQuat Rotation = Controller->GetPawn()->GetActorQuat();
    Movement->SafeMoveUpdatedComponent(Delta, Rotation, true, Hit);
    if (Hit.IsValidBlockingHit() && Movement->IsWalkable(Hit))
    {
        Delta = Velocity * Step * (1.f - Hit.Time);
        Delta.Z = -FVector::DotProduct(Delta, Hit.ImpactNormal) / FMath::Max(Hit.ImpactNormal.Z, 0.01);
        Movement->SafeMoveUpdatedComponent(Delta, Rotation, true, Hit);
    }
    const FVector Travel = Controller->GetPawn()->GetActorLocation() - Start;
    const bool bBlocked = FVector::DotProduct(Travel, DashDirection) < Velocity.Size() * Step - 1.f;
    DashRemaining = bBlocked ? 0.f : DashRemaining - Step;
    if (DashPunchDamage > 0.f)
    {
        HitDashPath(Start, Start + Travel);
        if (DashRemaining <= 0.f)
        {
            DashPunchDamage = 0.f;
            DashHits.Reset();
        }
    }
}

float UHeroCombat::GetCooldownSeconds(EHeroAbility Ability) const
{
    const float Now = GetWorld()->TimeSeconds;
    if (IsRose() && Ability == EHeroAbility::Pursuit && HasChoice(4)) return GetUppercutCharges() > 0 ? 0.f : UppercutRecharge - Now;
    if (IsRoach() && Ability == EHeroAbility::DashPunch) return FMath::Max(0.f, DashPunchReady - Now);
    if (IsRoach() && Ability == EHeroAbility::EnergyRecovery) return FMath::Max(0.f, RecoveryReady - Now);
    if (IsRoach() && Ability == EHeroAbility::Shield)
    {
        return FMath::Max(0.f, ShieldReady - Now);
    }
    if (Ability == EHeroAbility::Dash)
    {
        return DashCharges == 0 ? FMath::Max(0.f, NextDashRecharge - Now) : 0.f;
    }
    return FMath::Max(0.f, ReadyTimes[int32(Ability)] - Now);
}

float UHeroCombat::GetWaveProgress() const
{
    return FMath::Clamp(1.f - (WaveEnd - GetWorld()->TimeSeconds) / WaveDuration, 0.f, 1.f);
}

float ATrainingTarget::GetDamageTimeLeft() const
{
    return FMath::Max(0.f, DamageUntil - GetWorld()->TimeSeconds);
}

bool UHeroCombat::IsEnergyFlashing() const
{
    return GetWorld()->TimeSeconds < FlashUntil;
}
