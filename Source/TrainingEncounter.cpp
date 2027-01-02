#include "TrainingEncounter.h"
#include "HeroCombat.h"
#include "LevelPortal.h"
#include "AIController.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimationPoseData.h"
#include "Components/BoxComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/SphereComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    // Cache the last evaluated local pose so even an interrupted blend starts smoothly.
    struct FKnightProxy final : FAnimInstanceProxy
    {
        using FAnimInstanceProxy::FAnimInstanceProxy;

        void PreUpdate(UAnimInstance* Instance, float DeltaSeconds) override
        {
            FAnimInstanceProxy::PreUpdate(Instance, DeltaSeconds);
            const auto* State = CastChecked<UKnightAnimation>(Instance);
            if (Revision != State->Revision)
            {
                Revision = State->Revision;
                Clip = State->Clip;
                Time = 0.f;
                BlendTime = 0.f;
                StartPose = LastPose;
            }
            if (!Clip) return;
            const float Length = Clip->GetPlayLength();
            Time += DeltaSeconds * State->Rate;
            Time = State->bLoop && Length > 0.f ? FMath::Fmod(Time, Length) : FMath::Min(Time, Length);
            BlendTime += DeltaSeconds;
        }

        bool Evaluate(FPoseContext& Output) override
        {
            if (!Clip)
            {
                Output.ResetToRefPose();
                return true;
            }
            FAnimationPoseData Data(Output);
            Clip->GetAnimationPose(Data, FAnimExtractContext(static_cast<double>(Time)));
            auto Bones = Output.Pose.GetMutableBones();
            if (StartPose.Num() == Bones.Num() && BlendTime < 0.18f)
            {
                const float Alpha = FMath::SmoothStep(0.f, 0.18f, BlendTime);
                for (int32 Index = 0; Index < Bones.Num(); ++Index)
                {
                    Bones[Index].BlendWith(StartPose[Index], 1.f - Alpha);
                }
            }
            LastPose.Reset(Bones.Num());
            LastPose.Append(Bones.GetData(), Bones.Num());
            return true;
        }

        UAnimSequence* Clip = nullptr;
        uint32 Revision = 0;
        float Time = 0.f;
        float BlendTime = 0.f;
        TArray<FTransform> StartPose;
        TArray<FTransform> LastPose;
    };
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
    // Keep the baked route through the doorway intact when the grid disappears.
    Blocker->SetCanEverAffectNavigation(false);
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

void ATrainingDrop::Launch(const FVector& Destination)
{
    LaunchPoint = GetActorLocation();
    LandingPoint = Destination;
    FHitResult Wall;
    if (GetWorld()->LineTraceSingleByChannel(Wall, LaunchPoint,
        FVector(Destination.X, Destination.Y, LaunchPoint.Z), ECC_WorldStatic))
    {
        LandingPoint = Wall.ImpactPoint + Wall.ImpactNormal * 55.f;
        LandingPoint.Z = Destination.Z;
    }
    FlightTime = 0.f;
    SetActorEnableCollision(false);
    SetActorTickEnabled(true);
}

void ATrainingDrop::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!IsFlying()) return;
    FlightTime = FMath::Min(FlightDuration, FlightTime + DeltaSeconds);
    const float Alpha = FlightTime / FlightDuration;
    FVector Position = FMath::Lerp(LaunchPoint, LandingPoint, Alpha);
    Position.Z += 4.f * Alpha * (1.f - Alpha) * 85.f;
    SetActorLocation(Position);
    if (!IsFlying())
    {
        SetActorEnableCollision(true);
        if (!IsA<ATrainingXP>()) SetActorTickEnabled(false);
    }
}

AQuestTerminal::AQuestTerminal()
{
    InitialLifeSpan = 0;
    CastChecked<UBoxComponent>(GetRootComponent())->SetBoxExtent(FVector(45, 65, 105));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube"));
    auto Panel = [&](const TCHAR* Name, FVector Offset, FVector Scale)
    {
        auto* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Mesh->SetupAttachment(GetRootComponent());
        Mesh->SetStaticMesh(Cube.Object);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetRelativeLocation(Offset);
        Mesh->SetRelativeScale3D(Scale);
    };
    Panel(TEXT("Base"), FVector(0,0,-85), FVector(.8,1,.15));
    Panel(TEXT("Podium"), FVector(0,0,-42), FVector(.45,.65,.8));
    Panel(TEXT("Screen"), FVector(0,0,30), FVector(.18,1.2,.64));
    Display = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Quest"));
    Display->SetupAttachment(GetRootComponent());
    Display->SetRelativeLocation(FVector(12,0,75));
    Display->SetRelativeRotation(FRotator(45,0,0));
    Display->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
    Display->SetWorldSize(19);
    Display->SetTextRenderColor(FColor::Cyan);
}

void AQuestTerminal::Refresh(const UHeroEquipment& Equipment)
{
    using Quest = UHeroEquipment::EQuest;
    const bool bBase = UGameplayStatics::GetCurrentLevelName(this) == TEXT("MainBase");
    const TCHAR* Label = TEXT("Complete the Training Room\nClick to accept");
    switch (Equipment.TrainingQuest)
    {
        case Quest::Accepted: Label = TEXT("Defeat the final knight"); break;
        case Quest::Ready: Label = bBase ? TEXT("Turn in at the boss room") : TEXT("Click to claim 1,500 XP"); break;
        case Quest::Complete: Label = TEXT("Complete  +1,500 XP"); break;
        default: if (!bBase) Label = TEXT("Accept quest in Main Base"); break;
    }
    Display->SetText(FText::FromString(Label));
}

void AQuestTerminal::Collect(UHeroEquipment& Equipment)
{
    using Quest = UHeroEquipment::EQuest;
    if (UGameplayStatics::GetCurrentLevelName(this) == TEXT("MainBase"))
    {
        if (Equipment.TrainingQuest == Quest::Available) Equipment.TrainingQuest = Quest::Accepted;
    }
    else if (Equipment.TrainingQuest == Quest::Ready)
    {
        if (auto* Player = Cast<APortalPlayerController>(GetWorld()->GetFirstPlayerController()))
        {
            Equipment.TrainingQuest = Quest::Complete;
            Player->GetCombat()->AddXP(1500);
        }
    }
    Equipment.SaveProgress();
    Refresh(Equipment);
}

ATrainingLoot::ATrainingLoot()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    auto* Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Pickup"));
    SetRootComponent(Box);
    Box->SetBoxExtent(FVector(48, 48, 6));
    Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Box->SetCollisionResponseToAllChannels(ECR_Ignore);
    Box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    Box->SetCanEverAffectNavigation(false);

    InitialLifeSpan = 360.f;
}

void ATrainingLoot::Collect(UHeroEquipment& Equipment)
{
    Destroy();
}

ATrainingBling::ATrainingBling()
{
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Gold(TEXT("/Game/Characters/Knights/M_TrainingBling"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Silver(TEXT("/Game/Characters/Knights/M_TrainingSilver"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Sparkle(TEXT("/Game/Characters/Knights/M_BlingSparkle"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane"));
    const FVector Positions[] = {
        {-13, -9, 5}, {10, -11, 5}, {-6, 15, 5}, {13, 10, 10}, {-8, -3, 11}, {6, 1, 16}
    };
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Positions); ++Index)
    {
        auto* Coin = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Coin%d"), Index));
        Coins.Add(Coin);
        Coin->SetupAttachment(RootComponent);
        Coin->SetStaticMesh(Cylinder.Object);
        Coin->SetMaterial(0, Index % 2 ? Silver.Object : Gold.Object);
        Coin->SetRelativeLocation(Positions[Index]);
        Coin->SetRelativeScale3D(FVector(0.24, 0.24, 0.05));
        Coin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Coin->SetCanEverAffectNavigation(false);
        Coin->SetCastShadow(false);
    }
    auto* Glint = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Glint"));
    Glint->SetupAttachment(RootComponent);
    Glint->SetStaticMesh(Plane.Object);
    Glint->SetMaterial(0, Sparkle.Object);
    Glint->SetRelativeLocation(FVector(-10, -10, 20));
    Glint->SetRelativeRotation(FRotator(40, 45, 0));
    Glint->SetRelativeScale3D(FVector(0.25));
    Glint->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Glint->SetCanEverAffectNavigation(false);
    Glint->SetCastShadow(false);
}

void ATrainingBling::BeginPlay()
{
    Super::BeginPlay();
    const int32 Count = FMath::RandRange(4, Coins.Num());
    for (int32 Index = Count; Index < Coins.Num(); ++Index)
        Coins[Index]->SetVisibility(false);
}

void ATrainingBling::Collect(UHeroEquipment& Equipment)
{
    Equipment.CollectBling();
    Super::Collect(Equipment);
}

ATrainingGear::ATrainingGear()
{
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Surface(TEXT("/Game/Characters/Roach/Gear/M_LootCutout"));
    CardMaterial = Surface.Object;
    Card = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Card"));
    Card->SetupAttachment(RootComponent);
    Card->SetStaticMesh(Plane.Object);
    Card->SetRelativeRotation(FRotator(0, 135, 0));
    // Ground gear cards are intentionally compact so loot does not dominate the play space.
    Card->SetRelativeScale3D(FVector(.2875, .2875, 1));
    Card->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Card->SetCanEverAffectNavigation(false);
    Card->SetCastShadow(false);
}

void ATrainingGear::Collect(UHeroEquipment& Equipment)
{
    Equipment.AddGear(Item);
    Super::Collect(Equipment);
}

void ATrainingGear::SetItem(const FHeroGear& Gear, UTexture2D* Art)
{
    Item = Gear;
    if (auto* Surface = Card->CreateDynamicMaterialInstance(0, CardMaterial))
    {
        Surface->SetTextureParameterValue(TEXT("Art"), Art);
        Surface->SetVectorParameterValue(TEXT("Glow"), Item.GetColor());
    }
}

ATrainingXP::ATrainingXP()
{
    PrimaryActorTick.bCanEverTick = true;
    auto* Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Pickup"));
    SetRootComponent(Trigger);
    Trigger->InitSphereRadius(44.f);
    Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
    Trigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    Trigger->SetGenerateOverlapEvents(true);
    Trigger->SetCanEverAffectNavigation(false);
    Trigger->OnComponentBeginOverlap.AddDynamic(this, &ATrainingXP::Collect);

    auto* Orb = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("XP"));
    Orb->SetupAttachment(Trigger);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Glow(TEXT("/Game/Characters/Knights/M_TrainingXP"));
    Orb->SetStaticMesh(Sphere.Object);
    Orb->SetMaterial(0, Glow.Object);
    Orb->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Orb->SetCanEverAffectNavigation(false);
    Orb->SetCastShadow(false);
    Orb->SetRelativeScale3D(FVector(0.32));
    InitialLifeSpan = 60.f;
}

void ATrainingXP::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (IsFlying() || IsActorBeingDestroyed()) return;
    constexpr float PullRadius = 240.f;
    constexpr float PullSpeed = 750.f;
    const FVector Origin = GetActorLocation();
    double Closest = FMath::Square(PullRadius);
    ACharacter* Target = nullptr;
    for (TActorIterator<APortalPlayerController> It(GetWorld()); It; ++It)
    {
        auto* Hero = It->GetCharacter();
        if (!Hero || It->GetCombat()->GetHealth() <= 0.f) continue;
        const double Distance = FVector::DistSquared(Origin, Hero->GetActorLocation());
        if (Distance <= Closest)
        {
            Target = Hero;
            Closest = Distance;
        }
    }
    if (Target)
        SetActorLocation(FMath::VInterpConstantTo(Origin, Target->GetActorLocation(), DeltaSeconds, PullSpeed));
}

void ATrainingXP::Collect(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
    auto* Hero = Cast<ACharacter>(Other);
    auto* Player = Hero ? Cast<APortalPlayerController>(Hero->GetController()) : nullptr;
    if (!Player || Player->GetCombat()->GetHealth() <= 0.f || IsActorBeingDestroyed()) return;
    Player->GetCombat()->AddXP(Player->GetCombat()->GetXPRequired() * XPFraction);
    Destroy();
}

FAnimInstanceProxy* UKnightAnimation::CreateAnimInstanceProxy()
{
    return new FKnightProxy(this);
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
    GetMesh()->SetAnimInstanceClass(UKnightAnimation::StaticClass());
    GetMesh()->SetRelativeLocation(FVector(0, 0, -94));
    GetMesh()->SetRelativeRotation(FRotator(0, -90, 0));
    GetMesh()->SetRelativeScale3D(FVector(1.85));
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Sword = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Sword"));
    Shield = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shield"));
    SwordGrip = CreateDefaultSubobject<USceneComponent>(TEXT("SwordGrip"));
    ShieldGrip = CreateDefaultSubobject<USceneComponent>(TEXT("ShieldGrip"));
    SwordGrip->SetupAttachment(GetMesh(), TEXT("RightHand"));
    ShieldGrip->SetupAttachment(GetMesh(), TEXT("LeftForeArm"));
    ShieldGrip->SetAbsolute(false, true, false);
    SwordGrip->SetRelativeLocation(FVector(0, -0.035, 0));

    SwordGrip->SetAbsolute(false, true, false);

    Sword->SetupAttachment(SwordGrip);
    Shield->SetupAttachment(ShieldGrip);
    Sword->SetStaticMesh(Blade.Object);
    Shield->SetStaticMesh(Guard.Object);
    for (UStaticMeshComponent* Item : {Sword.Get(), Shield.Get()})
    {
        Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Item->SetCanEverAffectNavigation(false);
    }
    // The FBX hand bones carry a scale of 100. Compensate in socket space.
    Sword->SetRelativeScale3D(FVector(0.007));
    Sword->SetRelativeLocation(FVector(0, 0, -0.105));
    Shield->SetRelativeScale3D(FVector(0.0048));
    Shield->SetRelativeRotation(FRotator(0, -90, 0));
    // Center the shield's straps over the forearm, with the face outside the arm.
    Shield->SetRelativeLocation(FVector(0.067, 0, -0.264));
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
    Tier.Health *= PlayerController->GetCombat()->GetLevelHealthScale();
    Grid = Gate;
    Health = Tier.Health;
    Home = GetActorLocation();
    GetMesh()->SetRelativeScale3D(FVector(1.85 * Tier.Size));
    // The animated soles sit above the imported origin in the standing pose.
    const float SoleHeight = 14.65f * Tier.Size;
    GetMesh()->SetRelativeLocation(FVector(0, 0, -GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 2.f - SoleHeight));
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
    if (auto* State = Cast<UKnightAnimation>(GetMesh()->GetAnimInstance()))
    {
        State->Clip = Clip;
        State->Rate = Rate;
        State->bLoop = bLoop;
        ++State->Revision;
    }
}

bool ATrainingKnight::CanSee(const AActor* Hero) const
{
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(this);
    Query.AddIgnoredActor(Hero);
    return !GetWorld()->LineTraceTestByChannel(GetActorLocation(), Hero->GetActorLocation(), ECC_Visibility, Query);
}

bool ATrainingKnight::IsWeakened() const
{
    return GetWorld()->TimeSeconds < WeakenEnd;
}

void ATrainingKnight::Taunt(float Duration)
{
    const float Now = GetWorld()->TimeSeconds;
    if (Health <= 0 || Now < BossTauntReady) return;
    if (Tier.Name == TEXT("Villain")) BossTauntReady = Now + 10.f;
    bReturning = false;
    bEngaged = true;
    TauntEnd = Now + Duration;
}

void ATrainingKnight::Control(float Duration, bool bWeaken, bool bSlow)
{
    if (Health <= 0) return;
    const float Now = GetWorld()->TimeSeconds;
    if (bWeaken) WeakenEnd = Now + 12.f;
    if (Duration <= 0) return;
    if (Tier.Name == TEXT("Villain") && ++StaggerHits < 3)
    {
        if (bSlow) SlowEnd = Now + 4.f;
        return;
    }
    StaggerHits = 0;
    StrikeAt = 0;
    StunEnd = Now + Duration;
    if (bSlow) SlowEnd = StunEnd + 4.f;
    if (Controller) Controller->StopMovement();
    Play(Impact, false);
}

void ATrainingKnight::ApplyHeroControl(float Duration, float Weaken, float Slow, bool bKnockUp)
{
    const float Now = GetWorld()->TimeSeconds;
    if (Weaken > 0) WeakenEnd = FMath::Max(WeakenEnd, Now + Weaken);
    if (Slow > 0) HeroSlowEnd = Now + Slow;
    if (Duration <= 0 || Tier.Name == TEXT("Villain")) return;
    Control(Duration, false, false);
    if (bKnockUp)
    {
        if (Now >= LiftEnd) GroundedMeshOffset = GetMesh()->GetRelativeLocation();
        LiftDuration = Duration;
        LiftEnd = Now + Duration;
    }
    if (bKnockUp || Duration == 1.f) KnockEnd = Now + Duration;
}

bool ATrainingKnight::IsKnockedDown() const
{
    return GetWorld()->TimeSeconds < KnockEnd;
}

void ATrainingKnight::PullToward(FVector Center)
{
    if (Tier.Name == TEXT("Villain") || Health <= 0) return;
    const FVector Offset = Center - GetActorLocation();
    if (Offset.Size2D() <= 90.f) return;
    FHitResult Hit;
    GetCharacterMovement()->SafeMoveUpdatedComponent(Offset.GetSafeNormal2D() * (Offset.Size2D()-90.f),
        GetActorQuat(), true, Hit);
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
    const FVector Elbow = GetMesh()->GetSocketLocation(TEXT("LeftForeArm"));
    const FVector Wrist = GetMesh()->GetSocketLocation(TEXT("LeftHand"));
    const FVector Arm = Wrist - Elbow;
    const FVector Forward = GetActorForwardVector();
    FVector Normal = FVector::CrossProduct(Arm, FVector::UpVector).GetSafeNormal();
    if (FVector::DotProduct(Normal, Forward) < 0.0) Normal *= -1.0;
    const FVector Facing = (Normal + Forward * 0.35).GetSafeNormal();
    const float TargetYaw = FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw, Facing.Rotation().Yaw);
    ShieldYaw = FMath::FInterpTo(ShieldYaw, TargetYaw, DeltaSeconds, 12.f);
    const FRotator GuardRotation(0, GetActorRotation().Yaw + ShieldYaw, 0);
    // Follow the arm without inheriting the full wrist twist during a swing.
    const FVector Outward = GuardRotation.Vector();
    const FVector Center = FMath::Lerp(Elbow, Wrist, 0.5f);
    const double Clearance = FMath::Abs(FVector::DotProduct(Arm, Outward)) * 0.5;
    ShieldGrip->SetWorldLocationAndRotation(Center + Outward * Clearance, GuardRotation);
    const FVector HandUp = GetMesh()->GetSocketTransform(TEXT("RightHand")).GetUnitAxis(EAxis::X);
    const float HandInfluence = 0.18f;
    const FVector BladeUp = (FVector::UpVector + HandUp * HandInfluence).GetSafeNormal();
    SwordGrip->SetWorldRotation(FRotationMatrix::MakeFromZX(BladeUp, GetActorForwardVector()).Rotator());
    if (!Player.IsValid() || Health <= 0.f || !Controller) return;
    ACharacter* Hero = Player->GetCharacter();
    if (!Hero) return;
    const float Now = GetWorld()->TimeSeconds;
    const float Distance = FVector::Dist2D(GetActorLocation(), Hero->GetActorLocation());
    if (Player->GetCombat()->GetHealth() <= 0.f)
    {
        if (bEngaged || bReturning)
        {
            ReturnHome();
            bReturning = false;
            SetActorLocationAndRotation(Home, FRotator(0, 180, 0), false, nullptr, ETeleportType::TeleportPhysics);
            Play(Idle, true);
        }
        return;
    }
    if (LiftEnd > 0.f)
    {
        const float Phase = FMath::Clamp((LiftEnd-Now)/LiftDuration,0.f,1.f);
        GetMesh()->SetRelativeLocation(GroundedMeshOffset + FVector(0,0,80.f*FMath::Sin(PI*Phase)));
        if (Now >= LiftEnd) LiftEnd = 0.f;
    }
    if (Now < StunEnd) return;
    GetCharacterMovement()->MaxWalkSpeed = Now < HeroSlowEnd ? 174.f : Now < SlowEnd ? 203.f : 290.f;
    if (Player->GetCombat()->HasDecoy() && Distance < AggroRange)
    {
        StrikeAt = 0.f;
        const FVector Decoy = Player->GetCombat()->GetDecoyLocation();
        if (FVector::Dist2D(Decoy,GetActorLocation()) <= MeleeRange) Controller->StopMovement();
        else if (auto* AI = Cast<AAIController>(Controller); AI && Now >= NextMove)
        {
            AI->MoveToLocation(Decoy);
            NextMove = Now + .25f;
        }
        return;
    }
    if (bEngaged && Now >= TauntEnd && (FVector::Dist2D(Home, Hero->GetActorLocation()) > LeashRange ||
        FVector::Dist2D(Home, GetActorLocation()) > LeashRange))
    {
        ReturnHome();
    }
    if (bReturning && FVector::Dist2D(Home, GetActorLocation()) <= 45.f)
    {
        Controller->StopMovement();
        bReturning = false;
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
            UGameplayStatics::ApplyDamage(Hero, Tier.Damage * (IsWeakened() ? .9f : 1.f), Controller, this, nullptr);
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
    if (Tier.Name == TEXT("Villain") && Player.IsValid())
    {
        auto* Equipment = Player->GetCombat()->GetEquipment();
        using Quest = UHeroEquipment::EQuest;
        if (Equipment->TrainingQuest == Quest::Accepted) Equipment->TrainingQuest = Quest::Ready;
        Equipment->SaveProgress();
        for (TActorIterator<ALevelPortal> It(GetWorld()); It; ++It)
        {
            It->SpawnBossExit(FVector(3250, 180, 110));
            break;
        }
        if (auto* Terminal = GetWorld()->SpawnActor<AQuestTerminal>(FVector(3250,-180,96), FRotator(0,225,0)))
            Terminal->Refresh(*Equipment);
    }
    const FVector LaunchPoint = GetActorLocation() + FVector(0, 0, 32);
    FActorSpawnParameters Spawn;
    Spawn.bDeferConstruction = true;
    if (Player.IsValid())
    {
        const FVector Ground = GetActorLocation() - FVector(0, 0, 92);
        if (FMath::RandRange(1, 10000) == 1)
        {
            auto* Gear = Player->GetCombat()->GetEquipment();
            ++Gear->UltimateUpgrades;
            Gear->SaveProgress();
        }
        if (auto* Bling = GetWorld()->SpawnActor<ATrainingBling>(LaunchPoint, FRotator::ZeroRotator))
            Bling->Launch(Ground + FVector(0, 130, 0));
        for (int32 Side : {-1, 1})
        {
            auto* Drop = GetWorld()->SpawnActor<ATrainingGear>(LaunchPoint, FRotator::ZeroRotator);
            if (!Drop) continue;
            Drop->Launch(Ground + FVector(Side * 155, 85, 0));
            const auto Slot = static_cast<EGearSlot>(FMath::RandRange(0, 5));
            const auto Quality = static_cast<EGearQuality>(FMath::RandRange(0, 5));
            auto* Equipment = Player->GetCombat()->GetEquipment();
            Drop->SetItem(Equipment->RollGear(Slot, Quality, Equipment->HeroLevel), Equipment->GetIcon(Slot));
        }
    }
    const FVector Origin = GetActorLocation() - FVector(0, 0, 48);
    for (int32 Index = -1; Index <= 1; ++Index)
    {
        const FVector Position = Origin + FVector(Index * 115, -85, 0);
        if (auto* Orb = GetWorld()->SpawnActor<ATrainingXP>(LaunchPoint, FRotator::ZeroRotator, Spawn))
        {
            Orb->Tier = Tier.Name;
            Orb->XPFraction = 0.015f;
            Orb->Launch(Position);
            Orb->FinishSpawning(FTransform(LaunchPoint));
        }
    }
    if (Tier.Name == TEXT("Henchmen") || Tier.Name == TEXT("Villain"))
    {
        if (FMath::FRand() < 0.5f)
        {
            const FVector BonusPosition = Origin + FVector(0, 0, 24);
            if (auto* Bonus = GetWorld()->SpawnActor<ATrainingXP>(LaunchPoint, FRotator::ZeroRotator, Spawn))
            {
                Bonus->Tier = Tier.Name;
                Bonus->XPFraction = 0.04f;
                Bonus->Launch(BonusPosition);
                Bonus->FinishSpawning(FTransform(LaunchPoint));
            }
        }
    }
}

float ATrainingKnight::GetDamageTimeLeft() const
{
    return FMath::Max(0.f, DamageUntil - GetWorld()->TimeSeconds);
}
