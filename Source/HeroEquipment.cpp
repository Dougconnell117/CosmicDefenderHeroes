#include "HeroEquipment.h"
#include "Misc/ConfigCacheIni.h"
#include "Kismet/GameplayStatics.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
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

FString FHeroGear::BindingText() const
{
    FString Label = bAccountBound ? TEXT("Account bound") : TEXT("Binds on equip");
    if (!RequiredHero.IsNone()) Label += TEXT("  |  ") + RequiredHero.ToString() + TEXT(" only");
    else if (bLockToHeroOnEquip) Label += TEXT("  |  Locks to first hero");
    return Label;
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
    GConfig->GetBool(TEXT("CosmicDefenderHeroes.Options"), TEXT("WarnOnSetDonation"), bWarnOnSetDonation, GGameUserSettingsIni);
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
    LoadProgress();
    RefreshStock();
}

void UHeroEquipment::RefreshStock()
{
    Stock.Reset();
    for (int32 Slot = 0; Slot < SlotCount; ++Slot)
    {
        for (int32 Quality = 0; Quality < QualityCount; ++Quality)
        {
            const auto Grade = static_cast<EGearQuality>(Quality);
            Stock.Add(RollGear(static_cast<EGearSlot>(Slot), Grade, HeroLevel));
        }
    }
    for (int32 Slot = 0; Slot < SlotCount; ++Slot)
    {
        Stock.Add(RollGear(static_cast<EGearSlot>(Slot), EGearQuality::Rare, HeroLevel, TrialSet));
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
    if (!SetName.IsNone()) Result.RequiredHero = TEXT("Roach");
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
        const float Value = Units[static_cast<int32>(Stat)] * FMath::RandRange(1, 3) * (1.f + 0.15f * (Result.ItemLevel - 1));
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

namespace
{
    constexpr const TCHAR* SaveSlot = TEXT("RoachProgress");
    struct FProgress
    {
        int32 Version = 5;
        int32 Level = 1;
        float XP = 0;
        int32 Blings = 0;
        uint8 Quest = 0;
        TArray<FHeroGear> Bag, Worn;
        TArray<uint8> Loadout;
        TArray<FHeroGear> Buyback;
        int32 Reputation = 0;

        bool Serialize(FArchive& Ar)
        {
            Ar << Version << Level << XP << Blings << Quest;
            if (Ar.IsError() || Version < 1 || Version > 5 || Level < 1 || Level > 60 || !FMath::IsFinite(XP)
                || XP < 0 || Blings < 0 || Quest > 3) return false;
            for (auto* Items : {&Bag, &Worn, &Buyback})
            {
                if (Items == &Buyback && Version < 4) break;
                int32 Count = Items->Num();
                Ar << Count;
                if (Items == &Buyback && Count > 15) return false;
                if (Count < 0 || Count > 100000 || (Items == &Worn && Count > SlotCount)) return false;
                Items->SetNum(Count);
                for (auto& Item : *Items)
                {
                    uint8 Slot = uint8(Item.Slot), Quality = uint8(Item.Quality);
                    FString Set = Item.SetName.ToString();
                    int32 Lines = Item.Bonuses.Num();
                    Ar << Slot << Quality << Item.ItemLevel << Item.BlingValue << Set << Lines;
                    if (Ar.IsError() || Slot >= SlotCount || Quality >= QualityCount || Lines < 0 || Lines > StatCount
                        || Item.ItemLevel < 1 || Item.ItemLevel > 60 || Item.BlingValue < 1 || Set.Len() > 64) return false;
                    Item.Slot = EGearSlot(Slot);
                    Item.Quality = EGearQuality(Quality);
                    Item.SetName = FName(*Set);
                    if (Version >= 2)
                    {
                        uint8 Flags = (Item.bAccountBound ? 1 : 0) | (Item.bLockToHeroOnEquip ? 2 : 0);
                        FString Hero = Item.RequiredHero.ToString();
                        Ar << Flags << Hero;
                        if (Ar.IsError() || Flags > 3 || Hero.Len() > 64) return false;
                        Item.bAccountBound = (Flags & 1) != 0;
                        Item.bLockToHeroOnEquip = (Flags & 2) != 0;
                        Item.RequiredHero = FName(*Hero);
                    }
                    else if (!Item.SetName.IsNone()) Item.RequiredHero = TEXT("Roach");
                    if (Items == &Worn) Item.bAccountBound = true;
                    Item.Bonuses.SetNum(Lines);
                    for (auto& Bonus : Item.Bonuses)
                    {
                        uint8 Stat = uint8(Bonus.Stat);
                        Ar << Stat << Bonus.Value;
                        if (Stat >= StatCount || !FMath::IsFinite(Bonus.Value)) return false;
                        Bonus.Stat = EHeroStat(Stat);
                    }
                }
            }
            if (Version >= 3)
            {
                int32 Count = Loadout.Num();
                Ar << Count;
                if (Count != 0 && Count != 8) return false;
                Loadout.SetNum(Count);
                for (uint8& Ability : Loadout)
                {
                    Ar << Ability;
                    if (Ability > 6) return false;
                }
            }
            if (Version >= 5) Ar << Reputation;
            return !Ar.IsError() && Reputation >= 0;
        }
    };
}

void UHeroEquipment::StartLevelTest(int32 NewLevel)
{
    bLevelTest = true;
    HeroLevel = FMath::Clamp(NewLevel, 1, 60);
    XP = 0;
    RefreshStock();
    ++BagRevision;
}

void UHeroEquipment::SaveProgress() const
{
    if (bLevelTest || FParse::Param(FCommandLine::Get(), TEXT("CombatPreview"))) return;
    FProgress Data{5, HeroLevel, XP, Blings, uint8(TrainingQuest), Bag, Worn, Loadout, Buyback, VendorReputation};
    TArray<uint8> Bytes;
    FMemoryWriter Writer(Bytes);
    if (!Data.Serialize(Writer) || !UGameplayStatics::SaveDataToSlot(Bytes, SaveSlot, 0))
        UE_LOG(LogTemp, Error, TEXT("Could not save Roach progression"));
}

void UHeroEquipment::LoadProgress()
{
    TArray<uint8> Bytes;
    if (!UGameplayStatics::LoadDataFromSlot(Bytes, SaveSlot, 0)) return;
    FMemoryReader Reader(Bytes);
    FProgress Data;
    if (!Data.Serialize(Reader) || !Reader.AtEnd()) return;
    HeroLevel = Data.Level;
    XP = Data.XP;
    Blings = Data.Blings;
    TrainingQuest = EQuest(Data.Quest);
    Bag = MoveTemp(Data.Bag);
    Worn = MoveTemp(Data.Worn);
    Buyback = MoveTemp(Data.Buyback);
    VendorReputation = Data.Reputation;
    Loadout = MoveTemp(Data.Loadout);
    Recalculate();
}

void UHeroEquipment::ResetProgress()
{
    HeroLevel = 1;
    Loadout.Reset();
    RefreshStock();
    XP = 0;
    Blings = 0;
    TrainingQuest = EQuest::Available;
    Bag.Reset();
    Worn.Reset();
    Buyback.Reset();
    VendorReputation = 0;
    ++BagRevision;
    Recalculate();
    SaveProgress();
}

void UHeroEquipment::Recalculate()
{
    Total = Calculate(Worn);
}

void UHeroEquipment::SetDonationWarning(bool bEnabled)
{
    bWarnOnSetDonation = bEnabled;
    GConfig->SetBool(TEXT("CosmicDefenderHeroes.Options"), TEXT("WarnOnSetDonation"), bEnabled, GGameUserSettingsIni);
    GConfig->Flush(false, GGameUserSettingsIni);
}

FVendorProgress UHeroEquipment::GetVendorProgress() const
{
    FVendorProgress Progress;
    Progress.XP = VendorReputation;
    while (!Progress.IsMax())
    {
        Progress.Required = FMath::Max(1, VendorXPPerLevel) * Progress.Level;
        if (Progress.XP < Progress.Required) return Progress;
        Progress.XP -= Progress.Required;
        ++Progress.Level;
    }
    Progress.XP = Progress.Required = 0;
    return Progress;
}

void UHeroEquipment::Donate(int32 Index)
{
    if (!Bag.IsValidIndex(Index) || GetVendorProgress().IsMax()) return;
    const int32 Cap = FMath::Max(1, VendorXPPerLevel) * 190;
    VendorReputation = FMath::Min(Cap, VendorReputation + Bag[Index].BlingValue);
    Bag.RemoveAt(Index);
    ++BagRevision;
    SaveProgress();
}

void UHeroEquipment::Sell(int32 Index)
{
    if (!Bag.IsValidIndex(Index)) return;
    const FHeroGear& Item = Bag[Index];
    Blings += Item.BlingValue;
    Buyback.Insert(Item, 0);
    if (Buyback.Num() > 15) Buyback.RemoveAt(15);
    Bag.RemoveAt(Index);
    ++BagRevision;
    SaveProgress();
}

bool UHeroEquipment::Purchase(int32 Index, bool bBuyback)
{
    const auto& Items = bBuyback ? Buyback : Stock;
    if (!Items.IsValidIndex(Index)) return false;
    const int32 Price = bBuyback ? Items[Index].BlingValue : Items[Index].StorePrice();
    if (Blings < Price) return false;
    Blings -= Price;
    Bag.Add(Items[Index]);
    ++BagRevision;
    if (bBuyback) Buyback.RemoveAt(Index);
    SaveProgress();
    return true;
}

void UHeroEquipment::AddGear(const FHeroGear& Item)
{
    Bag.Add(Item);
    ++BagRevision;
    SaveProgress();
}

void UHeroEquipment::Equip(int32 Index)
{
    if (!Bag.IsValidIndex(Index)) return;
    FHeroGear Item = Bag[Index];
    const FName Hero(TEXT("Roach"));
    if (!Item.CanEquip(Hero)) return;
    Item.bAccountBound = true;
    if (Item.bLockToHeroOnEquip) Item.RequiredHero = Hero;
    Bag.RemoveAt(Index);
    const int32 Previous = Worn.IndexOfByPredicate([&Item](const FHeroGear& Other) { return Other.Slot == Item.Slot; });
    if (Previous != INDEX_NONE)
    {
        Bag.Add(Worn[Previous]);
        Worn.RemoveAt(Previous);
    }
    Worn.Add(Item);
    ++BagRevision;
    Recalculate();
    SaveProgress();
}

void UHeroEquipment::Unequip(EGearSlot Slot)
{
    const int32 Index = Worn.IndexOfByPredicate([Slot](const FHeroGear& Item) { return Item.Slot == Slot; });
    if (Index == INDEX_NONE) return;
    Bag.Add(Worn[Index]);
    Worn.RemoveAt(Index);
    ++BagRevision;
    Recalculate();
    SaveProgress();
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

float UHeroEquipment::RollDamage(float Damage, float CritRoll, float BrutalRoll, bool* Critical, bool* Brutal) const
{
    const float Hit = Damage + Total[EHeroStat::WeaponDamage];
    const bool bCritical = CritRoll < Total[EHeroStat::CritChance] / 100.f;
    const bool bBrutal = bCritical && BrutalRoll < RatingFraction(EHeroStat::BrutalRating);
    if (Critical) *Critical = bCritical;
    if (Brutal) *Brutal = bBrutal;
    if (!bCritical) return Hit;
    return Hit * Total[bBrutal ? EHeroStat::BrutalDamage : EHeroStat::CritDamage] / 100.f;
}
