#include "HeroEquipment.h"
#include "HeroCombat.h"
#include "LevelPortal.h"
#include "GearDrag.h"
#include "Engine/Texture2D.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
    class FBankDrag final : public FDragDropOperation
    {
    public:
        DRAG_DROP_OPERATOR_TYPE(FBankDrag, FDragDropOperation)
        int32 Index = INDEX_NONE;
        int32 Revision = 0;
        bool bFromBag = false;
        FString Name;
        void Start() { Construct(); }
        TSharedPtr<SWidget> GetDefaultDecorator() const override
        {
            return SNew(STextBlock).Text(FText::FromString(Name));
        }
    };

    class SBankItem final : public SButton
    {
    public:
        TSharedPtr<FBankDrag> Item;
        FSimpleDelegate Transfer;
        FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
        {
            if (Event.GetEffectingButton() == EKeys::LeftMouseButton)
                return FReply::Handled().DetectDrag(AsShared(), EKeys::LeftMouseButton);
            return SButton::OnMouseButtonDown(Geometry, Event);
        }
        FReply OnMouseButtonDoubleClick(const FGeometry&, const FPointerEvent& Event) override
        {
            if (Event.GetEffectingButton() == EKeys::LeftMouseButton) Transfer.ExecuteIfBound();
            return FReply::Handled();
        }
        FReply OnDragDetected(const FGeometry&, const FPointerEvent&) override
        {
            Item->Start();
            return FReply::Handled().BeginDragDrop(Item.ToSharedRef());
        }
    };

    class SBankGrid final : public SBorder
    {
    public:
        bool bBag = false;
        TFunction<void(const FBankDrag&)> Transfer;
        FReply OnDrop(const FGeometry&, const FDragDropEvent& Event) override
        {
            const auto Drag = Event.GetOperationAs<FBankDrag>();
            if (!Drag || Drag->bFromBag == bBag) return FReply::Unhandled();
            Transfer(*Drag);
            return FReply::Handled();
        }
    };

    class SBankPage final : public SCompoundWidget
    {
    public:
        SLATE_BEGIN_ARGS(SBankPage) {}
        SLATE_END_ARGS()

        void Construct(const FArguments&, APortalPlayerController* Owner)
        {
            Controller = Owner;
            Gear = Owner->GetCombat()->GetEquipment();
            for (int32 Index = 0; Index < int32(EGearSlot::Count); ++Index)
            {
                auto& Brush = Icons.AddDefaulted_GetRef();
                Brush.SetResourceObject(Gear->GetIcon(EGearSlot(Index)));
                Brush.DrawAs = ESlateBrushDrawType::Image;
                Brush.ImageSize = FVector2D(44, 44);
            }
            ChildSlot.HAlign(HAlign_Center).VAlign(VAlign_Center)
            [
                SNew(SBox).WidthOverride(790).HeightOverride(510)
                [
                    SNew(SBorder).Padding(14).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                    .BorderBackgroundColor(FLinearColor(.015f,.025f,.04f,.98f))
                    [
                        SNew(SVerticalBox)
                        + SVerticalBox::Slot().AutoHeight()
                        [
                            SNew(SHorizontalBox)
                            + SHorizontalBox::Slot().FillWidth(1)
                            [SNew(STextBlock).Text(FText::FromString(TEXT("BANK"))).ColorAndOpacity(FLinearColor(1,.6f,.12f))]
                            + SHorizontalBox::Slot().AutoWidth()
                            [SNew(SButton).Text(FText::FromString(TEXT("Close"))).OnClicked_Lambda([this]
                            {
                                if (Controller.IsValid()) Controller->CloseBank();
                                return FReply::Handled();
                            })]
                        ]
                        + SVerticalBox::Slot().AutoHeight().Padding(0,8)
                        [
                            SNew(SHorizontalBox)
                            + SHorizontalBox::Slot().FillWidth(1)
                            [SAssignNew(Tabs,SScrollBox).Orientation(Orient_Horizontal)]
                            + SHorizontalBox::Slot().AutoWidth()
                            [SNew(SButton).Text(FText::FromString(TEXT("+ New tab"))).OnClicked_Lambda([this]
                            {
                                const int32 NewTab = Gear->AddStorageTab();
                                if (NewTab != INDEX_NONE) Select(NewTab);
                                Tabs->ScrollToEnd();
                                return FReply::Handled();
                            })]
                        ]
                        + SVerticalBox::Slot().AutoHeight()
                        [
                            SNew(SHorizontalBox)
                            + SHorizontalBox::Slot().FillWidth(1)
                            [SNew(STextBlock).Text(FText::FromString(TEXT("Backpack")))]
                            + SHorizontalBox::Slot().FillWidth(1)
                            [SAssignNew(Name,SEditableTextBox).HintText(FText::FromString(TEXT("Tab name")))]
                            + SHorizontalBox::Slot().AutoWidth()
                            [SNew(SButton).Text(FText::FromString(TEXT("Rename"))).OnClicked_Lambda([this]
                            {
                                Gear->RenameStorageTab(Active,Name->GetText().ToString());
                                Select(Active);
                                return FReply::Handled();
                            })]
                        ]
                        + SVerticalBox::Slot().FillHeight(1).Padding(0,8)
                        [
                            SNew(SHorizontalBox)
                            + SHorizontalBox::Slot().FillWidth(1).Padding(0,0,6,0)[MakePane(true)]
                            + SHorizontalBox::Slot().FillWidth(1).Padding(6,0,0,0)[MakePane(false)]
                        ]
                        + SVerticalBox::Slot().AutoHeight()[SAssignNew(Status,STextBlock)]
                    ]
                ]
            ];
            Select(0);
        }

        void Tick(const FGeometry&, const double, const float) override
        {
            if (Gear.IsValid() && Revision != Gear->GetBagRevision()) Refresh();
        }

    private:
        TSharedRef<SWidget> MakePane(bool bBag)
        {
            auto Pane = SNew(SBankGrid).Padding(4).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(FLinearColor(.04f,.07f,.1f))
                [SNew(SScrollBox)+ SScrollBox::Slot()[SAssignNew(Grids[bBag],SUniformGridPanel).SlotPadding(2)]];
            Pane->bBag = bBag;
            Pane->Transfer = [this](const FBankDrag& Drag) { Move(Drag); };
            return Pane;
        }

        void Select(int32 Index)
        {
            Active = Index;
            Name->SetText(FText::FromString(Gear->GetStorage()[Active].Name));
            Tabs->ClearChildren();
            for (int32 i = 0; i < Gear->GetStorage().Num(); ++i)
            {
                Tabs->AddSlot().Padding(2)
                [SNew(SButton).Text(FText::FromString(Gear->GetStorage()[i].Name))
                    .ButtonColorAndOpacity(i == Active ? FLinearColor(.15f,.65f,1.f) : FLinearColor::White)
                    .OnClicked_Lambda([this,i] { Select(i); return FReply::Handled(); })];
            }
            Refresh();
        }

        void Move(const FBankDrag& Drag)
        {
            if (!Gear.IsValid() || Drag.Revision != Gear->GetBagRevision()) return;
            if (!Gear->TransferStorage(Active, Drag.Index, Drag.bFromBag))
                Status->SetText(FText::FromString(TEXT("This tab is full. Select another tab or create one.")));
            else Refresh();
        }

        void Refresh()
        {
            Revision = Gear->GetBagRevision();
            if (!Gear->GetStorage().IsValidIndex(Active)) { Select(0); return; }
            const auto& Stored = Gear->GetStorage()[Active].Items;
            Status->SetText(FText::FromString(FString::Printf(TEXT("%d / 30 stored     •     Drag or double-click to transfer"), Stored.Num())));
            for (bool bBag : {false, true})
            {
                auto& Grid = Grids[bBag];
                Grid->ClearChildren();
                const auto& Items = bBag ? Gear->GetBag() : Stored;
                for (int32 i = 0; i < FMath::Max(FStorageTab::Capacity,Items.Num()); ++i)
                {
                    auto Cell = SNew(SBox).WidthOverride(54).HeightOverride(54);
                    Grid->AddSlot(i % 6, i / 6)[Cell];
                    if (!Items.IsValidIndex(i))
                    {
                        Cell->SetContent(SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                            .BorderBackgroundColor(FLinearColor(.015f,.025f,.035f)));
                        continue;
                    }
                    const auto& Item = Items[i];
                    FString Tip = FString::Printf(TEXT("%s  •  Lv. %d\n%s"), *Item.GetName(), Item.ItemLevel, *Item.BindingText());
                    for (const auto& Bonus : Item.Bonuses)
                        Tip += FString::Printf(TEXT("\n%s  %s"), Gear->StatName(Bonus.Stat), *Gear->FormatStat(Bonus.Stat,Bonus.Value));
                    auto Button = SNew(SBankItem).ContentPadding(3).IsFocusable(false)
                        .ToolTipText(FText::FromString(Tip)).ButtonColorAndOpacity(Item.GetColor())
                        [SNew(SImage).Image(&Icons[int32(Item.Slot)])];
                    Button->Item = MakeShared<FBankDrag>();
                    Button->Item->Index = i;
                    Button->Item->Revision = Revision;
                    Button->Item->bFromBag = bBag;
                    Button->Item->Name = Item.GetName();
                    Button->Transfer.BindLambda([this, Drag = Button->Item] { Move(*Drag); });
                    Cell->SetContent(Button);
                }
            }
        }

        TWeakObjectPtr<APortalPlayerController> Controller;
        TWeakObjectPtr<UHeroEquipment> Gear;
        TArray<FSlateBrush> Icons;
        TSharedPtr<SUniformGridPanel> Grids[2];
        TSharedPtr<SScrollBox> Tabs;
        TSharedPtr<SEditableTextBox> Name;
        TSharedPtr<STextBlock> Status;
        int32 Active = 0;
        int32 Revision = -1;
    };
}

TSharedRef<SWidget> CreateBankPage(APortalPlayerController* Controller)
{
    return SNew(SBankPage, Controller);
}
