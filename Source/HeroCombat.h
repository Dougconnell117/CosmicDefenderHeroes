#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/DamageType.h"
#include "InputCoreTypes.h"
#include "HeroCombat.generated.h"

class APortalPlayerController;
class UAnimMontage;
class UAnimSequence;
class UStaticMeshComponent;
class UTexture2D;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;
class UHeroEquipment;

UENUM()
enum class EHeroAbility : uint8
{
    Empty, Basic, PowerPunch, Dash, Shield, DashPunch, EnergyRecovery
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
    static constexpr float MaxHealth = 10000.f;

private:
    void ResetTarget();

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Visual;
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
    bool HasRecovery() const { return Level >= RecoveryLevel || bCombatPreview; }
    bool IsCombatPreview() const { return bCombatPreview; }
    bool HasDashPunch() const { return Level >= DashPunchLevel || bCombatPreview; }
    void PreviewDamageNumbers();
    void BeginDashPunch();
    bool ReleaseDashPunch(const FVector& Direction);
    bool IsCharging() const { return ChargeStart >= 0.f; }
    float GetChargeFraction() const;
    const TArray<FDamageNumber>& GetDamageNumbers() const { return DamageNumbers; }
    void ActivateShield();
    void UseMedkit();
    float GetMedkitCooldown() const;
    FKey GetMedkitKey() const { return MedkitKey; }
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
    int32 GetLevel() const { return Level; }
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
    float GetMaxEnergy() const { return 500.f; }
    float GetMaxHealth() const { return 100.f * (1.f + (Level - 1) * HealthGrowth); }
    float GetShieldCapacity() const { return 0.3f * GetMaxHealth(); }

private:
    bool InRange() const;
    void UnlockShield();
    void StartAttack();
    void ResolveHit();
    UAnimMontage* PlayAnimation(UAnimSequence* Clip, float Duration);
    void UpdateDash(float DeltaTime);
    bool HitEnemy(AActor* Enemy, float BaseDamage);
    void HitDashPath(const FVector& Start, const FVector& End);
    TArray<FDamageNumber> DamageNumbers;
    TSet<TWeakObjectPtr<AActor>> DashHits;
    float ChargeStart = -1.f;
    bool bCombatPreview = false;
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
    TArray<FHeroSlot> TestLoadout;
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
