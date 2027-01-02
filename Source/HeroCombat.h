#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/DamageType.h"
#include "InputCoreTypes.h"
#include "HeroCombat.generated.h"

enum class EHeroId : uint8;
class APortalPlayerController;
class UAnimMontage;
class UAnimInstance;
class UAnimSequence;
class UStaticMeshComponent;
class UTexture2D;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;
class USkeletalMesh;
class UHeroEquipment;

UENUM()
enum class EHeroAbility : uint8
{
    Empty, Basic, PowerPunch, Dash, Shield, DashPunch, EnergyRecovery,
    Pursuit, Frenzy, Run, Heavy, Challenge, Rebound, Slam, Relentless, Payback, Storm, Ultimate, Count
};

enum class ERoachTalent : uint8
{
    Slipstream, HardenedShell, Counterattack, SecondWind, ReinforcedRecovery, KineticReturn,
    Quickstep, Lockdown, Intercept, BrutalStorm, HardCounter, Momentum, FullThrottle, ShellGuard, Aftershock
};

struct FRoachPower
{
    const TCHAR* Name;
    int32 Level;
    float Minimum, Maximum, Energy, Cooldown;
    const TCHAR* Description;
};

struct FRoachTalent
{
    const TCHAR* Name;
    const TCHAR* Description;
};

struct FDamageNumber
{
    FVector Location;
    FVector2D Offset;
    float Time = 0.f;
    float Damage = 0.f;
    bool bCritical = false;
    bool bBrutal = false;
};

UCLASS()
class URoachPoisonDamage : public UDamageType
{
    GENERATED_BODY()
};

USTRUCT()
struct FHeroSlot
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere)
    FKey Key;

    UPROPERTY(EditAnywhere)
    EHeroAbility Ability = EHeroAbility::Empty;
};

UCLASS()
class ATrainingTarget : public AActor
{
    GENERATED_BODY()

public:
    ATrainingTarget();
    virtual float TakeDamage(float Amount, const FDamageEvent& Event, AController* Instigator, AActor* Causer) override;
    virtual void Tick(float DeltaSeconds) override;
    float GetHealth() const { return Health; }
    float GetLastDamage() const { return LastDamage; }
    float GetDamageTimeLeft() const;
    static constexpr float MaxHealth = 1000000.f;
    void MakePracticeTarget();
    void SetPracticeMovement(int32 Route);
    int32 GetPracticeRoute() const { return PracticeRoute; }
    bool IsPracticeTarget() const { return bPracticeTarget; }

private:
    void ResetTarget();

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Visual;
    UPROPERTY()
    TObjectPtr<USkeletalMeshComponent> Manny;
    UPROPERTY()
    TObjectPtr<UAnimSequence> WalkClip;
    bool bPracticeTarget = false;
    int32 PracticeRoute = INDEX_NONE;
    FVector RouteOrigin = FVector::ZeroVector;
    float RouteTime = 0.f;
    float Health = MaxHealth;
    float HitTime = 0.f;
    float LastDamage = 0.f;
    float DamageUntil = 0.f;
    FTimerHandle ResetTimer;
};

UCLASS(Config=Game, DefaultConfig)
class UHeroCombat : public UActorComponent
{
    GENERATED_BODY()

public:
    UHeroCombat();
    void Initialize(APortalPlayerController* Owner);
    bool IsHyper() const;
    bool IsLanding() const { return LandingTime > 0.f; }
    void SwitchHero(EHeroId Hero);
    bool IsRose() const;
    const FRoachPower& HeroPower(EHeroAbility Ability) const;
    const FRoachTalent& HeroTalent(int32 Index) const;
    bool HasChoice(int32 Index) const;
    void SetRoseStance(bool bTank);
    bool CanShootMoving() const;
    bool IsOrbiting() const { return IsStormActive() && !IsRose(); }
    bool IsRoach() const { return !IsRose() && !IsHyper(); }
    float GetDamageReduction() const;
    float GetDodgeChance() const;
    float GetPowerCost(EHeroAbility Ability) const;
    float GetSignatureHealing(int32 Rank) const;
    float GetStormDuration() const;
    float GetShieldCapacity() const;
    void SetPowerAim(FVector Point) { AimPoint = Point; }
    void SetMobileAim(bool bMobile) { bMobileAim = bMobile; }
    bool HasDecoy() const;
    FVector GetDecoyLocation() const { return DecoyLocation; }
    float GetBlastFade() const;
    FVector GetBlastEnd() const { return BlastEnd; }
    bool IsTwinBlast() const { return bTwinBlast; }
    int32 GetUppercutCharges() const;
    FString GetCastTotal(EHeroAbility Ability, int32 Rank) const;
    void LoadHeroAssets();
    const TArray<FVector>& GetArrowEnds() const { return ArrowEnds; }
    FVector GetArrowOrigin() const { return ArrowOrigin; }
    float GetArrowFade() const;
    void Respawn();
    FString GetBasicDamageRange() const;
    EHeroAbility AbilityForKey(FKey Key) const;
    void SelectTarget(AActor* Target, EHeroAbility Ability);
    void AimStationary(const FHitResult& Hit, EHeroAbility Ability);
    bool IsStationary() const { return bStationary; }
    void ReleaseAbility(EHeroAbility Ability);
    void CancelAttack();
    void RequestPowerPunch();
    void Dash(const FVector& Direction);
    static constexpr int32 DashPunchLevel = 8;
    static constexpr int32 RecoveryLevel = 12;
    void RecoverEnergy();
    bool HasRecovery() const { return Level >= RecoveryLevel || bCombatPreview || bInPractice; }
    bool IsCombatPreview() const { return bCombatPreview; }
    bool IsInPractice() const { return bInPractice; }
    bool HasDashPunch() const { return Level >= DashPunchLevel || bCombatPreview || bInPractice; }
    void PreviewDamageNumbers();
    void BeginDashPunch();
    bool ReleaseDashPunch(const FVector& Direction);
    bool IsCharging() const { return ChargeStart >= 0.f; }
    float GetChargeFraction() const;
    const TArray<FDamageNumber>& GetDamageNumbers() const { return DamageNumbers; }
    void ActivateShield();
    void UseMedkit();
    float GetMedkitCooldown() const;
    enum EBinding : int32 { SlotA, SlotS, SlotD, SlotF, SlotG, SlotH, Travel, Ultimate, Medkit, PowersMenu, SheetMenu, BindingCount };
    FKey GetBinding(int32 Index) const { return Bindings[Index]; }
    FKey GetMedkitKey() const { return GetBinding(Medkit); }
    void SetBinding(int32 Index, FKey Key);
    void ResetBindings();
    static bool IsBindable(FKey Key);
    float GetShieldPoints() const;
    void Update(float DeltaTime);
    AActor* GetTarget() const { return Target.Get(); }
    bool IsAttacking() const
    {
        return Swing != EHeroAbility::Empty || Queued != EHeroAbility::Empty || bBasicHeld || bPunchHeld;
    }
    float GetCooldownSeconds(EHeroAbility Ability) const;
    bool HasResources(EHeroAbility Ability) const;
    float GetEnergy() const { return Energy; }
    void CollectTrainingXP();
    void AddXP(float Amount);
    void ReloadProgress();
    void SetTestLevel(int32 NewLevel);
    static const FRoachPower& Power(EHeroAbility Ability);
    static const FRoachTalent& Talent(ERoachTalent Choice);
    static int32 TalentLevel(int32 Tier);
    bool HasTalent(ERoachTalent Choice) const;
    void SelectTalent(ERoachTalent Choice);
    bool IsUnlocked(EHeroAbility Ability) const;
    bool CastPower(EHeroAbility Ability, AActor* Enemy);
    bool HasPowerTarget() const { return PowerTarget.IsValid(); }
    void UpgradeUltimate();
    FString DamageRange(EHeroAbility Ability, int32 Rank, bool bAftershock = false) const;
    float GetAttackSpeed() const;
    float GetRelentlessRemaining() const;
    float GetRelentlessCritBonus() const { return GetRelentlessRemaining() > 0.f ? 5.f : 0.f; }
    static constexpr float RelentlessDuration = 10.f;
    float GetMovementSpeed() const;
    float GetDefenseBonus() const;
    float GetStoredDamage() const { return StoredDamage; }
    float GetPaybackDamage() const { return PaybackDamage; }
    bool IsUltimateActive() const;
    bool IsStormActive() const { return StormStart >= 0.f; }
    FVector GetStormCenter() const { return StormCenter; }
    float GetStormElapsed() const;
    int32 GetLevel() const { return Level; }
    float GetLevelHealthScale() const { return 1.f + (Level - 1) * HealthGrowth; }
    float GetXP() const { return XP; }
    float GetXPRequired() const;
    float GetLevelProgress() const { return LevelProgress; }
    float GetHealth() const { return Health; }
    float GetWaveProgress() const;
    UHeroEquipment* GetEquipment() const { return Equipment; }
    FVector GetWaveOrigin() const { return WaveOrigin; }
    FVector GetWaveDirection() const { return WaveDirection; }
    static constexpr float WaveRange = 180.f;
    static constexpr float WaveHalfAngle = 30.f;
    bool IsEnergyFlashing() const;
    bool IsDashing() const;
    int32 GetDashCharges() const { return DashCharges; }
    int32 GetMaxDashCharges() const { return MaxDashCharges; }
    const TArray<FHeroSlot>& GetSlots() const { return Slots; }
    bool CanEditPowers() const;
    void AssignPower(EHeroAbility Ability, int32 Destination);
    UTexture2D* GetSlotIcon(const FHeroSlot& Slot) const;
    UTexture2D* GetTalentIcon(int32 Index) const;
    float GetMaxEnergy() const;
    float GetMaxHealth() const;


private:
    void ApplyHeroModel();
    void UpdateLanding(float DeltaTime);
    void FireArrows();
    void UpdateArrows();
    UPROPERTY(Config, EditAnywhere, Category="Hyper", meta=(ClampMin="1"))
    float ArrowLength = 75.f;
    UPROPERTY()
    TObjectPtr<UStaticMesh> ArrowMesh;
    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> FlightArrows;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> NockedArrow;
    bool IsBowRaised() const;
    void UpdateHyperAnimation();
    UPROPERTY()
    TArray<TObjectPtr<UAnimSequence>> ArcherClips;
    UPROPERTY()
    TObjectPtr<UAnimMontage> ArcherMontage;
    int32 ArcherMotion = INDEX_NONE;
    float ArcherActionEnd = 0;
    float LandingTime = 0.f;
    FVector MeshOffset = FVector::ZeroVector;
    FVector OriginalMeshScale = FVector::OneVector;
    float ArrowTime = 0.f;
    FVector ArrowOrigin = FVector::ZeroVector;
    TArray<FVector> ArrowEnds;
    UPROPERTY()
    TObjectPtr<USkeletalMesh> RoachMesh;
    UPROPERTY()
    TObjectPtr<USkeletalMesh> HyperMesh;
    UPROPERTY()
    TObjectPtr<USkeletalMesh> RoseMesh;
    UPROPERTY()
    TObjectPtr<UAnimSequence> RoseIdle;
    UPROPERTY()
    TSubclassOf<UAnimInstance> OriginalAnimClass;
    UPROPERTY()
    TArray<TObjectPtr<UTexture2D>> HyperPowerIcons;
    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> Bow;
    FKey Bindings[BindingCount];
    void LoadBindings();
    void ApplyBindings(bool bSave);
    bool InRange() const;
    void UnlockShield();
    void StartAttack();
    void ResolveHit();
    UAnimMontage* PlayAnimation(UAnimSequence* Clip, float Duration);
    void UpdateDash(float DeltaTime);
    bool HitEnemy(AActor* Enemy, float BaseDamage, EHeroAbility Ability = EHeroAbility::Empty, float Extra = 0.f);
    void UpdatePowers(float DeltaTime);
    void ResetPowers();
    void ApplyShield(float Capacity, float Duration);
    void TickStorm();
    void RestoreLoadout();
    void FillHeroSlots(TArray<FHeroSlot>& Bar);
    bool CastHeroPower(EHeroAbility Ability, AActor* Enemy);
    void UpdateHeroPowers(float DeltaTime);
    void ResetHeroPowers();
    void FireRoseBasic();
    void FireHeroShot(EHeroAbility Ability, AActor* Enemy, float Charge = 0.f);
    void ReleaseDeadeye();
    void TickHeroStorm();
    void PulseRose(bool bFinal);
    void HealRose(float Amount, bool bOverflow);
    void ShowBlast(FVector End, bool bTwin);
    void StartOverclock();
    void HandleDodge(AActor* Attacker);
    void HandleCounterforce();
    bool HasNova(AActor* Enemy) const;
    float GetAttackRange() const;
    float GetHeroModifier(EHeroAbility Ability, AActor* Enemy) const;
    bool bMobileAim = false;
    EHeroAbility HeldPower = EHeroAbility::Empty;
    bool bTwinBlast = false;
    bool bFollowThrough = false;
    bool bDodgeRefund = false;
    bool bForcedBrutal = false;
    bool bRedlineShot = false;
    bool bFullCharge = false;
    bool bOverflowShield = false;
    float BlastEndTime = 0.f;
    FVector BlastEnd = FVector::ZeroVector;
    float OverclockEnd = 0.f;
    float RedlineEnd = 0.f;
    FVector LastArrowPosition = FVector::ZeroVector;
    float DodgeEnd = 0.f;
    float CounterReady = 0.f;
    float GuardEnd = 0.f;
    float MedkitGuardEnd = 0.f;
    float FeedbackEnd = 0.f;
    float SupernovaReady = 0.f;
    float UppercutRecharge = 0.f;
    float UltimateBlast = 0.f;
    float DecoyEnd = 0.f;
    FVector DecoyLocation = FVector::ZeroVector;
    float BeamTick = 0.f;
    int32 SignatureHeals = 0;
    float RegenTick = 0.f;
    int32 RegenTicks = 0;
    struct FTimedHit
    {
        EHeroAbility Ability;
        TWeakObjectPtr<AActor> Enemy;
        FVector Center;
        float Next, Interval;
        int32 Remaining;
    };
    TArray<FTimedHit> TimedHits;
    void QueueHits(EHeroAbility Ability, AActor* Enemy, FVector Center, int32 Hits, float Interval);
    void TickTimedHits();
    void RunKitChecks();
    void FinishUltimate();
    float DamageModifier(EHeroAbility Ability, AActor* Enemy) const;
    float RankScale(int32 Rank) const;
    TArray<AActor*> NearbyEnemies(FVector Center, float Radius) const;
    bool RushTo(AActor* Enemy);
    float ReadyTimes[int32(EHeroAbility::Count)]{};
    float RunStart = -1.f;
    float FrenzyTick = 0.f;
    bool bFrenzy = false;
    TWeakObjectPtr<AActor> PowerTarget;
    EHeroAbility PendingPower = EHeroAbility::Empty;
    FVector ChaseGoal = FVector::ZeroVector;
    float NextChaseUpdate = 0.f;
    float ChaseProgressTime = 0.f;
    FVector LastChasePosition = FVector::ZeroVector;
    bool bChasing = false;
    bool ApproachTarget(AActor* Enemy, float Range);
    void StopPowerChase();
    bool IsTargetedPower(EHeroAbility Ability) const;
    int32 UppercutSpent = 0;
    float FlightHeight = 0.f;
    float LastPulse = 0.f;
    float MoveEnd = 0.f;
    FVector MoveDestination = FVector::ZeroVector;
    TWeakObjectPtr<AActor> MoveVictim;
    EHeroAbility MovePower = EHeroAbility::Empty;
    void TickHeroMove(float DeltaTime);
    float PowerRange(EHeroAbility Ability) const;
    float StormStart = -1.f;
    int32 StormTicks = 0;
    FVector StormCenter = FVector::ZeroVector;
    TMap<TWeakObjectPtr<AActor>,int32> StormHits;
    TSet<TWeakObjectPtr<AActor>> CenterHits;
    float UltimateEnd = 0.f;
    float StoredDamage = 0.f;
    TSet<TWeakObjectPtr<AActor>> Attackers;
    float PaybackDamage = 0.f;
    float DefenseEnd = 0.f;
    float MomentumDefenseEnd = 0.f;
    float HardenedEnd = 0.f;
    float ThrottleEnd = 0.f;
    float RecoveryHealTick = 0.f;
    int32 RecoveryHeals = 0;
    float QuickstepReady = 0.f;
    float KineticEnergy = 0.f;
    float RelentlessExpires = 0.f;
    bool bCounterattack = false;
    bool bMomentum = false;
    float PunchMultiplier = 1.f;
    float ShieldDurationActive = 0.f;
    void HitDashPath(const FVector& Start, const FVector& End);
    TArray<FDamageNumber> DamageNumbers;
    TSet<TWeakObjectPtr<AActor>> DashHits;
    float ChargeStart = -1.f;
    bool bCombatPreview = false;
    bool bInPractice = false;
    bool bHasPracticeRoom = false;
    TArray<FHeroSlot> PracticeSlots;
    void SpawnPracticeRoom();
    void UpdatePracticeRoom();
    float DashPunchReady = 0.f;
    float RecoveryReady = 0.f;
    float DashPunchDamage = 0.f;
    static constexpr float DashPunchCost = 150.f;
    static constexpr float DashPunchRange = 1250.f;
    static constexpr float ChargeDuration = 1.5f;
    UFUNCTION()
    void OnHeroDamaged(AActor* Actor, float Damage, const UDamageType* Type, AController* Instigator, AActor* Causer);

    UPROPERTY(Config, EditAnywhere, Category="Combat")
    TArray<FHeroSlot> Slots;
    UPROPERTY(Config, EditAnywhere, Category="Combat")
    float AttackRange = 150.f;
    UPROPERTY(Config, EditAnywhere, Category="Combat")
    int32 BasicDamageMin = 10;
    UPROPERTY(Config, EditAnywhere, Category="Combat")
    int32 BasicDamageMax = 20;
    UPROPERTY(Config, EditAnywhere, Category="Combat")
    float PunchCost = 30.f;
    UPROPERTY(Config, EditAnywhere, Category="Combat")
    int32 PunchDamageMin = 15;
    UPROPERTY(Config, EditAnywhere, Category="Combat")
    int32 PunchDamageMax = 30;
    UPROPERTY(Config, EditAnywhere, Category="Combat")
    float DashDistance = 1000.f;
    UPROPERTY(Config, EditAnywhere, Category="Combat")
    float DashDuration = 0.45f;
    UPROPERTY(Config, EditAnywhere, Category="Combat", meta=(ClampMin="1"))
    int32 MaxDashCharges = 3;
    UPROPERTY(Config, EditAnywhere, Category="Combat", meta=(ClampMin="0.01"))
    float DashRechargeSeconds = 3.f;
    UPROPERTY(Config, EditAnywhere, Category="Combat", meta=(ClampMin="0.01"))
    float ShieldDuration = 5.f;
    UPROPERTY(Config, EditAnywhere, Category="Combat", meta=(ClampMin="0.01"))
    float ShieldCooldown = 12.f;
    UPROPERTY(Config, EditAnywhere, Category="Combat", meta=(ClampMin="0.01", ClampMax="1"))
    float MedkitHealFraction = 0.3f;
    UPROPERTY(Config, EditAnywhere, Category="Combat", meta=(ClampMin="0.01"))
    float MedkitCooldown = 10.f;
    UPROPERTY(Config, EditAnywhere, Category="Combat")
    FKey MedkitKey = EKeys::M;

    UPROPERTY()
    TObjectPtr<APortalPlayerController> Controller;
    UPROPERTY()
    TObjectPtr<UHeroEquipment> Equipment;
    UPROPERTY()
    TArray<TObjectPtr<UAnimSequence>> Attacks;
    UPROPERTY()
    TObjectPtr<UAnimSequence> PunchClip;
    UPROPERTY()
    TObjectPtr<UAnimSequence> DashClip;
    UPROPERTY()
    TObjectPtr<UAnimMontage> DashMontage;
    UPROPERTY()
    TObjectPtr<UTexture2D> BasicIcon;
    UPROPERTY()
    TObjectPtr<UTexture2D> PunchIcon;
    UPROPERTY()
    TObjectPtr<UTexture2D> ShieldIcon;
    UPROPERTY()
    TObjectPtr<UStaticMesh> ShieldMesh;
    UPROPERTY()
    TObjectPtr<UMaterialInterface> ShieldMaterial;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> ShieldShell;
    UPROPERTY()
    TObjectPtr<class UPoseableMeshComponent> KneelingPose;
    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> ShieldGlow;
    UPROPERTY()
    TObjectPtr<UTexture2D> DashIcon;
    UPROPERTY()
    TObjectPtr<UTexture2D> DashPunchIcon;
    UPROPERTY()
    TObjectPtr<UTexture2D> RecoveryIcon;
    UPROPERTY()
    TObjectPtr<UAnimSequence> RoseDoubleBlastHold;
    UPROPERTY()
    TArray<TObjectPtr<UTexture2D>> PowerIcons;
    UPROPERTY()
    TArray<TObjectPtr<UTexture2D>> RosePowerIcons;
    UPROPERTY()
    TArray<TObjectPtr<UTexture2D>> TalentIcons;
    UPROPERTY()
    TArray<TObjectPtr<UTexture2D>> RoseTalentIcons;
    TWeakObjectPtr<AActor> Target;
    EHeroAbility Queued = EHeroAbility::Empty;
    EHeroAbility Swing = EHeroAbility::Empty;
    FVector DashDirection = FVector::ZeroVector;
    FVector AimPoint = FVector::ZeroVector;
    float Energy = 0.f;
    float LevelProgress = 0.f;
    float XP = 0.f;
    int32 Level = 1;
    float Health = 0.f;
    UPROPERTY(Config, EditAnywhere, Category="Progression")
    float HealthGrowth = 0.15f;
    float NextAttack = 0.f;
    float HitAt = 0.f;
    int32 DashCharges = 0;
    float NextDashRecharge = 0.f;
    float DashRemaining = 0.f;
    float ShieldPoints = 0.f;
    float ShieldExpires = 0.f;
    float ShieldReady = 0.f;
    float MedkitReady = 0.f;
    float FlashUntil = 0.f;
    FVector WaveOrigin = FVector::ZeroVector;
    FVector WaveDirection = FVector::ForwardVector;
    float WaveEnd = 0.f;
    static constexpr float WaveDuration = 0.28f;
    int32 ComboIndex = 0;
    bool bBasicHeld = false;
    bool bPunchHeld = false;
    bool bStationary = false;
};
