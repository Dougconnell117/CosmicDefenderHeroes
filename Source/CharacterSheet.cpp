#include "HeroEquipment.h"
#include "HeroCombat.h"
#include "LevelPortal.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Images/SImage.h"
#include "Engine/Texture2D.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

class SCharacterSheet final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SCharacterSheet) {}
        SLATE_ARGUMENT(APortalPlayerController*, Controller)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args)
    {
        Controller = Args._Controller;
        Equipment = Controller->GetCombat()->GetEquipment();
        for (int32 Index = 0; Index < static_cast<int32>(EGearSlot::Count); ++Index)
        {
            auto& Brush = Icons[Index];
            Brush.SetResourceObject(Equipment->GetIcon(static_cast<EGearSlot>(Index)));
            Brush.ImageSize = FVector2D(22, 22);
            Brush.DrawAs = ESlateBrushDrawType::Image;
        }
        SetVisibility(EVisibility::SelfHitTestInvisible);
        ChildSlot.HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(18, 24)
        [
            SNew(SBox).WidthOverride(740).HeightOverride(540)
            [
                SNew(SBorder).Padding(14).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(FLinearColor(0.012f,0.018f,0.028f,0.98f))
                .OnMouseButtonDown_Lambda([](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); })
                .OnMouseButtonUp_Lambda([](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); })
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,10)
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().FillWidth(1)[Text(TEXT("Roach"), Gold, 19)]
                        + SHorizontalBox::Slot().AutoWidth().Padding(4,0)[Button(TEXT("Backpack"), [this] { ShowStock(false); })]
                        + SHorizontalBox::Slot().AutoWidth().Padding(4,0)[Button(TEXT("Test vendor"), [this] { ShowStock(true); })]
                        + SHorizontalBox::Slot().AutoWidth().Padding(4,0)[Button(TEXT("Close  C"), [this] { Controller->ToggleCharacterSheet(); })]
                    ]
                    + SVerticalBox::Slot().FillHeight(1)
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().FillWidth(1.5f).Padding(0,0,10,0)
                        [
                            SAssignNew(StatView,SWidgetSwitcher)
                            + SWidgetSwitcher::Slot()[SAssignNew(Stats,SVerticalBox)]
                            + SWidgetSwitcher::Slot()[SAssignNew(Comparison,SVerticalBox)]
                        ]
                        + SHorizontalBox::Slot().FillWidth(1)
                        [
                            SNew(SVerticalBox)
                            + SVerticalBox::Slot().AutoHeight()[SAssignNew(Equipped,SVerticalBox)]
                            + SVerticalBox::Slot().FillHeight(1).Padding(0,10,0,0)[SAssignNew(Details,SVerticalBox)]
                        ]
                        + SHorizontalBox::Slot().FillWidth(0.94f).Padding(10,0,0,0)[SAssignNew(List,SScrollBox)]
                    ]
                ]
            ]
        ];
        Refresh();
    }

private:
    const FLinearColor Gold{0.96f,0.51f,0.12f};
    const FLinearColor Muted{0.56f,0.64f,0.74f};
    TWeakObjectPtr<APortalPlayerController> Controller;
    TWeakObjectPtr<UHeroEquipment> Equipment;
    TSharedPtr<SVerticalBox> Stats, Equipped, Details;
    TSharedPtr<SWidgetSwitcher> StatView;
    TSharedPtr<SVerticalBox> Comparison;
    int32 Hovered = INDEX_NONE;
    TSharedPtr<SScrollBox> List;
    bool bVendor = false;
    bool bInspectingWorn = false;
    int32 Selected = INDEX_NONE;
    int32 LastBagCount = 0;

    static TSharedRef<SWidget> Text(const FString& Value, FLinearColor Color = FLinearColor::White, int32 Size = 10)
    {
        return SNew(STextBlock).Text(FText::FromString(Value)).ColorAndOpacity(Color)
            .Font(FCoreStyle::GetDefaultFontStyle("Bold", Size));
    }

    static TSharedRef<SButton> Button(const FString& Value, TFunction<void()> Action, FLinearColor Color = FLinearColor::White)
    {
        return SNew(SButton).IsFocusable(false).ContentPadding(FMargin(6,4))
            .ButtonColorAndOpacity(FLinearColor(0.04f,0.07f,0.11f))
            .OnClicked_Lambda([Action] { Action(); return FReply::Handled(); })
            [Text(Value, Color)];
    }

    FSlateBrush Icons[static_cast<int32>(EGearSlot::Count)];

    TSharedRef<SButton> ItemButton(const FHeroGear& Item, TFunction<void()> Action)
    {
        const FLinearColor Color = Item.GetColor();
        return SNew(SButton).IsFocusable(false).ContentPadding(FMargin(4, 2))
            .ButtonColorAndOpacity(FLinearColor(0.04f,0.07f,0.11f))
            .OnClicked_Lambda([Action] { Action(); return FReply::Handled(); })
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth()
                [
                    SNew(SBorder).Padding(1).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                    .BorderBackgroundColor((Color * 0.55f).CopyWithNewOpacity(1.f))
                    [SNew(SImage).Image(&Icons[static_cast<int32>(Item.Slot)])]
                ]
                + SHorizontalBox::Slot().Padding(6,0).VAlign(VAlign_Center)
                [Text(Item.GetName(), Color)]
            ];
    }

    void ShowStock(bool bShow)
    {
        bVendor = bShow;
        bInspectingWorn = false;
        Selected = INDEX_NONE;
        Refresh();
        List->ScrollToStart();
    }

    void Refresh()
    {
        if (!Equipment.IsValid()) return;
        Hovered = INDEX_NONE;
        StatView->SetActiveWidgetIndex(0);
        Stats->ClearChildren();
        Equipped->ClearChildren();
        List->ClearChildren();
        Details->ClearChildren();
        LastBagCount = Equipment->GetBag().Num();
        const auto AddRow = [&](const FString& Name, const FString& Base, const FString& Bonus, const FString& Total, FLinearColor Color)
        {
            Stats->AddSlot().AutoHeight().Padding(0,5)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(2.5f)[Text(Name, Color, 9)]
                + SHorizontalBox::Slot().FillWidth(1)[Text(Base, Muted, 9)]
                + SHorizontalBox::Slot().FillWidth(1)[Text(Bonus, Gold, 9)]
                + SHorizontalBox::Slot().FillWidth(1)[Text(Total, Color, 9)]
            ];
        };
        AddRow(TEXT("Stats"), TEXT("Base"), TEXT("Gear"), TEXT("Total"), Gold);
        for (int32 Index = 0; Index < static_cast<int32>(EHeroStat::Count); ++Index)
        {
            const auto Stat = static_cast<EHeroStat>(Index);
            const float Base = Equipment->GetBase()[Stat];
            const float Total = Equipment->GetTotal()[Stat];
            AddRow(UHeroEquipment::StatName(Stat), UHeroEquipment::FormatStat(Stat, Base),
                UHeroEquipment::FormatStat(Stat, Total - Base), UHeroEquipment::FormatStat(Stat, Total), FLinearColor::White);
        }
        Stats->AddSlot().AutoHeight().Padding(0,12,0,4)[Text(TEXT("Rating effects"), Gold)];
        for (EHeroStat Stat : {EHeroStat::BrutalRating,EHeroStat::DodgeRating,EHeroStat::DefenseRating,EHeroStat::DeflectRating})
        {
            const FString Line = FString::Printf(TEXT("%s    %.1f%%"), UHeroEquipment::StatName(Stat), Equipment->RatingFraction(Stat)*100.f);
            Stats->AddSlot().AutoHeight().Padding(0,3)[Text(Line, Muted, 9)];
        }
        Equipped->AddSlot().AutoHeight().Padding(0,5)[Text(TEXT("Equipped"), Gold)];
        for (int32 Index = 0; Index < static_cast<int32>(EGearSlot::Count); ++Index)
        {
            const auto Slot = static_cast<EGearSlot>(Index);
            const FHeroGear* Item = Equipment->GetWorn().FindByPredicate([Slot](const FHeroGear& Gear) { return Gear.Slot == Slot; });
            if (Item)
            {
                Equipped->AddSlot().AutoHeight().Padding(0,2)
                [ItemButton(*Item, [this,Slot]
                {
                    bInspectingWorn = true;
                    Selected = Equipment->GetWorn().IndexOfByPredicate([Slot](const FHeroGear& Gear) { return Gear.Slot == Slot; });
                    Refresh();
                })];
            }
            else
            {
                Equipped->AddSlot().AutoHeight().Padding(6,6)[Text(UHeroEquipment::SlotName(Slot), Muted)];
            }
        }
        const auto& Items = bVendor ? Equipment->GetStock() : Equipment->GetBag();
        List->AddSlot().Padding(0,5)[Text(bVendor ? TEXT("Free test gear") : TEXT("Backpack"), Gold)];
        for (int32 Index = 0; Index < Items.Num(); ++Index)
        {
            const FHeroGear& Item = Items[Index];
            auto Entry = ItemButton(Item, [this,Index] { bInspectingWorn = false; Selected = Index; Refresh(); });
            Entry->SetOnHovered(FSimpleDelegate::CreateLambda([this,Index] { Hovered = Index; }));
            Entry->SetOnUnhovered(FSimpleDelegate::CreateLambda([this] { Hovered = INDEX_NONE; }));
            List->AddSlot().Padding(0,2)[Entry];
        }
        const auto& Inspection = bInspectingWorn ? Equipment->GetWorn() : Items;
        if (!Inspection.IsValidIndex(Selected)) return;
        const FHeroGear& Item = Inspection[Selected];
        Details->AddSlot().AutoHeight()[Text(Item.GetName(), Item.GetColor())];
        for (const FGearBonus& Bonus : Item.Bonuses)
        {
            const TCHAR* Name = Bonus.Stat == EHeroStat::WeaponDamage ? TEXT("Weapon Damage") : UHeroEquipment::StatName(Bonus.Stat);
            Details->AddSlot().AutoHeight().Padding(0,2)
            [Text(FString::Printf(TEXT("+%s  %s"), *UHeroEquipment::FormatStat(Bonus.Stat, Bonus.Value), Name), FLinearColor::White, 9)];
        }
        if (!Item.SetName.IsNone())
        {
            const int32 Pieces = Equipment->GetSetCount(Item.SetName);
            Details->AddSlot().AutoHeight().Padding(0,6,0,2)[Text(FString::Printf(TEXT("%s   %d/6"), *Item.SetName.ToString(), Pieces), Gold)];
            Details->AddSlot().AutoHeight()[Text(TEXT("2   +5 Weapon Damage"), Pieces >= 2 ? Gold : Muted, 9)];
            Details->AddSlot().AutoHeight()[Text(TEXT("4   +100 Deflect Rating"), Pieces >= 4 ? Gold : Muted, 9)];
            Details->AddSlot().AutoHeight()[Text(TEXT("6   +100 Brutal Rating"), Pieces >= 6 ? Gold : Muted, 9)];
        }
        Details->AddSlot().AutoHeight().Padding(0,7)
        [Button(bInspectingWorn ? TEXT("Unequip") : bVendor ? TEXT("Take") : TEXT("Equip"), [this]
        {
            if (bInspectingWorn) Equipment->Unequip(Equipment->GetWorn()[Selected].Slot);
            else if (bVendor) Equipment->TakeStock(Selected);
            else Equipment->Equip(Selected);
            Selected = INDEX_NONE;
            bInspectingWorn = false;
            Refresh();
        })];
    }

    void Compare(const FHeroGear& Candidate)
    {
        Comparison->ClearChildren();
        const FHeroGear* Current = Equipment->GetWorn().FindByPredicate([&](const FHeroGear& Gear) { return Gear.Slot == Candidate.Slot; });
        const auto Describe = [&](const FHeroGear* Item, const TCHAR* Title)
        {
            Comparison->AddSlot().AutoHeight().Padding(0,6)[Text(Title, Gold)];
            if (!Item)
            {
                Comparison->AddSlot().AutoHeight()[Text(TEXT("Empty slot"), Muted)];
                return;
            }
            Comparison->AddSlot().AutoHeight()[Text(Item->GetName(), Item->GetColor())];
            for (const FGearBonus& Bonus : Item->Bonuses)
            {
                Comparison->AddSlot().AutoHeight().Padding(0,1)
                [Text(FString::Printf(TEXT("+%s  %s"), *UHeroEquipment::FormatStat(Bonus.Stat, Bonus.Value),
                    UHeroEquipment::StatName(Bonus.Stat)), FLinearColor::White, 9)];
            }
        };
        Describe(Current, TEXT("Equipped"));
        Describe(&Candidate, TEXT("Hovered"));
        Comparison->AddSlot().AutoHeight().Padding(0,6)[Text(TEXT("Change including set bonuses"), Gold)];
        const FHeroStats Preview = Equipment->Preview(Candidate);
        for (int32 Index = 0; Index < static_cast<int32>(EHeroStat::Count); ++Index)
        {
            const auto Stat = static_cast<EHeroStat>(Index);
            const float Delta = Preview[Stat] - Equipment->GetTotal()[Stat];
            if (FMath::IsNearlyZero(Delta)) continue;
            Comparison->AddSlot().AutoHeight().Padding(0,1)
            [Text(FString::Printf(TEXT("%s%s  %s"), Delta > 0 ? TEXT("+") : TEXT(""),
                *UHeroEquipment::FormatStat(Stat, Delta), UHeroEquipment::StatName(Stat)),
                Delta > 0 ? FLinearColor::Green : FLinearColor::Red, 9)];
        }
    }

    virtual void Tick(const FGeometry& Geometry, double Time, float DeltaTime) override
    {
        SCompoundWidget::Tick(Geometry, Time, DeltaTime);
        if (!Equipment.IsValid()) return;
        if (LastBagCount != Equipment->GetBag().Num()) Refresh();
        const auto& Items = bVendor ? Equipment->GetStock() : Equipment->GetBag();
        const bool bCompare = Items.IsValidIndex(Hovered) && FSlateApplication::Get().GetModifierKeys().IsAltDown();
        if (bCompare && (StatView->GetActiveWidgetIndex() == 0 || LastCompared != Hovered))
        {
            Compare(Items[Hovered]);
            LastCompared = Hovered;
        }
        StatView->SetActiveWidgetIndex(bCompare ? 1 : 0);
    }
    int32 LastCompared = INDEX_NONE;
};

TSharedRef<SWidget> CreateCharacterSheet(APortalPlayerController* Controller)
{
    return SNew(SCharacterSheet).Controller(Controller);
}
