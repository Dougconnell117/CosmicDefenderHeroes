#include "HeroCombat.h"
#include "LevelPortal.h"
#include "Engine/Texture2D.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"

namespace
{
    struct FPowerNode
    {
        const TCHAR* Name;
        EHeroAbility Ability;
        int32 Level;
        int32 Column;
        int32 Row;
        const TCHAR* Description;
    };

    constexpr FPowerNode Nodes[] = {
        {TEXT("Basic Punch"), EHeroAbility::Basic, 1, 0, 0, TEXT("10-20 damage   |   Generates 22 energy")},
        {TEXT("Power Punch"), EHeroAbility::PowerPunch, 1, 0, 1, TEXT("15-30 damage   |   30 energy   |   Shockwave cleave")},
        {TEXT("Dash"), EHeroAbility::Dash, 1, 0, 2, TEXT("3 charges   |   3 seconds per charge")},
        {TEXT("Shield"), EHeroAbility::Shield, 2, 1, 0, TEXT("30% max health   |   5 seconds   |   12 second cooldown")},
        {TEXT("Scurry Storm"), EHeroAbility::Empty, 4, 0, 3, TEXT("30-40 damage   |   50 energy   |   12 second cooldown")},
        {TEXT("Frenzied Assault"), EHeroAbility::Empty, 6, 0, 4, TEXT("4 hits per second   |   Hold for 60 energy per second")},
        {TEXT("Scurry Run"), EHeroAbility::Empty, 10, 0, 5, TEXT("Hold E to charge and run")},
        {TEXT("Dash Punch"), EHeroAbility::DashPunch, UHeroCombat::DashPunchLevel, 0, 6, TEXT("Hold 1.5s   |   10-45 damage   |   12.5m   |   150 energy   |   10s cooldown")},
        {TEXT("Energy Recovery"), EHeroAbility::EnergyRecovery, UHeroCombat::RecoveryLevel, 1, 1, TEXT("Restore 150 energy instantly   |   12 second cooldown")},
        {TEXT("Signature"), EHeroAbility::Empty, 30, 1, 2, TEXT("Signature power")},
        {TEXT("Talent"), EHeroAbility::Empty, 34, 2, 0, TEXT("Talent")},
        {TEXT("Talent"), EHeroAbility::Empty, 38, 2, 1, TEXT("Talent")},
        {TEXT("Talent"), EHeroAbility::Empty, 42, 2, 2, TEXT("Talent")},
        {TEXT("Talent"), EHeroAbility::Empty, 46, 2, 3, TEXT("Talent")},
        {TEXT("Talent"), EHeroAbility::Empty, 52, 2, 4, TEXT("Talent")},
        {TEXT("Talent"), EHeroAbility::Empty, 56, 2, 5, TEXT("Talent")},
        {TEXT("Ultimate"), EHeroAbility::Empty, 60, 2, 6, TEXT("Ultimate power")}
    };
}

class SPowersPage final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SPowersPage) {}
        SLATE_ARGUMENT(APortalPlayerController*, Controller)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args)
    {
        Controller = Args._Controller;
        for (const auto& Node : Nodes)
        {
            if (Node.Ability == EHeroAbility::Empty) continue;
            FHeroSlot Slot;
            Slot.Ability = Node.Ability;
            auto& Icon = Icons.Add(Node.Ability);
            Icon.SetResourceObject(Controller->GetCombat()->GetSlotIcon(Slot));
            Icon.DrawAs = ESlateBrushDrawType::Image;
        }
    }

    FVector2D ComputeDesiredSize(float) const override { return FVector2D(840, 480); }

    FSlateRect Panel(const FGeometry& Geometry) const
    {
        const FVector2D Size = Geometry.GetLocalSize();
        const float Scale = FMath::Min3(1.0, Size.X / 860., Size.Y / 650.);
        const float Left = (Size.X - 840 * Scale) / 2;
        const float Top = (Size.Y - 650 * Scale) / 2;
        return FSlateRect(Left, Top, Left + 840 * Scale, Top + 480 * Scale);
    }

    FSlateRect NodeRect(const FGeometry& Geometry, const FPowerNode& Node) const
    {
        const auto Bounds = Panel(Geometry);
        const float Scale = Bounds.GetSize().X / 840;
        const float X = Bounds.Left + (16 + Node.Column * 274) * Scale;
        const float Y = Bounds.Top + (82 + Node.Row * 48) * Scale;
        return FSlateRect(X, Y, X + 260 * Scale, Y + 44 * Scale);
    }

    int32 SlotAt(const FGeometry& Geometry, FVector2D Position) const
    {
        const FVector2D Size = Geometry.GetLocalSize();
        const double Scale = FMath::Min(1.25, Size.X / 800.);
        const FVector2D Local = (Position - FVector2D(Size.X / 2, Size.Y)) / Scale;
        if (Local.Y < -100 || Local.Y > -40 || Local.X < -220 || Local.X >= 244) return INDEX_NONE;
        return FMath::FloorToInt((Local.X + 220) / 58);
    }

    FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
    {
        if (!Controller.IsValid() || Event.GetEffectingButton() != EKeys::LeftMouseButton) return FReply::Handled();
        auto* Combat = Controller->GetCombat();
        if (!Combat->CanEditPowers()) return FReply::Handled();
        Cursor = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition());
        SourceSlot = SlotAt(Geometry, Cursor);
        if (Combat->GetSlots().IsValidIndex(SourceSlot)) Drag = Combat->GetSlots()[SourceSlot].Ability;
        for (const auto& Node : Nodes)
            if (NodeRect(Geometry, Node).ContainsPoint(Cursor) && (Combat->GetLevel() >= Node.Level ||
                (Node.Ability == EHeroAbility::DashPunch && Combat->HasDashPunch()) ||
                (Node.Ability == EHeroAbility::EnergyRecovery && Combat->HasRecovery())))
                Drag = Node.Ability;
        if (Drag == EHeroAbility::Empty) return FReply::Handled();
        Start = Cursor;
        return FReply::Handled().CaptureMouse(AsShared());
    }

    FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override
    {
        Cursor = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition());
        return FReply::Handled();
    }

    FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override
    {
        if (Event.GetEffectingButton() != EKeys::LeftMouseButton || !HasMouseCapture()) return FReply::Handled();
        Cursor = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition());
        const int32 Destination = SlotAt(Geometry, Cursor);
        if (Controller.IsValid() && FVector2D::Distance(Start, Cursor) > 6 &&
            (Destination != INDEX_NONE || SourceSlot != INDEX_NONE))
            Controller->GetCombat()->AssignPower(Drag, Destination);
        Drag = EHeroAbility::Empty;
        return FReply::Handled().ReleaseMouseCapture();
    }

    void OnMouseCaptureLost(const FCaptureLostEvent&) override { Drag = EHeroAbility::Empty; }

    int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
        FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
    {
        if (!Controller.IsValid()) return Layer;
        const auto* Combat = Controller->GetCombat();
        const auto Bounds = Panel(Geometry);
        const float Scale = Bounds.GetSize().X / 840;
        const auto Rect = [&](float X, float Y, float W, float H)
        {
            return Geometry.ToPaintGeometry(FVector2f(W * Scale, H * Scale),
                FSlateLayoutTransform(FVector2f(Bounds.Left + X * Scale, Bounds.Top + Y * Scale)));
        };
        const auto Label = [&](float X, float Y, const FString& Text, FLinearColor Color, int32 Size)
        {
            FSlateDrawElement::MakeText(Out, Layer + 2, Rect(X,Y,260,30), Text,
                FCoreStyle::GetDefaultFontStyle("Bold", FMath::Max(8, FMath::RoundToInt(Size * Scale))),
                ESlateDrawEffect::None, Color);
        };
        const auto Box = [&](float X, float Y, float W, float H, FLinearColor Color)
        {
            FSlateDrawElement::MakeBox(Out, Layer + 1, Rect(X,Y,W,H), FCoreStyle::Get().GetBrush("WhiteBrush"),
                ESlateDrawEffect::None, Color);
        };
        const FLinearColor Gold(1,.44f,.08f), Blue(.15f,.65f,1), Gray(.45f,.53f,.62f);
        Box(0,0,840,480,FLinearColor(.012f,.019f,.03f,.97f));
        Label(16,10,FString::Printf(TEXT("ROACH    /    POWERS     LV. %d"), Combat->GetLevel()),Gold,16);
        Label(710,12,TEXT("P    CLOSE"),Gray,12);
        Label(16,49,TEXT("SCURRY"),Blue,14);
        Label(290,49,TEXT("CARAPACE"),Gold,14);
        Label(564,49,TEXT("TALENTS & TRAITS"),Blue,14);
        FString Hint = TEXT("Drag a power to the action bar. Drag a slot away to clear it.");
        for (const auto& Node : Nodes)
        {
            const float X = 16 + Node.Column * 274;
            const float Y = 82 + Node.Row * 48;
            const bool bPreview = Combat->IsCombatPreview() &&
                (Node.Ability == EHeroAbility::DashPunch || Node.Ability == EHeroAbility::EnergyRecovery);
            const bool bReady = Node.Ability != EHeroAbility::Empty && (Combat->GetLevel() >= Node.Level || bPreview);
            const bool bHover = NodeRect(Geometry, Node).ContainsPoint(Cursor);
            if (bHover) Hint = Node.Description;
            Box(X,Y,260,44,bHover ? FLinearColor(.09f,.17f,.23f) : FLinearColor(.032f,.055f,.08f));
            if (const auto* Icon = Icons.Find(Node.Ability))
                FSlateDrawElement::MakeBox(Out, Layer + 2, Rect(X+4,Y+4,36,36), Icon,
                    ESlateDrawEffect::None, bReady ? FLinearColor::White : Gray);
            Label(X+48,Y+4,Node.Name,bReady ? FLinearColor::White : Gray,12);
            FString Status = bPreview ? TEXT("Preview") : FString::Printf(TEXT("Level %d"), Node.Level);
            if (Node.Ability == EHeroAbility::Empty) Status += TEXT("   /   Planned");
            else if (bReady)
                for (const auto& Slot : Combat->GetSlots())
                    if (Slot.Ability == Node.Ability) Status += TEXT("   /   ") + Slot.Key.GetDisplayName().ToString();
            Label(X+48,Y+23,Status,bReady ? Gold : Gray,10);
        }
        Label(290,245,TEXT("Other unlock levels"),Gray,12);
        Label(290,270,TEXT("14   16   18   20   22   24   26   28"),Gray,10);
        Label(16,439,Combat->CanEditPowers() ? Hint : TEXT("Loadout locked during combat"),Gold,12);
        if (const auto* Icon = Icons.Find(Drag))
            FSlateDrawElement::MakeBox(Out, Layer + 3, Geometry.ToPaintGeometry(FVector2f(40,40),
                FSlateLayoutTransform(FVector2f(Cursor - FVector2D(20,20)))), Icon);
        return Layer + 3;
    }

private:
    TWeakObjectPtr<APortalPlayerController> Controller;
    TMap<EHeroAbility,FSlateBrush> Icons;
    FVector2D Cursor = FVector2D::ZeroVector;
    FVector2D Start = FVector2D::ZeroVector;
    EHeroAbility Drag = EHeroAbility::Empty;
    int32 SourceSlot = INDEX_NONE;
};

TSharedRef<SWidget> CreatePowers(APortalPlayerController* Controller)
{
    return SNew(SPowersPage).Controller(Controller);
}
