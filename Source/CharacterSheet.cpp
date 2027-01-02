#include "HeroEquipment.h"
#include "GearDrag.h"
#include "Rendering/DrawElements.h"
#include "Misc/MessageDialog.h"
#include "Kismet/GameplayStatics.h"
#include "HeroCombat.h"
#include "LevelPortal.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "UObject/StrongObjectPtr.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Images/SImage.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

class SGearButton final : public SButton
{
public:
    FSimpleDelegate EquipItem;
    TFunction<void(bool)> TransferItem;
    virtual FCursorReply OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const override
    {
        if (TransferItem) return FCursorReply::Cursor(EMouseCursor::None);
        return SButton::OnCursorQuery(Geometry, Event);
    }
    TFunction<TSharedRef<FGearDrag>()> DragItem;
    virtual FReply OnDragDetected(const FGeometry&, const FPointerEvent&) override
    {
        if (!DragItem) return FReply::Unhandled();
        auto Operation = DragItem();
        Operation->Initialize();
        return FReply::Handled().BeginDragDrop(Operation);
    }
    virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
    {
        if (Event.GetEffectingButton() == EKeys::RightMouseButton && TransferItem)
        {
            if (Event.IsAltDown()) TransferItem(true);
            else if (!Event.IsShiftDown() && !Event.IsControlDown() && !Event.IsCommandDown()) TransferItem(false);
            return FReply::Handled();
        }
        auto Reply = SButton::OnMouseButtonDown(Geometry, Event);
        if (DragItem && Event.GetEffectingButton() == EKeys::LeftMouseButton)
            Reply.DetectDrag(AsShared(), EKeys::LeftMouseButton);
        return Reply;
    }
    virtual FReply OnMouseButtonDoubleClick(const FGeometry& Geometry, const FPointerEvent& Event) override
    {
        if (Event.GetEffectingButton() == EKeys::LeftMouseButton && EquipItem.ExecuteIfBound())
            return FReply::Handled();
        return SButton::OnMouseButtonDoubleClick(Geometry, Event);
    }
};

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
        auto* EmptyMaterial = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Characters/Hyper/M_EmptySlot.M_EmptySlot"));
        for (int32 Index = 0; Index < static_cast<int32>(EGearSlot::Count); ++Index)
        {
            auto& Brush = Icons[Index];
            Brush.SetResourceObject(Equipment->GetIcon(static_cast<EGearSlot>(Index)));
            Brush.ImageSize = FVector2D(60, 60);
            Brush.DrawAs = ESlateBrushDrawType::Image;
            if (EmptyMaterial && Brush.GetResourceObject())
            {
                auto* Instance = UMaterialInstanceDynamic::Create(EmptyMaterial,Controller.Get());
                Instance->SetTextureParameterValue(TEXT("Item"),Equipment->GetIcon(EGearSlot(Index)));
                EmptyMaterials.Emplace(Instance);
                EmptyIcons[Index] = Brush;
                EmptyIcons[Index].SetResourceObject(Instance);
            }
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
                        + SConstraintCanvas::Slot().Alignment(FVector2D::ZeroVector).Offset(FMargin(180,22,150,44))
                        [
                            SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                            .BorderBackgroundColor(FLinearColor::FromSRGBColor(FColor(18,23,29)))
                            .VAlign(VAlign_Center).HAlign(HAlign_Center)
                            [
                                SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
                                .ColorAndOpacity(Muted).Text_Lambda([this]
                                {
                                    return FText::FromString(FString::Printf(TEXT("%s  %d"), Equipment.IsValid() && Equipment->IsLevelTest()
                                        ? TEXT("TEST LV.") : TEXT("LEVEL"), Equipment.IsValid() ? Equipment->HeroLevel : 1));
                                })
                            ]
                        ]
                        + SConstraintCanvas::Slot().Alignment(FVector2D::ZeroVector).Offset(FMargin(686,18,110,48))
                        [
                            SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").IsFocusable(false)
                            .OnClicked_Lambda([this] { Controller->ToggleCharacterSheet(); return FReply::Handled(); })
                        ]
                        + SConstraintCanvas::Slot().Alignment(FVector2D::ZeroVector).Offset(FMargin(32,98,358,44))
                        [
                            SNew(SHorizontalBox)
                            + SHorizontalBox::Slot().Padding(2)[Button(TEXT("Hero"), [this] { bShowStats = false; Refresh(); })]
                            + SHorizontalBox::Slot().Padding(2)[Button(TEXT("Stats"), [this] { bShowStats = true; Refresh(); })]
                        ]
                        + SConstraintCanvas::Slot().Alignment(FVector2D::ZeroVector).Offset(FMargin(32,148,358,314))
                        [
                            SAssignNew(Stats,SVerticalBox)
                        ]
                        + SConstraintCanvas::Slot().Alignment(FVector2D::ZeroVector).Offset(FMargin(580,510,185,40))
                        [Button(TEXT("Reset progress"), [this]
                        {
                            if (!Equipment.IsValid() || !Controller.IsValid()) return;
                            if (FMessageDialog::Open(EAppMsgType::YesNo,
                                FText::FromString(TEXT("Erase Roach's level, XP, quest, gear and Blings?"))) != EAppReturnType::Yes) return;
                            Equipment->ResetProgress();
                            UGameplayStatics::OpenLevel(Controller.Get(), TEXT("/Game/Levels/MainBase"));
                        })]
                        + SConstraintCanvas::Slot().Alignment(FVector2D::ZeroVector).Offset(FMargin(595,882,215,26))
                        [
                            SNew(STextBlock).Justification(ETextJustify::Right).ColorAndOpacity(Gold).Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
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
                        + SConstraintCanvas::Slot().Alignment(FVector2D::ZeroVector).Offset(FMargin(18,96,804,380)).ZOrder(3)
                        [SAssignNew(Comparison,SHorizontalBox).Visibility(EVisibility::Collapsed)]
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
        if (Equipment->IsHyper() || Equipment->IsRose())
        {
            PortraitArt.Reset(LoadObject<UTexture2D>(nullptr,Equipment->IsRose() ? TEXT("/Game/Characters/Rose/T_Portrait.T_Portrait") : TEXT("/Game/Characters/Hyper/T_Portrait.T_Portrait")));
            Portrait.SetResourceObject(PortraitArt.Get());
            Portrait.DrawAs = ESlateBrushDrawType::Image;
            Canvas->AddSlot().Alignment(FVector2D::ZeroVector).Offset(FMargin(535,148,168,274))
                [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.02f,.03f,.04f))
                    .VAlign(VAlign_Center)[SNew(SBox).HeightOverride(168)[SNew(SImage).Image(&Portrait)]]];
            Canvas->AddSlot().Alignment(FVector2D::ZeroVector).Offset(FMargin(22,20,155,46))
                [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.02f,.03f,.04f))
                    .VAlign(VAlign_Center)[Text(Equipment->IsRose() ? TEXT("ROSE") : TEXT("HYPER"),Gold,20)]];
        }
        Refresh();
    }

private:
    const FLinearColor Gold{0.96f,0.51f,0.12f};
    const FLinearColor Muted{0.56f,0.64f,0.74f};
    TWeakObjectPtr<APortalPlayerController> Controller;
    TWeakObjectPtr<UHeroEquipment> Equipment;
    TStrongObjectPtr<UTexture2D> SheetArt;
    FSlateBrush Background;
    TStrongObjectPtr<UTexture2D> PortraitArt;
    FSlateBrush Portrait;
    TArray<TStrongObjectPtr<UMaterialInstanceDynamic>> EmptyMaterials;
    FSlateBrush EmptyIcons[int32(EGearSlot::Count)];
    TSharedPtr<SConstraintCanvas> Canvas;
    TSharedPtr<SUniformGridPanel> Grid;
    TSharedPtr<SBorder> Info;
    TArray<TSharedPtr<SWidget>> WornButtons;
    TSharedPtr<SVerticalBox> Stats, Details;
    TSharedPtr<SHorizontalBox> Comparison;
    int32 Hovered = INDEX_NONE;
    TSharedPtr<SScrollBox> List;
    bool bShopActive = false;
    bool bInspectingWorn = false;
    int32 Selected = INDEX_NONE;
    int32 LastRevision = -1;
    bool bLastRelentless = false;
    bool bLastUltimate = false;
    bool bShowStats = false;
    int32 LastLevel = 0;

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

    TSharedRef<SGearButton> ItemButton(const FHeroGear& Item, TFunction<void()> Action)
    {
        return SNew(SGearButton).IsFocusable(false).ContentPadding(3)
            .ButtonColorAndOpacity((Item.GetColor() * 0.55f).CopyWithNewOpacity(1.f))
            .ToolTipText(FText::FromString(FString::Printf(TEXT("%s  Lv. %d"), *Item.GetName(), Item.ItemLevel)))
            .OnClicked_Lambda([Action] { Action(); return FReply::Handled(); })
            [
                SNew(SBox).WidthOverride(70).HeightOverride(66).HAlign(HAlign_Center).VAlign(VAlign_Center)
                [SNew(SImage).Image(&Icons[static_cast<int32>(Item.Slot)])]
            ];
    }

    void AddFooter(SVerticalBox& Rows, const FHeroGear& Item)
    {
        Rows.AddSlot().AutoHeight().Padding(0,4,0,0)
        [Text(Item.BindingText(), Item.CanEquip(Equipment->HeroName()) ? Muted : FLinearColor::Red, 10)];
        Rows.AddSlot().FillHeight(1).VAlign(VAlign_Bottom).Padding(0,4,0,0)
        [
            SNew(SBorder).Padding(0,1).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(FLinearColor(0.14f,0.19f,0.23f))
            [
                SNew(SBorder).Padding(0,5).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(FLinearColor(0.012f,0.02f,0.03f))
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1)
                    [Text(FString::Printf(TEXT("Item level  %d"), Item.ItemLevel), FLinearColor::White, 11)]
                    + SHorizontalBox::Slot().AutoWidth()
                    [Text(FString::Printf(TEXT("Sell price  %d Blings"), Item.BlingValue), Gold, 10)]
                ]
            ]
        ];
    }

    void Refresh()
    {
        if (!Equipment.IsValid()) return;
        Hovered = INDEX_NONE;
        Comparison->SetVisibility(EVisibility::Collapsed);
        if (Stats) Stats->ClearChildren();
        for (const auto& ButtonWidget : WornButtons) Canvas->RemoveSlot(ButtonWidget.ToSharedRef());
        WornButtons.Reset();
        Grid->ClearChildren();
        // Reserve the entire nine-column grid even when the backpack is nearly empty.
        Grid->AddSlot(8, 3)[SNew(SBox).Visibility(EVisibility::HitTestInvisible)];
        Info->SetVisibility(EVisibility::Collapsed);
        Details->ClearChildren();
        LastRevision = Equipment->GetBagRevision();
        bLastRelentless = Controller->GetCombat()->GetRelentlessRemaining() > 0.f;
        bLastUltimate = Controller->GetCombat()->IsUltimateActive();
        bShopActive = Controller->IsVendorOpen();
        LastLevel = Equipment->HeroLevel;
        const auto Row = [this](const FString& Name, const FString& Value, FLinearColor Tint, int32 Size)
        {
            Stats->AddSlot().FillHeight(1)
            [
                SNew(SBorder).Padding(8,0).VAlign(VAlign_Center)
                .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.012f,.02f,.03f))
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1)[Text(Name,Tint,Size)]
                    + SHorizontalBox::Slot().AutoWidth()[Text(Value,Tint,Size)]
                ]
            ];
        };
        if (!bShowStats)
        {
            const FLinearColor Colors[] = {{1,.08f,.06f},{1,.32f,.06f},{1,.76f,.08f},{.15f,.9f,.23f},{.1f,.55f,1},{.63f,.2f,1}};
            for (int32 Index = 0; Index < int32(EHeroAttribute::Count); ++Index)
            {
                const auto Attribute = EHeroAttribute(Index);
                Row(UHeroEquipment::AttributeName(Attribute), FString::FromInt(Equipment->GetAttribute(Attribute)), Colors[Index], 16);
            }
            Row(TEXT("Level"), FString::FromInt(LastLevel), Colors[4], 15);
            Row(TEXT("Damage reduction"), FString::Printf(TEXT("%.1f%%"), 100.f * Controller->GetCombat()->GetDamageReduction()), Colors[3], 15);
            Row(TEXT("Attack damage"), Controller->GetCombat()->GetBasicDamageRange(), Gold, 15);
        }
        const EHeroStat Order[] = {
            EHeroStat::WeaponDamage, EHeroStat::CritRating, EHeroStat::CritDamage, EHeroStat::BrutalRating,
            EHeroStat::BrutalDamage, EHeroStat::AttackSpeed, EHeroStat::MovementSpeed, EHeroStat::HealthOnHit,
            EHeroStat::EnergyOnHit, EHeroStat::DodgeRating, EHeroStat::DefenseRating, EHeroStat::DeflectRating
        };
        for (int32 Index = 0; bShowStats && Index < UE_ARRAY_COUNT(Order); ++Index)
        {
            const auto Stat = Order[Index];
            FString Value = Stat == EHeroStat::WeaponDamage ? Controller->GetCombat()->GetBasicDamageRange()
                : UHeroEquipment::FormatStat(Stat, Equipment->GetTotal()[Stat]);
            if (Stat == EHeroStat::AttackSpeed) Value = UHeroEquipment::FormatStat(Stat,Controller->GetCombat()->GetAttackSpeed());
            if (Stat == EHeroStat::MovementSpeed) Value = UHeroEquipment::FormatStat(Stat,Controller->GetCombat()->GetMovementSpeed());
            if (Stat == EHeroStat::DefenseRating) Value = UHeroEquipment::FormatStat(Stat,Equipment->GetTotal()[Stat] + Controller->GetCombat()->GetDefenseBonus());
            const float UltimateBonus = bLastUltimate && Controller->GetCombat()->IsRoach() ? .15f : 0.f;
            const float CriticalChance = FMath::Min(1.f, Equipment->GetCriticalChance() + UltimateBonus
                + Controller->GetCombat()->GetRelentlessCritBonus() / 100.f);
            if (Stat == EHeroStat::CritRating)
                Value += FString::Printf(TEXT("   (%.1f%% chance)"), 100.f * CriticalChance);
            if (Stat == EHeroStat::CritDamage)
                Value = UHeroEquipment::FormatStat(Stat, Equipment->GetTotal()[Stat] + Controller->GetCombat()->GetRelentlessCritBonus());
            if (Stat == EHeroStat::BrutalRating)
                Value += FString::Printf(TEXT("   (%.1f%% of hits)"), 100.f * CriticalChance * FMath::Min(1.f, Equipment->RatingFraction(Stat) + UltimateBonus));
            Row(UHeroEquipment::StatName(Stat), Value, FLinearColor::White, 11);
        }
        const FVector2D Positions[] = {{708,148},{437,148},{437,254},{437,360},{708,254},{708,360}};
        const auto& Worn = Equipment->GetWorn();
        for (int32 i = 0; i < int32(EGearSlot::Count); ++i)
        {
            if (Worn.ContainsByPredicate([i](const FHeroGear& Item) { return int32(Item.Slot) == i; })) continue;
            const auto Point = Positions[i];
            auto Entry = SNew(SBorder).Padding(2).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(FLinearColor::Black).HAlign(HAlign_Center).VAlign(VAlign_Center)
                .ToolTipText(FText::FromString(Equipment->IsHyper() && i == int32(EGearSlot::Trinket) ? TEXT("Quiver") : UHeroEquipment::SlotName(EGearSlot(i))))
                [SNew(SImage).Image(&EmptyIcons[i]).ColorAndOpacity(FLinearColor(.28f,.28f,.28f))];
            WornButtons.Add(Entry);
            Canvas->AddSlot().Alignment(FVector2D::ZeroVector).Offset(FMargin(Point.X,Point.Y,94,62))[Entry];
        }
        for (int32 Index = 0; Canvas && Index < Worn.Num(); ++Index)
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
        const auto& Items = Equipment->GetBag();

        for (int32 Index = 0; Index < Items.Num(); ++Index)
        {
            const FHeroGear& Item = Items[Index];
            auto Entry = ItemButton(Item, [this,Index] { bInspectingWorn = false; Selected = Index; Refresh(); });
            if (bShopActive)
            {
                Entry->SetToolTipText(FText::GetEmpty());
                Entry->TransferItem = [this,Index,Revision = LastRevision](bool bDonate)
                {
                    if (!Controller.IsValid() || !Controller->IsVendorOpen() || !Equipment.IsValid()
                        || Equipment->GetBagRevision() != Revision) return;
                    if (bDonate) Controller->RequestDonation(Index);
                    else Equipment->Sell(Index);
                    Selected = INDEX_NONE;
                    Refresh();
                };
                Entry->DragItem = [this, Index, Label = Item.GetName()]
                {
                    auto Drag = MakeShared<FGearDrag>();
                    Drag->Index = Index;
                    Drag->Revision = LastRevision;
                    Drag->Label = Label;
                    return Drag;
                };
            }
            Entry->EquipItem.BindLambda([this,Index]
            {
                Equipment->Equip(Index);
                Selected = INDEX_NONE;
                Refresh();
            });
            Entry->SetOnHovered(FSimpleDelegate::CreateLambda([this,Index] { Hovered = Index; }));
            Entry->SetOnUnhovered(FSimpleDelegate::CreateLambda([this] { Hovered = INDEX_NONE; }));
            Grid->AddSlot(Index % 9, Index / 9)[Entry];
        }
        const auto& Inspection = bInspectingWorn ? Equipment->GetWorn() : Items;
        if (!Inspection.IsValidIndex(Selected)) return;
        Info->SetVisibility(EVisibility::Visible);
        const FHeroGear& Item = Inspection[Selected];
        Details->AddSlot().AutoHeight().HAlign(HAlign_Center)[Text(Item.GetName(), Item.GetColor(), 14)];
        if (Item.AttributePoints > 0)
            Details->AddSlot().AutoHeight()[Text(FString::Printf(TEXT("+%d  %s"), Item.AttributePoints,
                UHeroEquipment::AttributeName(Item.Attribute)), Gold, 11)];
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
        auto ActionButton = Button(bInspectingWorn ? TEXT("Unequip") : TEXT("Equip"), [this]
        {
            if (bInspectingWorn) Equipment->Unequip(Equipment->GetWorn()[Selected].Slot);
            else Equipment->Equip(Selected);
            Selected = INDEX_NONE;
            bInspectingWorn = false;
            Refresh();
        });
        Details->AddSlot().AutoHeight().Padding(0,7)[ActionButton];
        Details->AddSlot().AutoHeight()[Button(TEXT("Back"), [this] { Selected = INDEX_NONE; Refresh(); })];
        AddFooter(*Details, Item);
    }

    void Compare(const FHeroGear& Candidate)
    {
        Comparison->ClearChildren();
        const FHeroGear* Current = Equipment->GetWorn().FindByPredicate(
            [&](const FHeroGear& Gear) { return Gear.Slot == Candidate.Slot; });
        const FHeroStats Preview = Equipment->Preview(Candidate);
        FHeroStats EquippedValues, CandidateValues;
        if (Current)
            for (const FGearBonus& Bonus : Current->Bonuses) EquippedValues[Bonus.Stat] += Bonus.Value;
        for (const FGearBonus& Bonus : Candidate.Bonuses) CandidateValues[Bonus.Stat] += Bonus.Value;

        const auto AddCard = [&](const FHeroGear* Item, bool bEquipped)
        {
            const FLinearColor Color = Item ? Item->GetColor() : Muted;
            const auto Rows = SNew(SVerticalBox);
            Comparison->AddSlot().FillWidth(1).Padding(bEquipped ? FMargin(0,0,7,0) : FMargin(7,0,0,0))
            [
                SNew(SBorder).Padding(2).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(Color)
                [
                    SNew(SBorder).Padding(12).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                    .BorderBackgroundColor(FLinearColor(0.012f,0.02f,0.03f))
                    [Rows]
                ]
            ];
            Rows->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,0,5)
            [Text(bEquipped ? TEXT("Equipped") : TEXT("Hovered"), Gold, 13)];
            Rows->AddSlot().AutoHeight().Padding(0,0,0,6)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth()
                [SNew(SBox).WidthOverride(42).HeightOverride(42)
                    [SNew(SImage).Image(Item ? &Icons[static_cast<int32>(Item->Slot)] : nullptr)]]
                + SHorizontalBox::Slot().Padding(10,0).HAlign(HAlign_Center).VAlign(VAlign_Center)
                [Text(Item ? Item->GetName() : TEXT("Empty slot"), Color, 13)]
            ];
            if (Item && Item->AttributePoints > 0)
                Rows->AddSlot().AutoHeight()[Text(FString::Printf(TEXT("+%d  %s"), Item->AttributePoints,
                    UHeroEquipment::AttributeName(Item->Attribute)), Gold, 11)];
            if (Item && !Item->SetName.IsNone())
                Rows->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,0,6)
                [Text(FString::Printf(TEXT("%s set   %d/6"), *Item->SetName.ToString(), Equipment->GetSetCount(Item->SetName)), Gold, 11)];
            for (int32 Index = 0; Index < static_cast<int32>(EHeroStat::Count); ++Index)
            {
                const auto Stat = static_cast<EHeroStat>(Index);
                const float Value = bEquipped ? EquippedValues[Stat] : CandidateValues[Stat];
                const float Delta = Preview[Stat] - Equipment->GetTotal()[Stat];
                if (EquippedValues[Stat] == 0.f && CandidateValues[Stat] == 0.f && FMath::IsNearlyZero(Delta)) continue;
                const FString Change = bEquipped || FMath::IsNearlyZero(Delta) ? FString()
                    : (Delta > 0.f ? TEXT("+") : TEXT("")) + UHeroEquipment::FormatStat(Stat, Delta);
                Rows->AddSlot().AutoHeight().Padding(0,2)
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1)
                    [Text(UHeroEquipment::StatName(Stat), Muted, 11)]
                    + SHorizontalBox::Slot().AutoWidth()
                    [Text(Value == 0.f ? TEXT("-") : UHeroEquipment::FormatStat(Stat, Value), FLinearColor::White, 11)]
                    + SHorizontalBox::Slot().AutoWidth().Padding(10,0,0,0)
                    [SNew(SBox).WidthOverride(68).HAlign(HAlign_Right)
                        [Text(Change, Delta > 0.f ? FLinearColor(0.1f,0.9f,0.25f) : FLinearColor(1.f,0.08f,0.06f), 11)]]
                ];
            }
            if (Item) AddFooter(*Rows, *Item);
        };
        AddCard(Current, true);
        AddCard(&Candidate, false);
    }

    virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Clip,
        FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const override
    {
        const int32 Top = SCompoundWidget::OnPaint(Args, Geometry, Clip, Out, Layer, Style, bEnabled);
        if (!bShopActive || Hovered == INDEX_NONE || !Controller.IsValid() || !Controller->IsVendorOpen()
            || FSlateApplication::Get().IsDragDropping()) return Top;
        const auto& Slate = FSlateApplication::Get();
        const bool bDonate = Slate.GetModifierKeys().IsAltDown();
        if (bDonate && Equipment->GetVendorProgress().IsMax()) return Top;
        const FVector2D Position = Geometry.AbsoluteToLocal(Slate.GetCursorPos());
        auto Font = FCoreStyle::GetDefaultFontStyle("Bold", 22);
        Font.OutlineSettings.OutlineSize = 2;
        Font.OutlineSettings.OutlineColor = FLinearColor::Black;
        FSlateDrawElement::MakeText(Out, Top + 1, Geometry.ToPaintGeometry(FVector2f(32,32),
            FSlateLayoutTransform(FVector2f(Position))), FString(bDonate ? TEXT("D") : TEXT("$")), Font,
            ESlateDrawEffect::None, bDonate ? FLinearColor(.12f,.75f,1.f) : Gold);
        return Top + 1;
    }

    virtual void Tick(const FGeometry& Geometry, double Time, float DeltaTime) override
    {
        SCompoundWidget::Tick(Geometry, Time, DeltaTime);
        if (!Equipment.IsValid()) return;
        if (LastLevel != Equipment->HeroLevel || LastRevision != Equipment->GetBagRevision() || bShopActive != Controller->IsVendorOpen())
        {
            Selected = INDEX_NONE;
            Refresh();
        }
        if (bShowStats && (bLastRelentless != (Controller->GetCombat()->GetRelentlessRemaining() > 0.f)
            || bLastUltimate != Controller->GetCombat()->IsUltimateActive())) Refresh();
        const auto& Items = Equipment->GetBag();
        const bool bCompare = Items.IsValidIndex(Hovered) && FSlateApplication::Get().GetModifierKeys().IsAltDown();
        if (bCompare && (Comparison->GetVisibility() == EVisibility::Collapsed || LastCompared != Hovered))
        {
            Compare(Items[Hovered]);
            LastCompared = Hovered;
        }
        Comparison->SetVisibility(bCompare ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
    }
    int32 LastCompared = INDEX_NONE;
};

TSharedRef<SWidget> CreateCharacterSheet(APortalPlayerController* Controller)
{
    return SNew(SCharacterSheet).Controller(Controller);
}
