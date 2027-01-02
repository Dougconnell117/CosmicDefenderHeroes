#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Animation/AnimInstance.h"
#include "HeroEquipment.h"
#include "TrainingEncounter.generated.h"

class APortalPlayerController;
class UBoxComponent;
class UStaticMeshComponent;
class UAnimSequence;

UCLASS()
class UKnightAnimation : public UAnimInstance
{
    GENERATED_BODY()

public:
    UPROPERTY()
    TObjectPtr<UAnimSequence> Clip;
    float Rate = 1.f;
    bool bLoop = false;
    uint32 Revision = 0;

protected:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
};

UCLASS(Abstract)
class ATrainingDrop : public AActor
{
    GENERATED_BODY()

public:
    void Launch(const FVector& Destination);
    virtual void Tick(float DeltaSeconds) override;

protected:
    bool IsFlying() const { return FlightTime < FlightDuration; }

private:
    static constexpr float FlightDuration = 0.42f;
    float FlightTime = FlightDuration;
    FVector LaunchPoint = FVector::ZeroVector;
    FVector LandingPoint = FVector::ZeroVector;
};

UCLASS(Abstract)
class ATrainingLoot : public ATrainingDrop
{
    GENERATED_BODY()

public:
    ATrainingLoot();
    virtual void Collect(UHeroEquipment& Equipment);
};

UCLASS()
class AQuestTerminal : public ATrainingLoot
{
    GENERATED_BODY()
public:
    AQuestTerminal();
    virtual void Collect(UHeroEquipment& Equipment) override;
    void Refresh(const UHeroEquipment& Equipment);
private:
    UPROPERTY()
    TObjectPtr<class UTextRenderComponent> Display;
};

UCLASS()
class ATrainingBling : public ATrainingLoot
{
    GENERATED_BODY()

public:
    ATrainingBling();
    virtual void Collect(UHeroEquipment& Equipment) override;

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> Coins;
};

UCLASS()
class ATrainingGear : public ATrainingLoot
{
    GENERATED_BODY()

public:
    ATrainingGear();
    void SetItem(const FHeroGear& Gear, UTexture2D* Art);
    virtual void Collect(UHeroEquipment& Equipment) override;

private:
    FHeroGear Item;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Card;
    UPROPERTY()
    TObjectPtr<UMaterialInterface> CardMaterial;
};

USTRUCT()
struct FEnemyTier
{
    GENERATED_BODY()

    UPROPERTY()
    FName Name;
    UPROPERTY()
    FLinearColor Color = FLinearColor::White;
    UPROPERTY()
    float Health = 120.f;
    UPROPERTY()
    float Damage = 8.f;
    UPROPERTY()
    int32 XP = 40;
    UPROPERTY()
    float Size = 1.f;
};

UCLASS()
class ATrainingLaserGrid : public AActor
{
    GENERATED_BODY()

public:
    ATrainingLaserGrid();
    void Open();

private:
    UPROPERTY()
    TObjectPtr<UBoxComponent> Blocker;
};

UCLASS()
class ATrainingXP : public ATrainingDrop
{
    GENERATED_BODY()

public:
    ATrainingXP();
    virtual void Tick(float DeltaSeconds) override;
    FName Tier;
    float XPFraction = 0.015f;

private:
    UFUNCTION()
    void Collect(UPrimitiveComponent* Trigger, AActor* Other, UPrimitiveComponent* OtherComponent,
        int32 BodyIndex, bool bFromSweep, const FHitResult& Hit);
};

UCLASS(Config=Game)
class ATrainingKnight : public ACharacter
{
    GENERATED_BODY()

public:
    ATrainingKnight();
    static void SpawnEncounter(APortalPlayerController* Player);
    virtual void Tick(float DeltaSeconds) override;
    virtual float TakeDamage(float Amount, const FDamageEvent& Event, AController* Instigator, AActor* Causer) override;
    float GetHealth() const { return Health; }
    const FEnemyTier& GetTier() const { return Tier; }
    float GetLastDamage() const { return LastDamage; }
    float GetDamageTimeLeft() const;
    bool IsWindingUp() const { return StrikeAt > 0.f; }
    void Taunt(float Duration);
    void Control(float Duration, bool bWeaken, bool bSlow);
    void ApplyHeroControl(float Duration, float Weaken, float Slow, bool bKnockUp);
    bool IsKnockedDown() const;
    void PullToward(FVector Center);
    bool IsWeakened() const;
    bool IsReturning() const { return bReturning; }
    bool IsEngaged() const { return bEngaged && Health > 0.f; }
    const TArray<FText>& GetAffixes() const { return Affixes; }

private:
    void Configure(APortalPlayerController* Player, const FEnemyTier& Stats, ATrainingLaserGrid* Gate);
    void Play(UAnimSequence* Clip, bool bLoop, float Rate = 1.f);
    void Defeat();
    void ReturnHome();
    bool CanSee(const AActor* Hero) const;

    UPROPERTY(Config)
    TArray<FEnemyTier> Tiers;
    UPROPERTY()
    FEnemyTier Tier;
    UPROPERTY()
    TArray<FText> Affixes;
    UPROPERTY()
    TObjectPtr<UAnimSequence> Idle;
    UPROPERTY()
    TObjectPtr<UAnimSequence> Run;
    UPROPERTY()
    TObjectPtr<UAnimSequence> Slash;
    UPROPERTY()
    TObjectPtr<UAnimSequence> Impact;
    UPROPERTY()
    TObjectPtr<UAnimSequence> Death;
    UPROPERTY()
    TObjectPtr<UAnimSequence> Playing;
    UPROPERTY()
    TObjectPtr<USceneComponent> SwordGrip;
    UPROPERTY()
    TObjectPtr<USceneComponent> ShieldGrip;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Sword;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Shield;
    UPROPERTY()
    TObjectPtr<USkeletalMeshComponent> Aura;
    UPROPERTY()
    TObjectPtr<UMaterialInterface> BlueAura;
    UPROPERTY()
    TObjectPtr<UMaterialInterface> YellowAura;
    TWeakObjectPtr<APortalPlayerController> Player;
    TWeakObjectPtr<ATrainingLaserGrid> Grid;
    FVector Home;
    float Health = 0.f;
    float LastDamage = 0.f;
    float DamageUntil = 0.f;
    float StrikeAt = 0.f;
    float NextSwing = 0.f;
    float NextMove = 0.f;
    float ReactionUntil = 0.f;
    float ShieldYaw = 0.f;
    float WeakenEnd = 0.f;
    float StunEnd = 0.f;
    float SlowEnd = 0.f;
    float KnockEnd = 0.f;
    float LiftEnd = 0.f;
    float LiftDuration = 0.f;
    float HeroSlowEnd = 0.f;
    FVector GroundedMeshOffset = FVector::ZeroVector;
    float TauntEnd = 0.f;
    float BossTauntReady = 0.f;
    int32 StaggerHits = 0;
    bool bEngaged = false;
    bool bReturning = false;
};
