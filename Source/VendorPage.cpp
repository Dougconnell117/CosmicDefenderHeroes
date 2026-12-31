#include "GearDrag.h"
#include "HeroCombat.h"
#include "LevelPortal.h"
#include "Engine/Texture2D.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SToolTip.h"

class SDonationBox final : public SBorder
{
public:
    TFunction<FReply(const FDragDropEvent&)> Donate;
    virtual FReply OnDrop(const FGeometry&, const FDragDropEvent& Event) override
    {
        return Donate(Event);
    }
};

class SVendorPage final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SVendorPage) {}
        SLATE_ARGUMENT(APortalPlayerController*, Controller)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args)
    {
        Controller = Args._Controller;
        Equipment = Controller->GetCombat()->GetEquipment();
        for (int32 Index = 0; Index < int32(EGearSlot::Count); ++Index)
        {
            Icons[Index].SetResourceObject(Equipment->GetIcon(EGearSlot(Index)));
            Icons[Index].DrawAs = ESlateBrushDrawType::Image;
        }
        SetVisibility(EVisibility::SelfHitTestInvisible);
        ChildSlot.HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(12)
        [
            SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
            [
                SNew(SBox).WidthOverride(390).HeightOverride(650)
                [
                    SNew(SBorder).Padding(12).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                    .BorderBackgroundColor(FLinearColor(.014f,.022f,.035f))
                    .OnMouseButtonDown_Lambda([](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); })
                    [
                        SNew(SVerticalBox)
                        + SVerticalBox::Slot().AutoHeight()
                        [
                            SNew(SHorizontalBox)
                            + SHorizontalBox::Slot().FillWidth(1)[Label(TEXT("GEAR VENDOR"), Gold, 18)]
                            + SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Close"), [this] { Controller->CloseVendor(); })]
                        ]
                        + SVerticalBox::Slot().AutoHeight().Padding(0,10)
                        [
                            SNew(SHorizontalBox)
                            + SHorizontalBox::Slot().FillWidth(1)
                            [
                                SNew(SVerticalBox)
                                + SVerticalBox::Slot().AutoHeight()[SAssignNew(Balance,STextBlock).ColorAndOpacity(Gold)]
                                + SVerticalBox::Slot().AutoHeight().Padding(0,6)[SAssignNew(Reputation,STextBlock)]
                                + SVerticalBox::Slot().AutoHeight().Padding(0,0,12,0)
                                [SAssignNew(ProgressBar,SProgressBar).FillColorAndOpacity(FLinearColor(.12f,.8f,.32f))]
                            ]
                            + SHorizontalBox::Slot().AutoWidth()
                            [
                                SAssignNew(Donation,SDonationBox).Padding(10).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                                .BorderBackgroundColor(FLinearColor(.035f,.16f,.26f))
                                [Label(TEXT("Donate"), FLinearColor::White, 11)]
                            ]
                        ]
                        + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,8)
                        [
                            SNew(SHorizontalBox)
                            + SHorizontalBox::Slot().Padding(2)[Button(TEXT("Store"), [this] { SwitchTab(false); })]
                            + SHorizontalBox::Slot().Padding(2)[Button(TEXT("Buyback"), [this] { SwitchTab(true); })]
                        ]
                        + SVerticalBox::Slot().AutoHeight().Padding(0,4)[SAssignNew(Status,STextBlock).ColorAndOpacity(Gold)]
                        + SVerticalBox::Slot().FillHeight(1)[SAssignNew(List,SScrollBox)]
                    ]
                ]
            ]
        ];
        Donation->Donate = [this](const FDragDropEvent& Event) { return Transfer(Event,true); };
        Refresh();
    }

    virtual FReply OnDrop(const FGeometry& Geometry, const FDragDropEvent& Event) override
    {
        if (!ChildSlot.GetWidget()->GetCachedGeometry().IsUnderLocation(Event.GetScreenSpacePosition()))
            return FReply::Unhandled();
        return Transfer(Event,false);
    }

    virtual void Tick(const FGeometry& Geometry, double Time, float Delta) override
    {
        SCompoundWidget::Tick(Geometry, Time, Delta);
        if (Equipment.IsValid() && Revision != Equipment->GetBagRevision()) Refresh();
    }

private:
    TWeakObjectPtr<APortalPlayerController> Controller;
    TWeakObjectPtr<UHeroEquipment> Equipment;
    TSharedPtr<SScrollBox> List;
    TSharedPtr<SDonationBox> Donation;
    TSharedPtr<STextBlock> Balance, Reputation, Status;
    TSharedPtr<SProgressBar> ProgressBar;
    FSlateBrush Icons[int32(EGearSlot::Count)];
    const FLinearColor Gold{1.f,.54f,.13f};
    bool bBuyback = false;
    int32 Revision = -1;

    static TSharedRef<STextBlock> Label(const FString& Text, FLinearColor Color, int32 Size)
    {
        return SNew(STextBlock).Text(FText::FromString(Text)).ColorAndOpacity(Color)
            .Font(FCoreStyle::GetDefaultFontStyle("Bold",Size));
    }

    static TSharedRef<SButton> Button(const TCHAR* Name, TFunction<void()> Action)
    {
        return SNew(SButton).IsFocusable(false).HAlign(HAlign_Center).ContentPadding(8)
            .OnClicked_Lambda([Action] { Action(); return FReply::Handled(); })
            [Label(Name,FLinearColor::White,12)];
    }

    FReply Transfer(const FDragDropEvent& Event, bool bDonate)
    {
        auto Drag = Event.GetOperationAs<FGearDrag>();
        if (!Drag || !Controller.IsValid() || !Controller->IsVendorOpen() || !Equipment.IsValid()
            || Drag->Revision != Equipment->GetBagRevision()) return FReply::Unhandled();
        if (bDonate) Controller->RequestDonation(Drag->Index);
        else Equipment->Sell(Drag->Index);
        Refresh();
        return FReply::Handled();
    }

    void SwitchTab(bool bHistory)
    {
        bBuyback = bHistory;
        Refresh();
        List->ScrollToStart();
    }

    TSharedRef<SToolTip> Tooltip(const FHeroGear& Item)
    {
        auto Rows = SNew(SVerticalBox);
        Rows->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,0,12)[Label(Item.GetName(),Item.GetColor(),16)];
        if (Item.AttributePoints > 0)
            Rows->AddSlot().AutoHeight()[Label(FString::Printf(TEXT("+%d  %s"), Item.AttributePoints,
                UHeroEquipment::AttributeName(Item.Attribute)), Gold, 11)];
        for (const auto& Bonus : Item.Bonuses)
            Rows->AddSlot().AutoHeight().Padding(0,3)
            [Label(FString::Printf(TEXT("+%s  %s"), *UHeroEquipment::FormatStat(Bonus.Stat,Bonus.Value),
                UHeroEquipment::StatName(Bonus.Stat)),FLinearColor::White,11)];
        if (!Item.SetName.IsNone())
            Rows->AddSlot().AutoHeight().Padding(0,8)[Label(FString::Printf(TEXT("%s  %d/6"),
                *Item.SetName.ToString(),Equipment->GetSetCount(Item.SetName)),Gold,11)];
        Rows->AddSlot().AutoHeight().Padding(0,8)[Label(Item.BindingText(),FLinearColor::White,10)];
        Rows->AddSlot().AutoHeight()
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(1)[Label(FString::Printf(TEXT("Item level %d"),Item.ItemLevel),FLinearColor::White,11)]
            + SHorizontalBox::Slot().AutoWidth()[Label(FString::Printf(TEXT("Sell price %d Blings"),Item.BlingValue),Gold,11)]
        ];
        return SNew(SToolTip)[SNew(SBox).WidthOverride(330)[SNew(SBorder).Padding(16)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.01f,.02f,.04f))[Rows]]];
    }

    void Refresh()
    {
        Revision = Equipment->GetBagRevision();
        Balance->SetText(FText::FromString(FString::Printf(TEXT("%d Blings"),Equipment->GetBlings())));
        const FVendorProgress Progress = Equipment->GetVendorProgress();
        Reputation->SetText(FText::FromString(Progress.IsMax() ? TEXT("Reputation  Lv. 20  MAX") :
            FString::Printf(TEXT("Reputation  Lv. %d    %d / %d XP"),Progress.Level,Progress.XP,Progress.Required)));
        ProgressBar->SetPercent(Progress.IsMax() ? 1.f : float(Progress.XP) / Progress.Required);
        Donation->SetContent(Label(Progress.IsMax() ? TEXT("Max level") : TEXT("Donate"), FLinearColor::White, 11));
        const auto& Items = bBuyback ? Equipment->GetBuyback() : Equipment->GetStock();
        Status->SetText(FText::FromString(bBuyback ? TEXT("Buyback") : TEXT("Store")));
        List->ClearChildren();
        TArray<int32> Order;
        for (int32 Index = 0; Index < Items.Num(); ++Index) Order.Add(Index);
        const auto Group = [&](int32 Index)
        {
            return Items[Index].SetName.IsNone() ? int32(Items[Index].Quality) : int32(EGearQuality::Count);
        };
        if (!bBuyback) Order.StableSort([&](int32 A, int32 B) { return Group(A) > Group(B); });
        int32 Previous = INDEX_NONE;
        for (int32 Index : Order)
        {
            const auto& Item = Items[Index];
            if (!bBuyback && Previous != Group(Index))
            {
                Previous = Group(Index);
                List->AddSlot().Padding(0,4,0,2)
                [SNew(SBox).HeightOverride(2)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                    .BorderBackgroundColor(Item.GetColor())]];
            }
            const int32 Price = bBuyback ? Item.BlingValue : Item.StorePrice();
            List->AddSlot().Padding(0,1)
            [
                SNew(SButton).IsFocusable(false).ContentPadding(5).ToolTip(Tooltip(Item))
                .OnClicked_Lambda([this,Index]
                {
                    if (!Controller.IsValid() || !Controller->IsVendorOpen()) return FReply::Handled();
                    if (Equipment->Purchase(Index,bBuyback)) Refresh();
                    else Status->SetText(FText::FromString(TEXT("Not enough Blings")));
                    return FReply::Handled();
                })
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(36).HeightOverride(36)
                        [SNew(SImage).Image(&Icons[int32(Item.Slot)])]]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(8,0).VAlign(VAlign_Center)
                    [Label(Item.SetName.IsNone() ? UHeroEquipment::SlotName(Item.Slot) : *Item.GetName(),Item.GetColor(),11)]
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                    [Label(FString::Printf(TEXT("%d Blings"),Price),Gold,11)]
                ]
            ];
        }
    }
};

TSharedRef<SWidget> CreateVendorPage(APortalPlayerController* Controller)
{
    return SNew(SVendorPage).Controller(Controller);
}
