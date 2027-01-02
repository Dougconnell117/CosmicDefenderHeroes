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
    // Attribute order follows EHeroAttribute. Each hero defines their own starting profile.
    constexpr int32 RoachAttributes[] = {3, 2, 2, 3, 1, 1};
    constexpr int32 RoseAttributes[] = {2, 3, 1, 2, 3, 1};
    constexpr int32 HyperAttributes[] = {2, 1, 3, 3, 2, 1};
    static_assert(UE_ARRAY_COUNT(RoachAttributes) == int32(EHeroAttribute::Count));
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
        TEXT("Attack Damage"), TEXT("Critical Strike Rating"), TEXT("Critical Strike Damage"),
        TEXT("Attack Speed"), TEXT("Movement Speed"), TEXT("Health on Hit"), TEXT("Energy on Hit"),
        TEXT("Brutal Strike Rating"), TEXT("Brutal Strike Damage"), TEXT("Dodge Rating"),
        TEXT("Defense Rating"), TEXT("Deflect Rating")
    };
    return Names[static_cast<int32>(Stat)];
}

const TCHAR* UHeroEquipment::AttributeName(EHeroAttribute Attribute)
{
    static const TCHAR* Names[] = {TEXT("Constitution"), TEXT("Brawn"), TEXT("Dexterity"), TEXT("Speed"), TEXT("Power"), TEXT("Brain")};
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
    if (Stat == EHeroStat::CritDamage || Stat == EHeroStat::BrutalDamage)
        return FString::Printf(TEXT("%.1f%%"), Value);
    return FString::Printf(TEXT("%.0f"), Value);
}

UHeroEquipment::UHeroEquipment()
{
    for (int32 i = 0; i < SlotCount; ++i)
    {
        const FString Path = FString::Printf(TEXT("/Game/Characters/Hyper/Gear/T_%s"), SlotName(EGearSlot(i)));
        ConstructorHelpers::FObjectFinderOptional<UTexture2D> Icon(*Path);
        HyperIcons.Add(Icon.Get());
    }
    for (const TCHAR* Name : CostumeParts)
    {
        ConstructorHelpers::FObjectFinder<UTexture2D> Icon(*FString::Printf(TEXT("/Game/Characters/Roach/Gear/T_%s"), Name));
        Icons.Add(Icon.Object);
    }
}

UTexture2D* UHeroEquipment::GetIcon(EGearSlot Slot) const
{
    if (IsRose()) return nullptr;
    if (IsHyper()) return HyperIcons[int32(Slot)];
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
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(RoachAttributes); ++Index)
        Base.Attributes[Index] = RoachAttributes[Index];
    Base[EHeroStat::WeaponDamage] = WeaponDamage;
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
    if (IsHyper() || IsRose()) return;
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
    Result.ItemLevel = FMath::Clamp(Level, 1, 60);
    Result.BlingValue = 1 + Result.ItemLevel - 1 + static_cast<int32>(Quality);
    Result.SetName = SetName;
    if (!SetName.IsNone()) Result.RequiredHero = TEXT("Roach");
    if (SetName == TEXT("Scurry") && Slot == EGearSlot::Boots)
    {
        Result.Attribute = EHeroAttribute::Speed;
        Result.AttributePoints = FMath::RandRange(1, 7);
    }
    else if (FMath::FRand() < .25f)
    {
        Result.Attribute = EHeroAttribute(FMath::RandRange(0, int32(EHeroAttribute::Count) - 1));
        Result.AttributePoints = FMath::RandRange(1, 3);
    }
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
        static constexpr float Units[] = {1.f, 5.f, 2.f, 0.025f, 5.f, 1.f, 1.f, 10.f, 3.f, 10.f, 10.f, 10.f};
        const float Progress = (Result.ItemLevel - 1) / 59.f;
        const float Value = Stat == EHeroStat::WeaponDamage
            ? FMath::RandRange(FMath::RoundToInt(FMath::Lerp(35.f,800.f,Progress)), FMath::RoundToInt(FMath::Lerp(45.f,1000.f,Progress)))
            : Units[static_cast<int32>(Stat)] * FMath::RandRange(1, 3) * (1.f + 0.15f * (Result.ItemLevel - 1));
        Result.Bonuses.Add({Stat, Value});
    }
    return Result;
}

float UHeroEquipment::GetPreferredDamageMultiplier() const
{
    const float Preferred = IsRose() ? GetAttribute(EHeroAttribute::Power) + GetAttribute(IsTank() ? EHeroAttribute::Constitution : EHeroAttribute::Strength)
        : GetAttribute(IsHyper() ? EHeroAttribute::Dexterity : EHeroAttribute::Constitution) + GetAttribute(EHeroAttribute::Speed);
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
        if (Item.Attribute != EHeroAttribute::Count)
            Result.Attributes[int32(Item.Attribute)] += Item.AttributePoints;
        for (const FGearBonus& Bonus : Item.Bonuses) Result[Bonus.Stat] += Bonus.Value;
    }
    const auto Extra = [&](EHeroAttribute Attribute) { return Result.Attributes[int32(Attribute)] - Base.Attributes[int32(Attribute)]; };
    Result[EHeroStat::DefenseRating] += 15.f * Extra(EHeroAttribute::Constitution);
    Result[EHeroStat::BrutalDamage] += 5.f * Extra(EHeroAttribute::Strength);
    Result[EHeroStat::CritRating] += 5.f * Extra(EHeroAttribute::Dexterity);
    Result[EHeroStat::DodgeRating] += 10.f * Extra(EHeroAttribute::Dexterity);
    Result[EHeroStat::MovementSpeed] += 10.f * Extra(EHeroAttribute::Speed);
    Result[EHeroStat::AttackSpeed] += .025f * Extra(EHeroAttribute::Speed);
    Result[EHeroStat::CritDamage] += 3.f * Extra(EHeroAttribute::Power);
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
        int32 Version = 12;
        int32 Level = 1;
        float XP = 0;
        int32 Blings = 0;
        uint8 Quest = 0;
        TArray<FHeroGear> Bag, Worn;
        TArray<uint8> Loadout;
        TArray<FHeroGear> Buyback;
        int32 Reputation = 0;
        uint8 Choices[5]{};
        int32 Rank = 1;
        int32 Upgrades = 0;
        TArray<FStorageTab> Storage{FStorageTab{}};
        uint8 Hero = 0;
        FHeroBuild Other, Third;
        uint8 Fortress = 0;

        bool Serialize(FArchive& Ar)
        {
            Ar << Version << Level << XP << Blings << Quest;
            if (Ar.IsError() || Version < 1 || Version > 12 || Level < 1 || Level > 60 || !FMath::IsFinite(XP)
                || XP < 0 || Blings < 0 || Quest > 3) return false;
            const auto SerializeItems = [&](TArray<FHeroGear>* Items, int32 Limit)
            {
                int32 Count = Items->Num();
                Ar << Count;
                if (Ar.IsError() || Count < 0 || Count > Limit) return false;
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
                    if (Version >= 6)
                    {
                        uint8 Attribute = uint8(Item.Attribute);
                        Ar << Attribute << Item.AttributePoints;
                        if (Attribute > uint8(EHeroAttribute::Count) || Item.AttributePoints < 0 || Item.AttributePoints > 7) return false;
                        Item.Attribute = EHeroAttribute(Attribute);
                    }
                    Item.Bonuses.SetNum(Lines);
                    for (auto& Bonus : Item.Bonuses)
                    {
                        uint8 Stat = uint8(Bonus.Stat);
                        Ar << Stat << Bonus.Value;
                        if (Stat >= StatCount || !FMath::IsFinite(Bonus.Value)) return false;
                        Bonus.Stat = EHeroStat(Stat);
                        if (Version < 7 && Bonus.Stat == EHeroStat::CritRating) Bonus.Value *= 10.f;
                    }
                }
                return !Ar.IsError();
            };
            if (!SerializeItems(&Bag, 100000) || !SerializeItems(&Worn, SlotCount)
                || (Version >= 4 && !SerializeItems(&Buyback, 15))) return false;
            if (Version >= 3)
            {
                int32 Count = Loadout.Num();
                Ar << Count;
                if (Count != 0 && Count != 8) return false;
                Loadout.SetNum(Count);
                for (uint8& Ability : Loadout)
                {
                    Ar << Ability;
                    if (Ability > (Version >= 8 ? 16 : 6) || Ability == 9) return false;
                }
            }
            if (Version >= 5) Ar << Reputation;
            if (Version >= 8)
            {
                for (uint8& Choice : Choices)
                {
                    Ar << Choice;
                    if (Choice > 3) return false;
                }
                Ar << Rank << Upgrades;
                if (Rank < 1 || Rank > 20 || Upgrades < 0) return false;
            }
            if (Version >= 9)
            {
                int32 Count = Storage.Num();
                Ar << Count;
                if (Ar.IsError() || Count < 1 || Count > 10000) return false;
                Storage.SetNum(Count);
                for (auto& Tab : Storage)
                {
                    Ar << Tab.Name;
                    if (Ar.IsError() || Tab.Name.IsEmpty() || Tab.Name.Len() > 24
                        || !SerializeItems(&Tab.Items, FStorageTab::Capacity)) return false;
                }
            }
            if (Version >= 10)
            {
                Ar << Hero;
                if (Hero > (Version >= 11 ? 2 : 1)) return false;
                const auto SerializeBuild = [&](FHeroBuild& Other)
                {
                    Ar << Other.Level << Other.XP;
                    if (Other.Level < 1 || Other.Level > 60 || !FMath::IsFinite(Other.XP) || Other.XP < 0
                        || !SerializeItems(&Other.Worn, SlotCount)) return false;
                    int32 Count = Other.Loadout.Num();
                    Ar << Count;
                    if (Count != 0 && Count != 8) return false;
                    Other.Loadout.SetNum(Count);
                    for (uint8& Ability : Other.Loadout)
                    {
                        Ar << Ability;
                        if (Ability > 16 || Ability == 9) return false;
                    }
                    for (uint8& Choice : Other.Choices) { Ar << Choice; if (Choice > 3) return false; }
                    Ar << Other.Rank << Other.Upgrades;
                    return Other.Rank >= 1 && Other.Rank <= 20 && Other.Upgrades >= 0;
                };
                if (!SerializeBuild(Other) || (Version >= 11 && !SerializeBuild(Third))) return false;
            }
            if (Version >= 12) Ar << Fortress;
            return !Ar.IsError() && Reputation >= 0 && Fortress <= 1;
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
    FProgress Data{12, HeroLevel, XP, Blings, uint8(TrainingQuest), Bag, Worn, Loadout, Buyback, VendorReputation};
    Data.Fortress = bLivingFortress;
    Data.Hero = uint8(ActiveHero);
    Data.Other = Builds[Data.Hero == 0 ? 1 : 0];
    Data.Third = Builds[Data.Hero == 2 ? 1 : 2];
    Data.Storage = Storage;
    FMemory::Memcpy(Data.Choices, TalentChoices, sizeof(TalentChoices));
    Data.Rank = UltimateRank;
    Data.Upgrades = UltimateUpgrades;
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
    Storage = MoveTemp(Data.Storage);
    VendorReputation = Data.Reputation;
    Loadout = MoveTemp(Data.Loadout);
    FMemory::Memcpy(TalentChoices, Data.Choices, sizeof(TalentChoices));
    UltimateRank = Data.Rank;
    UltimateUpgrades = Data.Upgrades;
    bLivingFortress = Data.Fortress != 0;
    ActiveHero = EHeroId(Data.Hero);
    Builds[Data.Hero == 0 ? 1 : 0] = MoveTemp(Data.Other);
    Builds[Data.Hero == 2 ? 1 : 2] = MoveTemp(Data.Third);
    for (auto& Item : Worn) Item.RequiredHero = HeroName();
    for (int32 Index = 0; Index < 3; ++Index)
        for (auto& Item : Builds[Index].Worn)
            Item.RequiredHero = Index == 0 ? TEXT("Roach") : Index == 1 ? TEXT("Hyper") : TEXT("Rose");
    for (auto& Item : Bag) if (Item.bAccountBound && Item.RequiredHero.IsNone()) Item.RequiredHero = TEXT("Roach");
    for (auto& Tab : Storage)
        for (auto& Item : Tab.Items) if (Item.bAccountBound && Item.RequiredHero.IsNone()) Item.RequiredHero = TEXT("Roach");
    for (auto& Item : Buyback) if (Item.bAccountBound && Item.RequiredHero.IsNone()) Item.RequiredHero = TEXT("Roach");
    ApplyHeroAttributes();
    Recalculate();
}

void UHeroEquipment::ApplyHeroAttributes()
{
    for (int32 i = 0; i < int32(EHeroAttribute::Count); ++i)
        Base.Attributes[i] = IsRose() ? RoseAttributes[i] : IsHyper() ? HyperAttributes[i] : RoachAttributes[i];
    Base[EHeroStat::EnergyOnHit] = IsHyper() ? 0.f : EnergyOnHit;
}

void UHeroEquipment::SwitchHero(EHeroId Hero)
{
    if (Hero == ActiveHero) return;
    const auto SwapBuild = [&](FHeroBuild& OtherHero)
    {
        Swap(HeroLevel, OtherHero.Level);
        Swap(XP, OtherHero.XP);
        Swap(Worn, OtherHero.Worn);
        Swap(Loadout, OtherHero.Loadout);
        for (int32 i = 0; i < 5; ++i) Swap(TalentChoices[i], OtherHero.Choices[i]);
        Swap(UltimateRank, OtherHero.Rank);
        Swap(UltimateUpgrades, OtherHero.Upgrades);
    };
    SwapBuild(Builds[uint8(ActiveHero)]);
    ActiveHero = Hero;
    SwapBuild(Builds[uint8(ActiveHero)]);
    ApplyHeroAttributes();
    ++BagRevision;
    RefreshStock();
    Recalculate();
    SaveProgress();
}

void UHeroEquipment::ResetProgress()
{
    bLivingFortress = false;
    for (auto& Build : Builds) Build = FHeroBuild{};
    HeroLevel = 1;
    Loadout.Reset();
    FMemory::Memzero(TalentChoices, sizeof(TalentChoices));
    UltimateRank = 1;
    UltimateUpgrades = 0;
    RefreshStock();
    XP = 0;
    Blings = 0;
    TrainingQuest = EQuest::Available;
    Bag.Reset();
    Worn.Reset();
    Buyback.Reset();
    Storage = {FStorageTab{}};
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

int32 UHeroEquipment::AddStorageTab()
{
    if (Storage.Num() >= 10000) return INDEX_NONE;
    const int32 Index = Storage.AddDefaulted();
    Storage[Index].Name = FString::Printf(TEXT("Storage %d"), Index + 1);
    ++BagRevision;
    SaveProgress();
    return Index;
}

void UHeroEquipment::RenameStorageTab(int32 Tab, FString Name)
{
    Name.TrimStartAndEndInline();
    if (!Storage.IsValidIndex(Tab) || Name.IsEmpty() || Name.Len() > 24) return;
    Storage[Tab].Name = MoveTemp(Name);
    ++BagRevision;
    SaveProgress();
}

bool UHeroEquipment::TransferStorage(int32 Tab, int32 Index, bool bDeposit)
{
    if (!Storage.IsValidIndex(Tab)) return false;
    auto& Stored = Storage[Tab].Items;
    auto& From = bDeposit ? Bag : Stored;
    auto& To = bDeposit ? Stored : Bag;
    if (!From.IsValidIndex(Index) || (bDeposit && Stored.Num() >= FStorageTab::Capacity)) return false;
    To.Add(MoveTemp(From[Index]));
    From.RemoveAt(Index);
    ++BagRevision;
    SaveProgress();
    return true;
}

void UHeroEquipment::Equip(int32 Index)
{
    if (!Bag.IsValidIndex(Index)) return;
    FHeroGear Item = Bag[Index];
    const FName Hero = HeroName();
    if (!Item.CanEquip(Hero)) return;
    Item.bAccountBound = true;
    Item.RequiredHero = Hero;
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

float UHeroEquipment::RatingFraction(EHeroStat Stat, float Bonus) const
{
    float Curve;
    switch (Stat)
    {
        case EHeroStat::CritRating: Curve = CriticalCurve; break;
        case EHeroStat::BrutalRating: Curve = BrutalCurve; break;
        case EHeroStat::DodgeRating: Curve = DodgeCurve; break;
        case EHeroStat::DefenseRating: Curve = DefenseCurve; break;
        case EHeroStat::DeflectRating: Curve = DeflectCurve; break;
        default: return 0.f;
    }
    const float Rating = FMath::Max(0.f, Total[Stat] + Bonus);
    const float Limit = Stat == EHeroStat::CritRating || Stat == EHeroStat::BrutalRating ? .5f : 1.f;
    return Limit * Rating / (Rating + FMath::Max(1.f, Curve));
}

float UHeroEquipment::GetCriticalChance() const
{
    return FMath::Clamp(CriticalChance / 100.f + RatingFraction(EHeroStat::CritRating), 0.f, 1.f);
}

float UHeroEquipment::GetAttackDamage(float AbilityDamage) const
{
    const float Physical = 1.f + .02f * GetBonusAttribute(EHeroAttribute::Strength);
    const float Ability = 1.f + .02f * GetBonusAttribute(EHeroAttribute::Power);
    return (AbilityDamage * Ability + Total[EHeroStat::WeaponDamage]) * GetPreferredDamageMultiplier() * Physical;
}

float UHeroEquipment::RollDamage(float Damage, float CritRoll, float BrutalRoll, bool* Critical, bool* Brutal, float ChanceBonus, float Modifier, float Stored, float CritBonus) const
{
    const float Hit = (GetAttackDamage(Damage) + Stored) * Modifier;
    const bool bCritical = CritRoll < GetCriticalChance() + ChanceBonus + CritBonus / 100.f;
    const bool bBrutal = bCritical && BrutalRoll < RatingFraction(EHeroStat::BrutalRating) + ChanceBonus;
    if (Critical) *Critical = bCritical;
    if (Brutal) *Brutal = bBrutal;
    if (!bCritical) return Hit;
    return Hit * (bBrutal ? Total[EHeroStat::BrutalDamage] : Total[EHeroStat::CritDamage] + CritBonus) / 100.f;
}
