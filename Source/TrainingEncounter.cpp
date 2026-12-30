#include "TrainingEncounter.h"
#include "HeroCombat.h"
#include "LevelPortal.h"
#include "AIController.h"
#include "Animation/AnimSequence.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    constexpr float AggroRange = 600.f;
    constexpr float LeashRange = 1000.f;
    constexpr float MeleeRange = 145.f;
    constexpr float Windup = 0.7f;
    constexpr float SwingPeriod = 1.8f;
}

ATrainingLaserGrid::ATrainingLaserGrid()
{
    Blocker = CreateDefaultSubobject<UBoxComponent>(TEXT("Doorway"));
    SetRootComponent(Blocker);
    Blocker->SetBoxExtent(FVector(15, 270, 140));
    Blocker->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    Blocker->SetCanEverAffectNavigation(true);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Core(TEXT("/Game/Characters/Knights/M_Beam"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Glow(TEXT("/Game/Characters/Knights/M_LaserHalo"));
    for (int32 Index = 0; Index < 4; ++Index)
    {
        const float Height = -90.f + Index * 60.f;
        for (int32 Layer = 0; Layer < 2; ++Layer)
        {
            auto* Beam = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Beam%d_%d"), Index, Layer));
            Beam->SetupAttachment(Blocker);
            Beam->SetStaticMesh(Cylinder.Object);
            Beam->SetMaterial(0, Layer == 0 ? Glow.Object : Core.Object);
            Beam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Beam->SetCanEverAffectNavigation(false);
            Beam->SetCastShadow(false);
            Beam->SetRelativeLocation(FVector(0, 0, Height));
            Beam->SetRelativeRotation(FRotator(0, 0, 90));
            const float Width = Layer == 0 ? 0.22f : 0.075f;
            Beam->SetRelativeScale3D(FVector(Width, Width, 5.4));
        }
        auto* Light = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("RedLight%d"), Index));
        Light->SetupAttachment(Blocker);
        Light->SetRelativeLocation(FVector(0, 0, Height));
        Light->SetLightColor(FLinearColor::Red);
        Light->SetIntensity(450.f);
        Light->SetAttenuationRadius(340.f);
        Light->SetCastShadows(false);
    }
}

void ATrainingLaserGrid::Open()
{
    Blocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Destroy();
}

ATrainingGear::ATrainingGear()
{
    auto* Box = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Gear"));
    SetRootComponent(Box);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Steel(TEXT("/Game/Characters/Knights/M_Steel"));
    Box->SetStaticMesh(Cube.Object);
    Box->SetMaterial(0, Steel.Object);
    Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Box->SetCollisionResponseToAllChannels(ECR_Ignore);
    Box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    Box->SetCanEverAffectNavigation(false);
    Box->SetWorldScale3D(FVector(0.55,0.55,0.4));
    Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ItemName"));
    Label->SetupAttachment(Box);
    Label->SetAbsolute(false, true, true);
    Label->SetRelativeLocation(FVector(0,0,140));
    Label->SetWorldRotation(FRotator(50,225,0));
    Label->SetHorizontalAlignment(EHTA_Center);
    Label->SetWorldSize(24.f);
    Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    InitialLifeSpan = 360.f;
}

void ATrainingGear::SetItem(const FHeroGear& Gear)
{
    Item = Gear;
    Label->SetText(FText::FromString(Item.GetName()));
    Label->SetTextRenderColor(UHeroEquipment::QualityColor(Item.Quality).ToFColor(true));
}

ATrainingXP::ATrainingXP()
{
    auto* Orb = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("XP"));
    SetRootComponent(Orb);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Glow(TEXT("/Game/Characters/Knights/M_BlueAura"));
    Orb->SetStaticMesh(Sphere.Object);
    Orb->SetMaterial(0, Glow.Object);
    Orb->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Orb->SetCanEverAffectNavigation(false);
    Orb->SetCastShadow(false);
    Orb->SetRelativeScale3D(FVector(0.32));
    InitialLifeSpan = 60.f;
}

ATrainingKnight::ATrainingKnight()
{
    Tags.Add(TEXT("Enemy"));
    PrimaryActorTick.bCanEverTick = true;
    AutoPossessAI = EAutoPossessAI::Spawned;
    AIControllerClass = AAIController::StaticClass();
    bUseControllerRotationYaw = false;
    GetCapsuleComponent()->InitCapsuleSize(38.f, 94.f);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    GetCapsuleComponent()->SetCanEverAffectNavigation(false);
    GetCharacterMovement()->MaxWalkSpeed = 290.f;
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0, 720, 0);
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> Model(TEXT("/Game/Characters/Knights/SKM_Warrior"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Armor(TEXT("/Game/Characters/Knights/M_Warrior"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Blade(TEXT("/Game/Characters/Knights/SM_Sword"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Guard(TEXT("/Game/Characters/Knights/SM_Shield"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> IdleClip(TEXT("/Game/Characters/Knights/A_Idle"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> RunClip(TEXT("/Game/Characters/Knights/A_Run"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> SlashClip(TEXT("/Game/Characters/Knights/A_slash"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> ImpactClip(TEXT("/Game/Characters/Knights/A_Impact"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> DeathClip(TEXT("/Game/Characters/Knights/A_Death"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Blue(TEXT("/Game/Characters/Knights/M_BlueAura"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Yellow(TEXT("/Game/Characters/Knights/M_YellowAura"));
    Idle = IdleClip.Object;
    Run = RunClip.Object;
    Slash = SlashClip.Object;
    Impact = ImpactClip.Object;
    Death = DeathClip.Object;
    BlueAura = Blue.Object;
    YellowAura = Yellow.Object;
    GetMesh()->SetSkeletalMeshAsset(Model.Object);
    GetMesh()->SetMaterial(0, Armor.Object);
    GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
    GetMesh()->SetRelativeLocation(FVector(0, 0, -94));
    GetMesh()->SetRelativeRotation(FRotator(0, -90, 0));
    GetMesh()->SetRelativeScale3D(FVector(1.85));
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Sword = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Sword"));
    Shield = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shield"));
    Sword->SetupAttachment(GetMesh(), TEXT("RightHand"));
    Shield->SetupAttachment(GetMesh(), TEXT("LeftHand"));
    Sword->SetStaticMesh(Blade.Object);
    Shield->SetStaticMesh(Guard.Object);
    for (UStaticMeshComponent* Item : {Sword.Get(), Shield.Get()})
    {
        Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Item->SetCanEverAffectNavigation(false);
    }
    // The FBX hand bones carry a scale of 100. Compensate in socket space.
    Sword->SetRelativeScale3D(FVector(0.007));
    Sword->SetRelativeRotation(FRotator(0, 0, 180));
    Sword->SetRelativeLocation(FVector(0, 0, 0.1));
    Shield->SetRelativeScale3D(FVector(0.0048));
    Shield->SetRelativeRotation(FRotator(0, 90, 180));
    Shield->SetRelativeLocation(FVector(0, 0, 0.24));
    Aura = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Aura"));
    Aura->SetupAttachment(GetMesh());
    Aura->SetSkeletalMeshAsset(Model.Object);
    Aura->SetRelativeScale3D(FVector(1.035));
    Aura->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Aura->SetCastShadow(false);
    Aura->SetVisibility(false);
}

void ATrainingKnight::SpawnEncounter(APortalPlayerController* Player)
{
    UWorld* World = Player->GetWorld();
    const auto& Stats = GetDefault<ATrainingKnight>()->Tiers;
    const auto Spawn = [&](FName Name, float X, ATrainingLaserGrid* Gate)
    {
        const FEnemyTier* Data = Stats.FindByPredicate([Name](const FEnemyTier& Entry) { return Entry.Name == Name; });
        if (!ensure(Data)) return;
        auto* Knight = World->SpawnActor<ATrainingKnight>(FVector(X, 0, 96), FRotator(0, 180, 0));
        if (Knight) Knight->Configure(Player, *Data, Gate);
    };
    auto* Gate = World->SpawnActor<ATrainingLaserGrid>(FVector(1600, 0, 140), FRotator::ZeroRotator);
    Spawn(TEXT("Trash"), -950, nullptr);
    Spawn(TEXT("Henchmen"), 625, Gate);
    Spawn(TEXT("Villain"), 2950, nullptr);
}

void ATrainingKnight::Configure(APortalPlayerController* PlayerController, const FEnemyTier& Stats, ATrainingLaserGrid* Gate)
{
    Player = PlayerController;
    Tier = Stats;
    Grid = Gate;
    Health = Tier.Health;
    Home = GetActorLocation();
    GetMesh()->SetRelativeScale3D(FVector(1.85 * Tier.Size));
    if (Tier.Name == TEXT("Henchmen") || Tier.Name == TEXT("Villain"))
    {
        Aura->SetMaterial(0, Tier.Name == TEXT("Henchmen") ? BlueAura.Get() : YellowAura.Get());
        Aura->SetLeaderPoseComponent(GetMesh());
        Aura->SetVisibility(true);
    }
    Play(Idle, true);
}

void ATrainingKnight::Play(UAnimSequence* Clip, bool bLoop, float Rate)
{
    if (!Clip || (Playing == Clip && bLoop)) return;
    Playing = Clip;
    GetMesh()->PlayAnimation(Clip, bLoop);
    GetMesh()->SetPlayRate(Rate);
}

bool ATrainingKnight::CanSee(const AActor* Hero) const
{
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(this);
    Query.AddIgnoredActor(Hero);
    return !GetWorld()->LineTraceTestByChannel(GetActorLocation(), Hero->GetActorLocation(), ECC_Visibility, Query);
}

void ATrainingKnight::ReturnHome()
{
    bEngaged = false;
    bReturning = true;
    StrikeAt = ReactionUntil = 0.f;
    NextMove = 0.f;
    if (Controller) Controller->StopMovement();
}

void ATrainingKnight::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Player.IsValid() || Health <= 0.f || !Controller) return;
    ACharacter* Hero = Player->GetCharacter();
    if (!Hero) return;
    const float Now = GetWorld()->TimeSeconds;
    const float Distance = FVector::Dist2D(GetActorLocation(), Hero->GetActorLocation());
    if (bEngaged && (Player->GetCombat()->GetHealth() <= 0.f ||
        FVector::Dist2D(Home, Hero->GetActorLocation()) > LeashRange || FVector::Dist2D(Home, GetActorLocation()) > LeashRange))
    {
        ReturnHome();
    }
    if (bReturning && FVector::Dist2D(Home, GetActorLocation()) <= 45.f)
    {
        Controller->StopMovement();
        bReturning = false;
        Health = Tier.Health;
        Play(Idle, true);
        return;
    }
    if (!bReturning && !bEngaged)
    {
        if (Distance > AggroRange || Player->GetCombat()->GetHealth() <= 0.f || !CanSee(Hero)) return;
        bEngaged = true;
    }
    if (StrikeAt > 0.f)
    {
        if (Now < StrikeAt) return;
        StrikeAt = 0.f;
        if (Distance <= MeleeRange && CanSee(Hero))
        {
            UGameplayStatics::ApplyDamage(Hero, Tier.Damage, Controller, this, nullptr);
        }
    }
    if (Now < ReactionUntil) return;
    if (!bReturning && Distance <= MeleeRange && CanSee(Hero))
    {
        Controller->StopMovement();
        SetActorRotation((Hero->GetActorLocation() - GetActorLocation()).GetSafeNormal2D().Rotation());
        if (Now >= NextSwing)
        {
            StrikeAt = Now + Windup;
            NextSwing = Now + SwingPeriod;
            Play(Slash, false);
        }
        else if (Now >= NextSwing - 0.3f) Play(Idle, true);
        return;
    }
    if (Now >= NextMove)
    {
        NextMove = Now + 0.25f;
        if (auto* AI = Cast<AAIController>(Controller))
        {
            AI->MoveToLocation(bReturning ? Home : Hero->GetActorLocation(), bReturning ? 15.f : 85.f,
                false, true, true, false, nullptr, false);
        }
    }
    Play(Run, true, 0.75f);
}

float ATrainingKnight::TakeDamage(float Amount, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer)
{
    if (Health <= 0.f || Amount <= 0.f || bReturning) return 0.f;
    const float Applied = FMath::Min(Amount, Health);
    Health -= Applied;
    LastDamage = Applied;
    DamageUntil = GetWorld()->TimeSeconds + 0.5f;
    if (Health <= 0.f) Defeat();
    else if (!IsWindingUp() && GetWorld()->TimeSeconds >= ReactionUntil)
    {
        ReactionUntil = GetWorld()->TimeSeconds + 0.18f;
        Play(Impact, false, 2.f);
    }
    Super::TakeDamage(Applied, Event, EventInstigator, Causer);
    return Applied;
}

void ATrainingKnight::Defeat()
{
    if (Controller) Controller->StopMovement();
    SetActorEnableCollision(false);
    SetActorTickEnabled(false);
    Tags.Remove(TEXT("Enemy"));
    Aura->SetVisibility(false);
    StrikeAt = 0.f;
    Play(Death, false);
    SetLifeSpan(Death ? Death->GetPlayLength() + 0.4f : 1.f);
    if (Grid.IsValid()) Grid->Open();
    if (Player.IsValid() && (Tier.Name == TEXT("Villain") || FMath::FRand() < 0.2f))
    {
        if (auto* Drop = GetWorld()->SpawnActor<ATrainingGear>(GetActorLocation() + FVector(0,65,-73), FRotator::ZeroRotator))
        {
            const auto Slot = static_cast<EGearSlot>(FMath::RandRange(0, 5));
            const auto Quality = static_cast<EGearQuality>(FMath::RandRange(0, 5));
            Drop->SetItem(Player->GetCombat()->GetEquipment()->RollGear(Slot, Quality, 1));
        }
    }
    if (auto* Orb = GetWorld()->SpawnActor<ATrainingXP>(GetActorLocation() - FVector(0,0,48), FRotator::ZeroRotator))
    {
        Orb->Value = Tier.XP;
        Orb->Tier = Tier.Name;
        Orb->SetActorScale3D(FVector(0.32 * FMath::Sqrt(Tier.XP / 40.f)));
    }
}

float ATrainingKnight::GetDamageTimeLeft() const
{
    return FMath::Max(0.f, DamageUntil - GetWorld()->TimeSeconds);
}
