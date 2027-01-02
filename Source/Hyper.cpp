#include "HeroCombat.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimInstance.h"
#include "HeroEquipment.h"
#include "LevelPortal.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

bool UHeroCombat::IsHyper() const
{
    return Equipment && Equipment->IsHyper();
}

bool UHeroCombat::IsRose() const
{
    return Equipment && Equipment->IsRose();
}

void UHeroCombat::LoadHeroAssets()
{
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> Model(TEXT("/Game/Characters/Hyper/SKM_HyperManual"));
    HyperMesh = Model.Object;
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> Rose(TEXT("/Game/Characters/Rose/SKM_Rose"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Idle(TEXT("/Game/Characters/Rose/A_RoseIdle"));
    RoseMesh = Rose.Object;
    RoseIdle = Idle.Object;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Arrow(TEXT("/Game/Characters/Hyper/SM_Arrow"));
    ArrowMesh = Arrow.Object;
    for (const TCHAR* Name : {TEXT("FixedStanding"),TEXT("MF_Unarmed_Jog_Fwd"),TEXT("ReadyOverdraw"),TEXT("ReadyOverdraw"),TEXT("BowCycle"),TEXT("Land"),TEXT("Sprint")})
    {
        const FString Path = FString(Name).StartsWith(TEXT("MF_"))
            ? FString::Printf(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jog/%s"), Name)
            : FString::Printf(TEXT("/Game/Characters/Hyper/Animations/A_%s"), Name);
        ConstructorHelpers::FObjectFinder<UAnimSequence> Clip(*Path);
        ArcherClips.Add(Clip.Object);
    }
    for (const TCHAR* Name : {TEXT("Shot"), TEXT("Volley"), TEXT("Dash")})
    {
        const FString Path = FString::Printf(TEXT("/Game/Characters/Hyper/Icons/T_%s"), Name);
        ConstructorHelpers::FObjectFinder<UTexture2D> Art(*Path);
        HyperPowerIcons.Add(Art.Object);
    }
}

void UHeroCombat::ApplyHeroModel()
{
    auto* Hero = Controller->GetCharacter();
    auto* Mesh = Hero->GetMesh();
    if (auto* Anim = Mesh->GetAnimInstance()) Anim->StopAllMontages(0.f);
    ArcherMontage = nullptr;
    ArcherMotion = INDEX_NONE;
    ArcherActionEnd = 0;
    Mesh->SetSkeletalMeshAsset(IsRose() ? RoseMesh.Get() : IsHyper() ? HyperMesh.Get() : RoachMesh.Get());
    // Rose's source mesh is normalized to approximately one centimeter.
    const double Height = IsRose() && RoseMesh ? 2.0 * RoseMesh->GetBounds().BoxExtent.Z : 0.0;
    Mesh->SetRelativeScale3D(Height > SMALL_NUMBER ? FVector(178.0 / Height) : OriginalMeshScale);
    Mesh->SetVisibility(true);
    if (IsRose()) Mesh->PlayAnimation(RoseIdle, true);
    else if (Mesh->GetAnimationMode() == EAnimationMode::AnimationSingleNode)
        Mesh->SetAnimInstanceClass(OriginalAnimClass);
    for (auto& Part : Bow) Part->DestroyComponent();
    Bow.Reset();
    for (auto& Arrow : FlightArrows) Arrow->DestroyComponent();
    FlightArrows.Reset();
    if (NockedArrow) NockedArrow->DestroyComponent();
    NockedArrow = nullptr;
    if (!IsHyper()) return;
    auto* ArrowMaterial = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Characters/Hyper/M_ArrowComic.M_ArrowComic"));
    NockedArrow = NewObject<UStaticMeshComponent>(Hero);
    NockedArrow->SetStaticMesh(ArrowMesh);
    NockedArrow->SetMaterial(0,ArrowMaterial);
    NockedArrow->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    NockedArrow->SetCanEverAffectNavigation(false);
    NockedArrow->SetCastShadow(false);
    NockedArrow->SetVisibility(false);
    NockedArrow->RegisterComponent();
    for (int32 i = 0; i < 6; ++i)
    {
        auto* Arrow = NewObject<UStaticMeshComponent>(Hero);
        Arrow->SetStaticMesh(ArrowMesh);
        Arrow->SetMaterial(0,ArrowMaterial);
        Arrow->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Arrow->SetCanEverAffectNavigation(false);
        Arrow->SetCastShadow(false);
        Arrow->SetVisibility(false);
        Arrow->RegisterComponent();
        FlightArrows.Add(Arrow);
    }
    auto* Shaft = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto* Wood = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Characters/Hyper/M_Wood.M_Wood"));
    auto* Grip = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Characters/Hyper/M_Grip.M_Grip"));
    auto* Silver = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Characters/Hyper/M_Silver.M_Silver"));
    auto* Handle = NewObject<UStaticMeshComponent>(Hero);
    Handle->SetupAttachment(Mesh,TEXT("hand_l"));
    Handle->SetUsingAbsoluteRotation(true);
    const FTransform Wrist = Mesh->GetSocketTransform(TEXT("hand_l"));
    const FVector Knuckles = Wrist.InverseTransformPosition(Mesh->GetSocketLocation(TEXT("middle_01_l")));
    Handle->SetRelativeLocation(Knuckles * .65f);
    Handle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Handle->SetCanEverAffectNavigation(false);
    Handle->RegisterComponent();
    Bow.Add(Handle);
    const auto Segment = [&](FVector A, FVector B, float Diameter, UMaterialInterface* Material)
    {
        auto* Part = NewObject<UStaticMeshComponent>(Hero);
        Part->SetupAttachment(Handle);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetStaticMesh(Shaft);
        Part->SetMaterial(0,Material);
        Part->SetRelativeScale3D(FVector(Diameter,Diameter,(B-A).Size()+.4f)/100.f);
        Part->RegisterComponent();
        Bow.Add(Part);
        // Keep the limbs upright while the grip follows the left hand.
        const FVector Mid = (A+B)*.5f;
        const FVector Direction = B-A;
        Part->SetRelativeLocation(Mid);
        Part->SetRelativeRotation(FRotationMatrix::MakeFromZ(Direction).Rotator());
    };
    Segment(FVector(0,0,-9),FVector(0,0,9),3.7f,Grip);
    for (float Side : {-1.f,1.f})
    {
        FVector Previous(0,0,9*Side);
        for (int32 i = 1; i <= 8; ++i)
        {
            const float T = i/8.f;
            const FVector Point(-22.f*T*T,0,Side*(9+53*T));
            Segment(Previous,Point,3.f-T,i == 1 || i == 8 ? Silver : Wood);
            Previous = Point;
        }
    }
    for (float Side : {-1.f,1.f})
        Segment(FVector(-22,0,Side*62),FVector(-22,0,0),.6f,Grip);
    Handle->SetVisibility(false,true);
}

void UHeroCombat::SwitchHero(EHeroId Hero)
{
    if (!CanEditPowers() || !HyperMesh) return;
    if (bInPractice) Swap(Slots,PracticeSlots);
    bInPractice = false;
    PracticeSlots.Reset();
    CancelAttack();
    ResetPowers();
    Controller->StopMovement();
    if (ShieldShell) ShieldShell->SetVisibility(false);
    ShieldPoints = ShieldExpires = 0;
    ArrowEnds.Reset();
    DamageNumbers.Reset();
    Equipment->SwitchHero(Hero);
    ReloadProgress();
    RestoreLoadout();
    Health = GetMaxHealth();
    Energy = GetMaxEnergy();
    DashCharges = MaxDashCharges;
    NextAttack = ShieldReady = DashPunchReady = RecoveryReady = 0;
    ApplyHeroModel();
    LandingTime = .65f;
    if (IsHyper()) PlayAnimation(ArcherClips[5], LandingTime);
    UpdateLanding(0);
}

void UHeroCombat::UpdateLanding(float DeltaTime)
{
    LandingTime = FMath::Max(0.f,LandingTime-DeltaTime);
    auto* Mesh = Controller->GetCharacter()->GetMesh();
    const float Height = 650.f * FMath::Square(FMath::Max(0.f, LandingTime-.15f)/.5f);
    const float Crouch = IsHyper() || IsRose() ? 0.f : 24.f * FMath::Sin(PI * FMath::Clamp(LandingTime/.15f,0.f,1.f));
    Mesh->SetRelativeLocation(MeshOffset + FVector(0,0,Height-Crouch));
}

bool UHeroCombat::IsBowRaised() const
{
    return IsHyper() && Health > 0.f && !IsLanding() && !IsDashing()
        && (GetWorld()->TimeSeconds < ArcherActionEnd || (bStationary && (bBasicHeld || bPunchHeld)));
}

void UHeroCombat::UpdateHyperAnimation()
{
    if (!IsHyper()) return;
    const bool bRaised = IsBowRaised();
    if (Bow.Num() && Bow[0]->IsVisible() != bRaised) Bow[0]->SetVisibility(bRaised,true);
    if (IsLanding() || IsDashing() || Health <= 0) return;
    auto* Anim = Controller->GetCharacter()->GetMesh()->GetAnimInstance();
    if (!Anim) return;
    const auto* Movement = Controller->GetCharacter()->GetCharacterMovement();
    const bool bRunning = Movement->Velocity.SizeSquared2D() > FMath::Square(30.f)
        || Movement->GetCurrentAcceleration().SizeSquared2D() > 0.f;
    const int32 Motion = bRaised ? 2 : bRunning ? 1 : 0;
    if (bRaised && ArcherMotion == 4 && ArcherMontage && Anim->Montage_IsPlaying(ArcherMontage)) return;
    if (ArcherMotion == Motion && ArcherMontage && Anim->Montage_IsPlaying(ArcherMontage)) return;
    ArcherMotion = Motion;
    auto* Clip = ArcherClips[Motion].Get();
    if (Clip) ArcherMontage = Anim->PlaySlotAnimationAsDynamicMontage(
        Clip, TEXT("DefaultSlot"), .04f, .04f, 1.f, bRaised ? 1 : 1000);
}

void UHeroCombat::UpdateArrows()
{
    if (!ArrowMesh || FlightArrows.IsEmpty()) return;
    const float Fade = GetArrowFade();
    const auto Bounds = ArrowMesh->GetBounds();
    const float Scale = ArrowLength / FMath::Max(.001f, 2.f * Bounds.BoxExtent.Z);
    const float Age = GetWorld()->TimeSeconds - ArrowTime;
    const bool bRaised = IsBowRaised();
    FVector Nock;
    if (bRaised)
    {
        const auto* Mesh = Controller->GetCharacter()->GetMesh();
        const FTransform Grip = Bow[0]->GetComponentTransform();
        const FVector Fingers = FMath::Lerp(Mesh->GetSocketLocation(TEXT("hand_r")),
            Mesh->GetSocketLocation(TEXT("middle_01_r")), .65f);
        const double Depth = FMath::Clamp(-Grip.InverseTransformPosition(Fingers).X, 22., 82.);
        const FVector Center(-Depth,0,0);
        Nock = Grip.TransformPosition(Center);
        for (int32 i = 0; i < 2; ++i)
        {
            auto* String = Bow[Bow.Num()-2+i].Get();
            const FVector Tip(-22,0,i == 0 ? -62 : 62);
            String->SetRelativeLocationAndRotation((Tip+Center)*.5, FRotationMatrix::MakeFromZ(Tip-Center).Rotator());
            String->SetRelativeScale3D(FVector(.006,.006,(Tip-Center).Size()/100.));
        }
    }
    const bool bReload = bRaised && Age > .035f;
    NockedArrow->SetVisibility(bReload);
    if (bReload)
    {
        const FVector Forward = (Bow[0]->GetComponentLocation()-Nock).GetSafeNormal();
        const FQuat Rotation = FRotationMatrix::MakeFromZ(Forward).ToQuat();
        const FVector Size(Scale*1.65f,Scale*1.65f,Scale);
        const FVector Pivot = Nock - Rotation.RotateVector((Bounds.Origin - FVector(0,0,Bounds.BoxExtent.Z)) * Size);
        NockedArrow->SetWorldTransform(FTransform(Rotation,Pivot,Size));
    }
    for (int32 i = 0; i < FlightArrows.Num(); ++i)
    {
        auto* Arrow = FlightArrows[i].Get();
        const bool bVisible = Fade > 0.f && ArrowEnds.IsValidIndex(i);
        Arrow->SetVisibility(bVisible);
        if (!bVisible) continue;
        const FVector Direction = (ArrowEnds[i] - ArrowOrigin).GetSafeNormal();
        if (Direction.IsNearlyZero()) continue;
        const FQuat Rotation = FRotationMatrix::MakeFromZ(Direction).ToQuat();
        const FVector Tip = FMath::Lerp(ArrowOrigin,ArrowEnds[i],1.f-Fade);
        const FVector Size(Scale*1.65f, Scale*1.65f, Scale);
        const FVector Pivot = Tip - Rotation.RotateVector((Bounds.Origin + FVector(0,0,Bounds.BoxExtent.Z)) * Size);
        Arrow->SetWorldTransform(FTransform(Rotation,Pivot,Size));
    }
}

float UHeroCombat::GetArrowFade() const
{
    return FMath::Clamp(1.f - (GetWorld()->TimeSeconds-ArrowTime)/.16f,0.f,1.f);
}

void UHeroCombat::FireArrows()
{
    const bool bVolley = Swing == EHeroAbility::PowerPunch;
    Swing = EHeroAbility::Empty;
    if (bVolley && !HasResources(EHeroAbility::PowerPunch)) return;
    auto* Hero = Controller->GetCharacter();
    const FVector Origin = Hero->GetActorLocation();
    if (!bStationary && !Target.IsValid()) return;
    const FVector Aim = (bStationary || bMobileAim ? AimPoint : Target->GetActorLocation()) - Origin;
    const FVector Direction = Aim.GetSafeNormal2D();
    if (Direction.IsNearlyZero()) return;
    const float Now = GetWorld()->TimeSeconds;
    const float Interval = 1.f / GetAttackSpeed();
    ArcherActionEnd = Now + Interval + .08f;
    ArcherMotion = 4;
    if (auto* Anim = Hero->GetMesh()->GetAnimInstance(); Anim && ArcherClips[4])
    {
        auto* Cycle = ArcherClips[4].Get();
        ArcherMontage = Anim->PlaySlotAnimationAsDynamicMontage(
            Cycle, TEXT("DefaultSlot"), .015f, .015f, Cycle->GetPlayLength()/Interval);
    }
    UpdateHyperAnimation();
    ArrowOrigin = Bow[0]->GetComponentLocation();
    ArrowTime = GetWorld()->TimeSeconds;
    ArrowEnds.Reset();
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(Hero);
    const auto Enemies = NearbyEnemies(Origin,DashDistance);
    bRedlineShot = Now < RedlineEnd && FVector::Dist2D(Origin,LastArrowPosition) >= (HasChoice(10) ? 200.f : 300.f);
    LastArrowPosition = Origin;
    if (bVolley) Energy -= GetPowerCost(EHeroAbility::PowerPunch);
    else Energy = FMath::Min(GetMaxEnergy(),Energy + GetMaxEnergy() * .05f);
    TMap<AActor*,int32> Hits;
    const float Spread = HasChoice(0) ? 5.f : 10.f;
    for (int32 i = 0; i < (bVolley ? 6 : 1); ++i)
    {
        const FVector Ray = Direction.RotateAngleAxis(bVolley ? (i - 2.5f)*Spread : 0.f,FVector::UpVector);
        AActor* Victim = nullptr;
        float Distance = DashDistance;
        for (auto* Enemy : Enemies)
        {
            const FVector Offset = Enemy->GetActorLocation()-Origin;
            const float Along = FVector::DotProduct(Offset,Ray);
            if (Along <= 0 || Along > Distance || (Offset-Ray*Along).Size2D() > 65.f) continue;
            if (!bVolley && !bStationary && !bMobileAim && Enemy != Target.Get()) continue;
            Victim = Enemy;
            Distance = Along;
        }
        FVector End = Victim ? Victim->GetActorLocation() : Origin+Ray*Distance;
        FHitResult Hit;
        if (GetWorld()->LineTraceSingleByChannel(Hit,Origin,End,ECC_Visibility,Query) && Hit.GetActor() != Victim)
        {
            End = Hit.ImpactPoint;
            Victim = nullptr;
        }
        ArrowEnds.Add(End);
        if (Victim && Hits.FindOrAdd(Victim)++ < 3 && HitEnemy(Victim,FMath::FRandRange(10.f,20.f),bVolley ? EHeroAbility::PowerPunch : EHeroAbility::Basic))
        {
            if (bRedlineShot) Energy = FMath::Min(GetMaxEnergy(),Energy+.05f*GetMaxEnergy());
            bRedlineShot = false;
            const auto& Stats = Equipment->GetTotal();
            Health = FMath::Min(GetMaxHealth(),Health+Stats[EHeroStat::HealthOnHit]);
            Energy = FMath::Min(GetMaxEnergy(),Energy+Stats[EHeroStat::EnergyOnHit]-Equipment->GetBase()[EHeroStat::EnergyOnHit]);
        }
    }
    bRedlineShot = false;
    UpdateArrows();
}
