#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "HeroEquipment.generated.h"

class UTexture2D;

enum class EHeroStat : uint8
{
    WeaponDamage, CritRating, CritDamage, AttackSpeed, MovementSpeed, HealthOnHit, EnergyOnHit,
    BrutalRating, BrutalDamage, DodgeRating, DefenseRating, DeflectRating, Count
};

enum class EHeroAttribute : uint8
{
    Constitution, Strength, Dexterity, Speed, Power, Intelligence, Count
};

enum class EGearSlot : uint8 { Weapon, Head, Chest, Belt, Boots, Trinket, Count };
enum class EGearQuality : uint8 { Common, Uncommon, Rare, Superior, Epic, Legendary, Count };

struct FHeroStats
{
    int32 Attributes[static_cast<int32>(EHeroAttribute::Count)]{};
    float Values[static_cast<int32>(EHeroStat::Count)]{};
    float& operator[](EHeroStat Stat) { return Values[static_cast<int32>(Stat)]; }
    float operator[](EHeroStat Stat) const { return Values[static_cast<int32>(Stat)]; }
};

struct FGearBonus
{
    EHeroStat Stat;
    float Value;
};

struct FVendorProgress
{
    static constexpr int32 MaxLevel = 20;
    int32 Level = 1;
    int32 XP = 0;
    int32 Required = 0;
    bool IsMax() const { return Level == MaxLevel; }
};

struct FHeroGear
{
    EGearSlot Slot = EGearSlot::Weapon;
    EGearQuality Quality = EGearQuality::Common;
    int32 ItemLevel = 1;
    EHeroAttribute Attribute = EHeroAttribute::Count;
    int32 AttributePoints = 0;
    int32 BlingValue = 1;
    int32 StorePrice() const { return BlingValue + (BlingValue + 1) / 2; }
    bool bAccountBound = false;
    bool bLockToHeroOnEquip = false;
    FName RequiredHero;
    bool CanTradeOrDrop() const { return !bAccountBound; }
    bool CanEquip(FName Hero) const { return RequiredHero.IsNone() || RequiredHero == Hero; }
    FString BindingText() const;
    FName SetName;
    TArray<FGearBonus> Bonuses;
    FString GetName() const;
    FLinearColor GetColor() const;
};

enum class EHeroId : uint8 { Roach, Hyper, Rose };

struct FHeroBuild
{
    int32 Level = 1;
    float XP = 0;
    TArray<FHeroGear> Worn;
    TArray<uint8> Loadout;
    uint8 Choices[5]{};
    int32 Rank = 1;
    int32 Upgrades = 0;
};

struct FStorageTab
{
    static constexpr int32 Capacity = 30;
    FString Name = TEXT("Storage 1");
    TArray<FHeroGear> Items;
};

UCLASS(Config=Game)
class UHeroEquipment : public ULocalPlayerSubsystem
{
    GENERATED_BODY()

public:
    UHeroEquipment();
    enum class EQuest { Available, Accepted, Ready, Complete };
    EQuest TrainingQuest = EQuest::Available;
    int32 HeroLevel = 1;
    bool bLivingFortress = false;
    bool IsTank() const { return IsRose() && HeroLevel >= 4 && bLivingFortress; }
    bool IsHyper() const { return ActiveHero == EHeroId::Hyper; }
    bool IsRose() const { return ActiveHero == EHeroId::Rose; }
    EHeroId GetHero() const { return ActiveHero; }
    FName HeroName() const { return IsRose() ? TEXT("Rose") : IsHyper() ? TEXT("Hyper") : TEXT("Roach"); }
    void SwitchHero(EHeroId Hero);
    bool IsLevelTest() const { return bLevelTest; }
    void StartLevelTest(int32 NewLevel);
    TArray<uint8> Loadout;
    uint8 TalentChoices[5]{};
    int32 UltimateRank = 1;
    int32 UltimateUpgrades = 0;
    void RefreshStock();
    float XP = 0.f;
    UTexture2D* GetIcon(EGearSlot Slot) const;
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    const FHeroStats& GetBase() const { return Base; }
    const FHeroStats& GetTotal() const { return Total; }
    int32 GetAttribute(EHeroAttribute Attribute) const { return Total.Attributes[static_cast<int32>(Attribute)]; }
    int32 GetBonusAttribute(EHeroAttribute Attribute) const { return GetAttribute(Attribute) - Base.Attributes[static_cast<int32>(Attribute)]; }
    float GetAttackDamage(float AbilityDamage) const;
    float GetPreferredDamageMultiplier() const;
    FHeroStats Preview(const FHeroGear& Candidate) const;
    const TArray<FHeroGear>& GetBag() const { return Bag; }
    const TArray<FStorageTab>& GetStorage() const { return Storage; }
    int32 AddStorageTab();
    void RenameStorageTab(int32 Tab, FString Name);
    bool TransferStorage(int32 Tab, int32 Index, bool bDeposit);
    const TArray<FHeroGear>& GetWorn() const { return Worn; }
    const TArray<FHeroGear>& GetStock() const { return Stock; }
    const TArray<FHeroGear>& GetBuyback() const { return Buyback; }
    int32 GetSetCount(FName Name) const;
    float RatingFraction(EHeroStat Stat, float Bonus = 0.f) const;
    float GetCriticalChance() const;
    float RollDamage(float Damage, float CritRoll, float BrutalRoll, bool* Critical = nullptr, bool* Brutal = nullptr,
        float ChanceBonus = 0.f, float Modifier = 1.f, float Stored = 0.f, float CritBonus = 0.f) const;
    bool Purchase(int32 Index, bool bBuyback);
    void Sell(int32 Index);
    void Donate(int32 Index);
    bool WarnOnSetDonation() const { return bWarnOnSetDonation; }
    void SetDonationWarning(bool bEnabled);
    FVendorProgress GetVendorProgress() const;
    int32 GetBagRevision() const { return BagRevision; }
    void AddGear(const FHeroGear& Item);
    void CollectBling() { ++Blings; SaveProgress(); }
    void SaveProgress() const;
    void ResetProgress();
    int32 GetBlings() const { return Blings; }
    void Equip(int32 Index);
    void Unequip(EGearSlot Slot);
    FHeroGear RollGear(EGearSlot Slot, EGearQuality Quality, int32 Level, FName SetName = NAME_None) const;
    static const TCHAR* SlotName(EGearSlot Slot);
    static const TCHAR* QualityName(EGearQuality Quality);
    static const TCHAR* StatName(EHeroStat Stat);
    static FLinearColor QualityColor(EGearQuality Quality);
    static FString FormatStat(EHeroStat Stat, float Value);
    static const TCHAR* AttributeName(EHeroAttribute Attribute);
    bool ShieldFirst() const { return bShieldFirst; }

private:
    void Recalculate();
    void LoadProgress();
    FHeroStats Calculate(const TArray<FHeroGear>& Items) const;
    UPROPERTY(Config)
    float CriticalChance = 5.f;
    UPROPERTY(Config)
    float CriticalDamage = 150.f;
    UPROPERTY(Config)
    float BrutalDamage = 300.f;
    UPROPERTY(Config)
    float AttackSpeed = 1.666667f;
    UPROPERTY(Config)
    float MovementSpeed = 600.f;
    UPROPERTY(Config)
    float HealthOnHit = 0.f;
    UPROPERTY(Config)
    float EnergyOnHit = 22.f;
    UPROPERTY(Config)
    float WeaponDamage = 0.f;
    UPROPERTY(Config)
    float BrutalRating = 0.f;
    UPROPERTY(Config)
    float DodgeRating = 0.f;
    UPROPERTY(Config)
    float DefenseRating = 0.f;
    UPROPERTY(Config)
    float DeflectRating = 0.f;
    UPROPERTY(Config)
    float CriticalCurve = 500.f;
    UPROPERTY(Config)
    float BrutalCurve = 400.f;
    UPROPERTY(Config)
    float DodgeCurve = 900.f;
    UPROPERTY(Config)
    float DefenseCurve = 900.f;
    UPROPERTY(Config)
    float DeflectCurve = 900.f;
    UPROPERTY(Config)
    bool bShieldFirst = false;
    FHeroStats Base;
    FHeroStats Total;
    UPROPERTY()
    TArray<TObjectPtr<UTexture2D>> Icons;
    UPROPERTY()
    TArray<TObjectPtr<UTexture2D>> HyperIcons;
    EHeroId ActiveHero = EHeroId::Roach;
    FHeroBuild Builds[3];
    void ApplyHeroAttributes();
    TArray<FHeroGear> Stock;
    int32 Blings = 0;
    int32 VendorReputation = 0;
    bool bLevelTest = false;
    UPROPERTY(Config, meta=(ClampMin="1"))
    int32 VendorXPPerLevel = 50;
    bool bWarnOnSetDonation = true;
    int32 BagRevision = 0;
    TArray<FHeroGear> Bag;
    TArray<FHeroGear> Worn;
    TArray<FHeroGear> Buyback;
    TArray<FStorageTab> Storage{FStorageTab{}};
};
