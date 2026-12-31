#include "HeroEquipment.h"
#include "HeroCombat.h"
#include "LevelPortal.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "UObject/StrongObjectPtr.h"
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
            Brush.ImageSize = FVector2D(60, 60);
            Brush.DrawAs = ESlateBrushDrawType::Image;
        }
        SetVisibility(EVisibility::SelfHitTestInvisible);
        SheetArt.Reset(LoadObject<UTexture2D>(nullptr, TEXT("/Game/Characters/Roach/T_RoachSheet.T_RoachSheet")));
        Background.SetResourceObject(SheetArt.Get());
        Background.DrawAs = ESlateBrushDrawType::Image;
        Background.ImageSize = FVector2D(840, 920);
        ChildSlot.HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(12)
        [
            SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
            [
                SNew(SBox).WidthOverride(840).HeightOverride(920)
                [
                    SNew(SBorder).Padding(0)
                    .BorderImage(&Background)
                    .OnMouseButtonDown_Lambda([](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); })
                    .OnMouseButtonUp_Lambda([](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); })
                    [
                        SAssignNew(Canvas,SConstraintCanvas)
                        + SConstraintCanvas::Slot().Alignment(FVector2D::ZeroVector).Offset(FMargin(686,18,110,48))
                        [
                            SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").IsFocusable(false)
                            .OnClicked_Lambda([this] { Controller->ToggleCharacterSheet(); return FReply::Handled(); })
                        ]
                        + SConstraintCanvas::Slot().Alignment(FVector2D::ZeroVector).Offset(FMargin(32,148,358,314))
                        [
                            SAssignNew(StatView,SWidgetSwitcher)
                            + SWidgetSwitcher::Slot()[SAssignNew(Stats,SVerticalBox)]
                            + SWidgetSwitcher::Slot()
                            [
                                SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                                .BorderBackgroundColor(FLinearColor(0.01f,0.018f,0.025f))
                                [SNew(SScrollBox) + SScrollBox::Slot()[SAssignNew(Comparison,SVerticalBox)]]
                            ]
                        ]
                        + SConstraintCanvas::Slot().Alignment(FVector2D::ZeroVector).Offset(FMargin(190,510,158,40))
                        [Button(bVendor ? TEXT("Backpack") : TEXT("Test vendor"), [this] { ShowStock(!bVendor); })]
                        + SConstraintCanvas::Slot().Alignment(FVector2D::ZeroVector).Offset(FMargin(365,510,200,40))
                        [
                            SNew(STextBlock).ColorAndOpacity(Gold).Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
                            .Text_Lambda([this]
                            {
                                return FText::Format(NSLOCTEXT("RoachSheet", "Blings", "Blings  {0}"),
                                    FText::AsNumber(Equipment.IsValid() ? Equipment->GetBlings() : 0));
                            })
                        ]
                        + SConstraintCanvas::Slot().Alignment(FVector2D::ZeroVector).Offset(FMargin(31,561,784,320))
                        [
                            SAssignNew(List,SScrollBox).Clipping(EWidgetClipping::ClipToBounds).ScrollBarVisibility(EVisibility::Collapsed)
                            + SScrollBox::Slot()[SAssignNew(Grid,SUniformGridPanel).SlotPadding(FMargin(4)).MinDesiredSlotWidth(86).MinDesiredSlotHeight(80)]
                        ]
                        + SConstraintCanvas::Slot().Alignment(FVector2D::ZeroVector).Offset(FMargin(417,96,405,380)).ZOrder(2)
                        [
                            SAssignNew(Info,SBorder).Padding(16).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                            .BorderBackgroundColor(FLinearColor(0.012f,0.02f,0.03f))
                            [SAssignNew(Details,SVerticalBox)]
                        ]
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
    TStrongObjectPtr<UTexture2D> SheetArt;
    FSlateBrush Background;
    TSharedPtr<SConstraintCanvas> Canvas;
    TSharedPtr<SUniformGridPanel> Grid;
    TSharedPtr<SBorder> Info;
    TArray<TSharedPtr<SWidget>> WornButtons;
    TSharedPtr<SVerticalBox> Stats, Details;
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
        return SNew(SButton).IsFocusable(false).ContentPadding(3)
            .ButtonColorAndOpacity((Item.GetColor() * 0.55f).CopyWithNewOpacity(1.f))
            .ToolTipText(FText::FromString(Item.GetName()))
            .OnClicked_Lambda([Action] { Action(); return FReply::Handled(); })
            [
                SNew(SBox).WidthOverride(70).HeightOverride(66).HAlign(HAlign_Center).VAlign(VAlign_Center)
                [SNew(SImage).Image(&Icons[static_cast<int32>(Item.Slot)])]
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
        for (const auto& ButtonWidget : WornButtons) Canvas->RemoveSlot(ButtonWidget.ToSharedRef());
        WornButtons.Reset();
        Grid->ClearChildren();
        // Reserve the entire nine-column grid even when the backpack is nearly empty.
        Grid->AddSlot(8, 3)[SNew(SBox).Visibility(EVisibility::HitTestInvisible)];
        Info->SetVisibility(EVisibility::Collapsed);
        Details->ClearChildren();
        LastBagCount = Equipment->GetBag().Num();
        const EHeroStat Order[] = {
            EHeroStat::WeaponDamage, EHeroStat::CritChance, EHeroStat::CritDamage, EHeroStat::BrutalRating,
            EHeroStat::BrutalDamage, EHeroStat::AttackSpeed, EHeroStat::MovementSpeed, EHeroStat::HealthOnHit,
            EHeroStat::EnergyOnHit, EHeroStat::DodgeRating, EHeroStat::DefenseRating, EHeroStat::DeflectRating
        };
        for (int32 Index = 0; Index < UE_ARRAY_COUNT(Order); ++Index)
        {
            const auto Stat = Order[Index];
            const FString Value = Stat == EHeroStat::WeaponDamage ? Controller->GetCombat()->GetBasicDamageRange()
                : UHeroEquipment::FormatStat(Stat, Equipment->GetTotal()[Stat]);
            const FLinearColor Row = FLinearColor::FromSRGBColor(Index % 2 ? FColor(26,35,44) : FColor(32,45,55));
            Stats->AddSlot().FillHeight(1).Padding(279,0,0,0)
            [
                SNew(SBorder).Padding(FMargin(5,0)).VAlign(VAlign_Center)
                .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Row)
                [Text(Value, FLinearColor::White, 11)]
            ];
        }
        const FVector2D Positions[] = {{708,148},{437,148},{437,254},{437,360},{708,254},{708,360}};
        const auto& Worn = Equipment->GetWorn();
        for (int32 Index = 0; Index < Worn.Num(); ++Index)
        {
            const auto Point = Positions[static_cast<int32>(Worn[Index].Slot)];
            auto Entry = ItemButton(Worn[Index], [this,Index]
            {
                bInspectingWorn = true;
                Selected = Index;
                Refresh();
            });
            WornButtons.Add(Entry);
            Canvas->AddSlot().Alignment(FVector2D::ZeroVector).Offset(FMargin(Point.X,Point.Y,94,62))[Entry];
        }
        const auto& Items = bVendor ? Equipment->GetStock() : Equipment->GetBag();

        for (int32 Index = 0; Index < Items.Num(); ++Index)
        {
            const FHeroGear& Item = Items[Index];
            auto Entry = ItemButton(Item, [this,Index] { bInspectingWorn = false; Selected = Index; Refresh(); });
            Entry->SetOnHovered(FSimpleDelegate::CreateLambda([this,Index] { Hovered = Index; }));
            Entry->SetOnUnhovered(FSimpleDelegate::CreateLambda([this] { Hovered = INDEX_NONE; }));
            Grid->AddSlot(Index % 9, Index / 9)[Entry];
        }
        const auto& Inspection = bInspectingWorn ? Equipment->GetWorn() : Items;
        if (!Inspection.IsValidIndex(Selected)) return;
        Info->SetVisibility(EVisibility::Visible);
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
        Details->AddSlot().AutoHeight()[Button(TEXT("Back"), [this] { Selected = INDEX_NONE; Refresh(); })];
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
