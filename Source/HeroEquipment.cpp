#include "HeroEquipment.h"
#include "Engine/Texture2D.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    constexpr int32 StatCount = static_cast<int32>(EHeroStat::Count);
    constexpr int32 SlotCount = static_cast<int32>(EGearSlot::Count);
    constexpr int32 QualityCount = static_cast<int32>(EGearQuality::Count);
    const FName TrialSet(TEXT("Carapace"));
    const TCHAR* CostumeParts[] = {TEXT("Fists"), TEXT("Helmet"), TEXT("Chest"), TEXT("Belt"), TEXT("Boots"), TEXT("Shell")};
    static_assert(UE_ARRAY_COUNT(CostumeParts) == SlotCount);
}

const TCHAR* UHeroEquipment::SlotName(EGearSlot Slot)
{
    static const TCHAR* Names[] = {TEXT("Weapon"), TEXT("Head"), TEXT("Chest"), TEXT("Belt"), TEXT("Boots"), TEXT("Trinket")};
    return Names[static_cast<int32>(Slot)];
}

const TCHAR* UHeroEquipment::QualityName(EGearQuality Quality)
{
    static const TCHAR* Names[] = {TEXT("Common"), TEXT("Uncommon"), TEXT("Rare"), TEXT("Superior"), TEXT("Epic"), TEXT("Legendary")};
    return Names[static_cast<int32>(Quality)];
}

const TCHAR* UHeroEquipment::StatName(EHeroStat Stat)
{
    static const TCHAR* Names[] = {
        TEXT("Attack Damage"), TEXT("Critical Strike Chance"), TEXT("Critical Strike Damage"),
        TEXT("Attack Speed"), TEXT("Movement Speed"), TEXT("Health on Hit"), TEXT("Energy on Hit"),
        TEXT("Brutal Strike Rating"), TEXT("Brutal Strike Damage"), TEXT("Dodge Rating"),
        TEXT("Defense Rating"), TEXT("Deflect Rating")
    };
    return Names[static_cast<int32>(Stat)];
}

const TCHAR* UHeroEquipment::AttributeName(EHeroAttribute Attribute)
{
    static const TCHAR* Names[] = {TEXT("Constitution"), TEXT("Strength"), TEXT("Dexterity"), TEXT("Speed"), TEXT("Power"), TEXT("Intelligence")};
    return Names[static_cast<int32>(Attribute)];
}

FLinearColor UHeroEquipment::QualityColor(EGearQuality Quality)
{
    static const FLinearColor Colors[] = {
        {0.34f,0.34f,0.34f}, {0.04f,0.8f,0.09f}, {0.035f,0.22f,1.f},
        {1.f,0.7f,0.1f}, {0.52f,0.055f,1.f}, {1.f,0.24f,0.012f}
    };
    return Colors[static_cast<int32>(Quality)];
}

FString UHeroEquipment::FormatStat(EHeroStat Stat, float Value)
{
    if (Stat == EHeroStat::AttackSpeed) return FString::Printf(TEXT("%.2f/s"), Value);
    if (Stat == EHeroStat::CritChance || Stat == EHeroStat::CritDamage || Stat == EHeroStat::BrutalDamage)
        return FString::Printf(TEXT("%.1f%%"), Value);
    return FString::Printf(TEXT("%.0f"), Value);
}

UHeroEquipment::UHeroEquipment()
{
    for (const TCHAR* Name : CostumeParts)
    {
        ConstructorHelpers::FObjectFinder<UTexture2D> Icon(*FString::Printf(TEXT("/Game/Characters/Roach/Gear/T_%s"), Name));
        Icons.Add(Icon.Object);
    }
}

UTexture2D* UHeroEquipment::GetIcon(EGearSlot Slot) const
{
    return Icons[static_cast<int32>(Slot)];
}

FLinearColor FHeroGear::GetColor() const
{
    return SetName.IsNone() ? UHeroEquipment::QualityColor(Quality) : FLinearColor(1.f, 0.01f, 0.02f);
}

FString FHeroGear::GetName() const
{
    if (!SetName.IsNone())
        return FString::Printf(TEXT("%s %s"), *SetName.ToString(), CostumeParts[static_cast<int32>(Slot)]);
    return FString::Printf(TEXT("%s %s"), UHeroEquipment::QualityName(Quality), UHeroEquipment::SlotName(Slot));
}

void UHeroEquipment::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Attributes[static_cast<int32>(EHeroAttribute::Constitution)] = 3;
    Attributes[static_cast<int32>(EHeroAttribute::Strength)] = 2;
    Attributes[static_cast<int32>(EHeroAttribute::Dexterity)] = 2;
    Attributes[static_cast<int32>(EHeroAttribute::Speed)] = 3;
    Attributes[static_cast<int32>(EHeroAttribute::Power)] = 1;
    Attributes[static_cast<int32>(EHeroAttribute::Intelligence)] = 1;
    Base[EHeroStat::WeaponDamage] = WeaponDamage;
    Base[EHeroStat::CritChance] = CriticalChance;
    Base[EHeroStat::CritDamage] = CriticalDamage;
    Base[EHeroStat::AttackSpeed] = AttackSpeed;
    Base[EHeroStat::MovementSpeed] = MovementSpeed;
    Base[EHeroStat::HealthOnHit] = HealthOnHit;
    Base[EHeroStat::EnergyOnHit] = EnergyOnHit;
    Base[EHeroStat::BrutalRating] = BrutalRating;
    Base[EHeroStat::BrutalDamage] = BrutalDamage;
    Base[EHeroStat::DodgeRating] = DodgeRating;
    Base[EHeroStat::DefenseRating] = DefenseRating;
    Base[EHeroStat::DeflectRating] = DeflectRating;
    Total = Base;
    for (int32 Slot = 0; Slot < SlotCount; ++Slot)
    {
        for (int32 Quality = 0; Quality < QualityCount; ++Quality)
        {
            const auto Grade = static_cast<EGearQuality>(Quality);
            Stock.Add(RollGear(static_cast<EGearSlot>(Slot), Grade, 1));
        }
    }
    for (int32 Slot = 0; Slot < SlotCount; ++Slot)
    {
        Stock.Add(RollGear(static_cast<EGearSlot>(Slot), EGearQuality::Rare, 1, TrialSet));
    }
}

FHeroGear UHeroEquipment::RollGear(EGearSlot Slot, EGearQuality Quality, int32 Level, FName SetName) const
{
    FHeroGear Result;
    Result.Slot = Slot;
    Result.Quality = Quality;
    Result.ItemLevel = FMath::Max(1, Level);
    Result.BlingValue = 1 + Result.ItemLevel - 1 + static_cast<int32>(Quality);
    Result.SetName = SetName;
    TArray<EHeroStat> Pool;
    for (int32 Index = 0; Index < StatCount; ++Index) Pool.Add(static_cast<EHeroStat>(Index));
    const int32 Lines = static_cast<int32>(Quality) + 1;
    for (int32 Index = 0; Index < Lines; ++Index)
    {
        EHeroStat Stat = Pool[FMath::RandRange(0, Pool.Num() - 1)];
        if (Index == 0)
        {
            if (Slot == EGearSlot::Weapon || (Slot == EGearSlot::Trinket && FMath::FRand() < 0.8f))
                Stat = EHeroStat::WeaponDamage;
            if (Slot == EGearSlot::Boots) Stat = EHeroStat::MovementSpeed;
        }
        Pool.RemoveSingle(Stat);
        static constexpr float Units[] = {1.f, 0.5f, 2.f, 0.025f, 5.f, 1.f, 1.f, 10.f, 3.f, 10.f, 10.f, 10.f};
        const float Value = Units[static_cast<int32>(Stat)] * FMath::RandRange(1, 3) * (1.f + 0.1f * (Result.ItemLevel - 1));
        Result.Bonuses.Add({Stat, Value});
    }
    return Result;
}

float UHeroEquipment::GetPreferredDamageMultiplier() const
{
    const float Preferred = static_cast<float>(Attributes[static_cast<int32>(EHeroAttribute::Constitution)] + Attributes[static_cast<int32>(EHeroAttribute::Speed)]);
    return 1.f + Preferred * 0.05f;
}

int32 UHeroEquipment::GetSetCount(FName Name) const
{
    return Name.IsNone() ? 0 : Worn.FilterByPredicate([Name](const FHeroGear& Item) { return Item.SetName == Name; }).Num();
}

FHeroStats UHeroEquipment::Calculate(const TArray<FHeroGear>& Items) const
{
    FHeroStats Result = Base;
    int32 Pieces = 0;
    for (const FHeroGear& Item : Items)
    {
        if (Item.SetName == TrialSet) ++Pieces;
        for (const FGearBonus& Bonus : Item.Bonuses) Result[Bonus.Stat] += Bonus.Value;
    }
    if (Pieces >= 2) Result[EHeroStat::WeaponDamage] += 5;
    if (Pieces >= 4) Result[EHeroStat::DeflectRating] += 100;
    if (Pieces >= 6) Result[EHeroStat::BrutalRating] += 100;
    return Result;
}

FHeroStats UHeroEquipment::Preview(const FHeroGear& Candidate) const
{
    TArray<FHeroGear> Items = Worn;
    Items.RemoveAll([&Candidate](const FHeroGear& Item) { return Item.Slot == Candidate.Slot; });
    Items.Add(Candidate);
    return Calculate(Items);
}

void UHeroEquipment::Recalculate()
{
    Total = Calculate(Worn);
}

void UHeroEquipment::TakeStock(int32 Index)
{
    if (Stock.IsValidIndex(Index)) AddGear(Stock[Index]);
}

void UHeroEquipment::AddGear(const FHeroGear& Item)
{
    Bag.Add(Item);
}

void UHeroEquipment::Equip(int32 Index)
{
    if (!Bag.IsValidIndex(Index)) return;
    const FHeroGear Item = Bag[Index];
    Bag.RemoveAt(Index);
    Unequip(Item.Slot);
    Worn.Add(Item);
    Recalculate();
}

void UHeroEquipment::Unequip(EGearSlot Slot)
{
    const int32 Index = Worn.IndexOfByPredicate([Slot](const FHeroGear& Item) { return Item.Slot == Slot; });
    if (Index == INDEX_NONE) return;
    Bag.Add(Worn[Index]);
    Worn.RemoveAt(Index);
    Recalculate();
}

float UHeroEquipment::RatingFraction(EHeroStat Stat) const
{
    float Curve;
    switch (Stat)
    {
        case EHeroStat::BrutalRating: Curve = BrutalCurve; break;
        case EHeroStat::DodgeRating: Curve = DodgeCurve; break;
        case EHeroStat::DefenseRating: Curve = DefenseCurve; break;
        case EHeroStat::DeflectRating: Curve = DeflectCurve; break;
        default: return 0.f;
    }
    const float Rating = FMath::Max(0.f, Total[Stat]);
    return Rating / (Rating + FMath::Max(1.f, Curve));
}

float UHeroEquipment::RollDamage(float Damage, float CritRoll, float BrutalRoll) const
{
    const float Hit = Damage + Total[EHeroStat::WeaponDamage];
    if (CritRoll >= Total[EHeroStat::CritChance] / 100.f) return Hit;
    const bool bBrutal = BrutalRoll < RatingFraction(EHeroStat::BrutalRating);
    return Hit * Total[bBrutal ? EHeroStat::BrutalDamage : EHeroStat::CritDamage] / 100.f;
}
