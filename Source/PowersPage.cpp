#include "HeroCombat.h"
#include "HeroEquipment.h"
#include "LevelPortal.h"
#include "Engine/Texture2D.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"

namespace
{
    using P = EHeroAbility;
    using T = ERoachTalent;
    struct FNode
    {
        P Ability;
        int32 X, Y;
        const TCHAR* Mark;
    };
    constexpr FNode Nodes[] = {
        {P::Basic,24,90,TEXT("BP")}, {P::PowerPunch,188,90,TEXT("PP")},
        {P::Dash,106,150,TEXT("D")}, {P::Pursuit,24,210,TEXT("PU")},
        {P::Frenzy,188,210,TEXT("FA")}, {P::DashPunch,106,270,TEXT("DP")},
        {P::Rebound,24,330,TEXT("RB")}, {P::Relentless,106,390,TEXT("RL")},
        {P::Storm,188,390,TEXT("SS")},
        {P::Shield,306,90,TEXT("SH")}, {P::EnergyRecovery,470,90,TEXT("ER")},
        {P::Heavy,388,150,TEXT("HP")}, {P::Challenge,306,210,TEXT("CH")},
        {P::Slam,470,270,TEXT("SL")}, {P::Payback,388,330,TEXT("PB")},
        {P::Run,24,465,TEXT("E")}, {P::Ultimate,306,465,TEXT("U")}
    };
    constexpr P TalentPowers[] = {
        P::DashPunch,P::Shield,P::PowerPunch, P::Pursuit,P::EnergyRecovery,P::Shield,
        P::Pursuit,P::Slam,P::DashPunch, P::Storm,P::Heavy,P::PowerPunch,
        P::Storm,P::Storm,P::Storm
    };
    constexpr P HyperLinks[] = {P::PowerPunch,P::DashPunch,P::Pursuit,P::Shield,P::Frenzy,P::Heavy,P::Relentless,P::Challenge,P::Rebound,P::Heavy,P::Payback,P::Slam,P::Storm,P::Storm,P::Storm};
    constexpr P RoseLinks[] = {P::Basic,P::Shield,P::Storm,P::Rebound,P::Pursuit,P::Empty,P::Relentless,P::Heavy,P::Challenge,P::EnergyRecovery,P::Shield,P::Payback,P::Storm,P::Storm,P::Storm};

    FNode HeroNode(FNode Node, const UHeroCombat& Combat)
    {
        if (Combat.IsRoach()) return Node;
        const P Ability = Node.Ability;
        if (Combat.IsHyper())
        {
            if (Ability == P::Shield) Node = {Ability,24,210,TEXT("PS")};
            if (Ability == P::EnergyRecovery) Node = {Ability,188,210,TEXT("PA")};
            if (Ability == P::Heavy) Node = {Ability,106,270,TEXT("RC")};
            if (Ability == P::Pursuit) Node = {Ability,306,90,TEXT("SL")};
            if (Ability == P::Frenzy) Node = {Ability,470,90,TEXT("NR")};
            if (Ability == P::DashPunch) Node = {Ability,388,150,TEXT("OC")};
            if (Ability == P::Relentless) Node.Mark = TEXT("DE");
            if (Ability == P::Rebound) Node.Mark = TEXT("AR");
            if (Ability == P::Challenge) Node.Mark = TEXT("AI");
            if (Ability == P::Slam) Node.Mark = TEXT("SS");
            if (Ability == P::Payback) Node.Mark = TEXT("RL");
            if (Ability == P::Storm) Node.Mark = TEXT("AS");
        }
        else
        {
            if (Ability == P::PowerPunch) Node = {Ability,306,90,TEXT("SF")};
            if (Ability == P::Shield) Node = {Ability,470,90,TEXT("HI")};
            if (Ability == P::Pursuit) Node = {Ability,388,150,TEXT("FU")};
            if (Ability == P::Frenzy) Node = {Ability,188,90,TEXT("TN")};
            if (Ability == P::DashPunch) Node = {Ability,24,210,TEXT("GW")};
            if (Ability == P::EnergyRecovery) Node = {Ability,188,210,TEXT("IL")};
            if (Ability == P::Heavy) Node = {Ability,306,210,TEXT("MD")};
            if (Ability == P::Challenge) Node = {Ability,470,210,TEXT("SG")};
            if (Ability == P::Slam) Node = {Ability,388,270,TEXT("IG")};
            if (Ability == P::Rebound) Node.Mark = TEXT("RB");
            if (Ability == P::Relentless) Node.Mark = TEXT("EH");
            if (Ability == P::Payback) Node.Mark = TEXT("CF");
            if (Ability == P::Storm) Node.Mark = TEXT("VA");
            if (Ability == P::Basic) Node.Mark = TEXT("CB");
        }
        return Node;
    }

    constexpr int32 Width = 850;
    constexpr int32 Height = 526;
    const FLinearColor Gold(1,.48f,.08f), Blue(.15f,.65f,1), Gray(.45f,.53f,.62f);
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
        for (int32 Index = 0; Index < 15; ++Index)
        {
            if (auto* Texture = Controller->GetCombat()->GetTalentIcon(Index))
            {
                auto& Icon = TalentIcons.Add(Index);
                Icon.SetResourceObject(Texture);
                Icon.DrawAs = ESlateBrushDrawType::Image;
            }
        }
        for (const auto& Node : Nodes)
        {
            FHeroSlot Slot;
            Slot.Ability = Node.Ability;
            if (auto* Texture = Controller->GetCombat()->GetSlotIcon(Slot))
            {
                auto& Icon = Icons.Add(Node.Ability);
                Icon.SetResourceObject(Texture);
                Icon.DrawAs = ESlateBrushDrawType::Image;
            }
        }
    }

    FVector2D ComputeDesiredSize(float) const override { return FVector2D(Width,Height); }

    float ScaleOf(const FGeometry& Geometry) const
    {
        const FVector2D Size = Geometry.GetLocalSize();
        return FMath::Min3(1.2, Size.X / 880., Size.Y / 720.);
    }

    FVector2D OriginOf(const FGeometry& Geometry) const
    {
        return (Geometry.GetLocalSize() - FVector2D(Width,Height + 165) * ScaleOf(Geometry)) * .5;
    }

    FVector2D Location(const FGeometry& Geometry, const FPointerEvent& Event) const
    {
        return (Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()) - OriginOf(Geometry)) / ScaleOf(Geometry);
    }

    static FSlateRect NodeRect(const FNode& Node)
    {
        return FSlateRect(Node.X,Node.Y,Node.X + (Node.Y == 465 ? 250 : 70),Node.Y + 48);
    }

    static FSlateRect TalentRect(int32 Index)
    {
        const int32 X = 584 + Index % 3 * 87;
        const int32 Y = 135 + Index / 3 * 62;
        return FSlateRect(X,Y,X+80,Y+54);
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
        const auto Point = Location(Geometry,Event);
        if (Combat->IsRose() && FSlateRect(584,85,837,123).ContainsPoint(Point))
        {
            Combat->SetRoseStance(Point.X >= 710);
            return FReply::Handled();
        }
        for (int32 Index = 0; Index < 15; ++Index)
        {
            if (TalentRect(Index).ContainsPoint(Point))
            {
                Combat->SelectTalent(T(Index));
                return FReply::Handled();
            }
        }
        if (FSlateRect(584,465,837,513).ContainsPoint(Point))
        {
            Combat->UpgradeUltimate();
            return FReply::Handled();
        }
        Cursor = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition());
        SourceSlot = SlotAt(Geometry, Cursor);
        if (Combat->GetSlots().IsValidIndex(SourceSlot)) Drag = Combat->GetSlots()[SourceSlot].Ability;
        for (const auto& Entry : Nodes)
        {
            const auto Node = HeroNode(Entry,*Combat);
            if (NodeRect(Node).ContainsPoint(Point) && Combat->IsUnlocked(Node.Ability) &&
                Node.Ability != P::Run && Node.Ability != P::Ultimate)
                Drag = Node.Ability;
        }
        if (Drag == P::Empty) return FReply::Handled();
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
        Drag = P::Empty;
        return FReply::Handled().ReleaseMouseCapture();
    }

    void OnMouseCaptureLost(const FCaptureLostEvent&) override { Drag = P::Empty; }

    int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
        FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
    {
        if (!Controller.IsValid()) return Layer;
        const auto* Combat = Controller->GetCombat();
        const auto* Gear = Combat->GetEquipment();
        const float Scale = ScaleOf(Geometry);
        const auto Origin = OriginOf(Geometry);
        const auto Point = (Geometry.AbsoluteToLocal(FSlateApplication::Get().GetCursorPos()) - Origin) / Scale;
        const auto Rect = [&](float X, float Y, float W, float H)
        {
            return Geometry.ToPaintGeometry(FVector2f(W * Scale, H * Scale),
                FSlateLayoutTransform(FVector2f(Origin + FVector2D(X,Y) * Scale)));
        };
        const auto Label = [&](float X, float Y, const FString& Text, FLinearColor Color, int32 Size)
        {
            FSlateDrawElement::MakeText(Out, Layer + 2, Rect(X,Y,340,30), Text,
                FCoreStyle::GetDefaultFontStyle("Bold", FMath::Max(8, FMath::RoundToInt(Size * Scale))),
                ESlateDrawEffect::None, Color);
        };
        const auto Box = [&](float X, float Y, float W, float H, FLinearColor Color)
        {
            FSlateDrawElement::MakeBox(Out, Layer + 1, Rect(X,Y,W,H), FCoreStyle::Get().GetBrush("WhiteBrush"),
                ESlateDrawEffect::None, Color);
        };
        Box(0,0,Width,Height,FLinearColor(.012f,.019f,.03f,.98f));
        Box(0,0,Width,4,Gold);
        Label(16,10,FString::Printf(TEXT("%s    /    POWERS     LV. %d"), Combat->IsRose() ? TEXT("ROSE") : Combat->IsHyper() ? TEXT("HYPER") : TEXT("ROACH"), Combat->GetLevel()),Gold,16);
        const bool bRose = Combat->IsRose();
        const bool bHyper = Combat->IsHyper();
        Label(700,12,Combat->CanEditPowers() ? Combat->GetBinding(UHeroCombat::PowersMenu).GetDisplayName().ToString() + TEXT("   CLOSE") : TEXT("COMBAT LOCK"),Gray,12);
        for (int32 Column = 0; Column < 3; ++Column)
        {
            Box(12 + Column*282,44,264,408,FLinearColor(.023f,.04f,.06f));
            Label(24 + Column*282,54,Column == 0 ? (bHyper ? TEXT("ARROWS") : bRose ? TEXT("COSMIC") : TEXT("SCURRY")) : Column == 1 ? (bHyper ? TEXT("SPEED") : bRose ? TEXT("IMPACT") : TEXT("CARAPACE")) : TEXT("TALENTS & TRAITS"),Column == 1 ? Gold : Blue,14);
        }
        P Hover = P::Empty;
        int32 HoverTalent = INDEX_NONE;
        for (const auto& Entry : Nodes)
        {
            const auto Node = HeroNode(Entry,*Combat);
            const auto& Data = Combat->HeroPower(Node.Ability);
            const bool bReady = Combat->IsUnlocked(Node.Ability);
            const bool bHover = NodeRect(Node).ContainsPoint(Point);
            if (bHover) Hover = Node.Ability;
            const int32 W = Node.Y == 465 ? 250 : 70;
            const FLinearColor Border = !bReady ? Gray : Node.Ability == P::Storm ? FLinearColor(.8f,.15f,.9f) : Blue;
            Box(Node.X,Node.Y,W,48,Border);
            Box(Node.X+2,Node.Y+2,W-4,44,bHover ? FLinearColor(.12f,.19f,.25f) : FLinearColor(.02f,.04f,.065f));
            if (const auto* Icon = Icons.Find(Node.Ability))
                FSlateDrawElement::MakeBox(Out,Layer+2,Rect(Node.X+4,Node.Y+5,37,37),Icon,
                    ESlateDrawEffect::None,bReady ? FLinearColor::White : Gray);
            else if (Node.Y != 465) Label(Node.X+7,Node.Y+12,Node.Mark,bReady ? Gold : Gray,13);
            if (Node.Y == 465) Label(Node.X+42,Node.Y+12,Data.Name,bReady ? Gold : Gray,13);
            FString Key = FString::Printf(TEXT("%d"),Data.Level);
            if (bReady && Node.Ability == P::Run) Key = Combat->GetBinding(UHeroCombat::Travel).GetDisplayName().ToString();
            if (bReady && Node.Ability == P::Ultimate) Key = Combat->GetBinding(UHeroCombat::Ultimate).GetDisplayName().ToString();
            if (bReady)
                for (const auto& Slot : Combat->GetSlots())
                    if (Slot.Ability == Node.Ability) Key = Slot.Key == EKeys::LeftMouseButton ? TEXT("LMB") :
                        Slot.Key == EKeys::RightMouseButton ? TEXT("RMB") : Slot.Key.GetDisplayName().ToString();
            Label(Node.X+W-26,Node.Y+16,Key,bReady ? FLinearColor::White : Gray,10);
        }
        if (bRose)
        {
            Box(584,85,124,38,Gear->IsTank() ? Gray : Gold);
            Box(712,85,125,38,Gear->IsTank() ? Gold : Gray);
            Label(589,90,TEXT("Heavy Hitter"),FLinearColor::Black,10);
            Label(717,90,TEXT("Living Fortress"),FLinearColor::Black,10);
            Label(589,105,TEXT("Lv 4 • Melee +10%"),FLinearColor::Black,9);
            Label(717,105,TEXT("Lv 4 • HP +10% DR +5%"),FLinearColor::Black,9);
        }
        else if (bHyper) Label(584,93,TEXT("ARROWS        SPEED        HYBRID"),Gray,10);
        else Label(584,93,TEXT("SCURRY       CARAPACE       HYBRID"),Gray,10);
        for (int32 Index = 0; Index < 15; ++Index)
        {
            const auto Bounds = TalentRect(Index);
            const bool bReady = Combat->GetLevel() >= Combat->TalentLevel(Index/3);
            const bool bSelected = Combat->HasChoice(Index);
            if (Bounds.ContainsPoint(Point)) HoverTalent = Index;
            Box(Bounds.Left,Bounds.Top,80,54,bSelected ? Gold : bReady ? Blue : Gray);
            Box(Bounds.Left+2,Bounds.Top+2,76,50,FLinearColor(.04f,.06f,.085f));
            if (const auto* Icon = TalentIcons.Find(Index))
            {
                FSlateDrawElement::MakeBox(Out,Layer+2,Rect(Bounds.Left+17,Bounds.Top+4,46,46),Icon,
                    ESlateDrawEffect::None,bReady ? FLinearColor::White : FLinearColor(.32f,.32f,.32f));
                continue;
            }
            const FString Name = Combat->HeroTalent(Index).Name;
            FString First, Last;
            if (!Name.Split(TEXT(" "),&First,&Last)) First = Name;
            Label(Bounds.Left+5,Bounds.Top+5,First,bReady ? FLinearColor::White : Gray,9);
            Label(Bounds.Left+5,Bounds.Top+19,Last,bReady ? FLinearColor::White : Gray,9);
            Label(Bounds.Left+5,Bounds.Top+34,FString::Printf(TEXT("Lv. %d"),Combat->TalentLevel(Index/3)),bSelected ? Gold : Gray,9);
        }
        Box(584,465,253,48,FLinearColor(.04f,.07f,.1f));
        Label(592,472,FString::Printf(TEXT("Rank %d / 20     Upgrades %d"),Gear->UltimateRank,Gear->UltimateUpgrades),Gold,12);
        Label(592,492,Gear->UltimateRank == 20 ? TEXT("Maximum rank") : TEXT("Click to upgrade at level 60"),Gray,10);
        if (Drag != P::Empty)
        {
            const auto Local = (Cursor - Origin) / Scale;
            Label(Local.X,Local.Y,Combat->HeroPower(Drag).Name,Gold,14);
        }
        else if (Hover != P::Empty || HoverTalent != INDEX_NONE)
        {
            const auto* Links = bHyper ? HyperLinks : bRose ? RoseLinks : TalentPowers;
            const P Ability = HoverTalent == INDEX_NONE ? Hover : Links[HoverTalent];
            const auto& Data = Combat->HeroPower(Ability);
            const bool bRanked = Ability == P::Storm || Ability == P::Ultimate;
            const int32 Rank = Gear->UltimateRank;
            const float X = Point.X < 425 ? 450.f : 12.f;
            float Y = 30.f;
            const auto Line = [&](const FString& Value, FLinearColor Color, int32 Size)
            {
                Label(X+14,Y,Value,Color,Size);
                Y += Size + 7;
            };
            const auto Paragraph = [&](const FString& Value)
            {
                TArray<FString> Words;
                Value.ParseIntoArrayWS(Words);
                FString Current;
                auto Font = FCoreStyle::GetDefaultFontStyle("Bold",FMath::Max(8,FMath::RoundToInt(11*Scale)));
                const auto Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
                for (const auto& Word : Words)
                {
                    if (Measure->Measure(Current + TEXT(" ") + Word,Font).X > 350 * Scale)
                    {
                        Line(Current,FLinearColor::White,11);
                        Current.Reset();
                    }
                    if (!Current.IsEmpty()) Current += TEXT(" ");
                    Current += Word;
                }
                if (!Current.IsEmpty()) Line(Current,FLinearColor::White,11);
            };
            Layer += 4;
            Box(X,15,388,490,Blue);
            Box(X+2,17,384,486,FLinearColor(.009f,.015f,.025f,.99f));
            if (HoverTalent != INDEX_NONE)
            {
                Line(Combat->HeroTalent(HoverTalent).Name,Gold,16);
                Paragraph(Combat->HeroTalent(HoverTalent).Description);
                Line(FString::Printf(TEXT("Talent   •   Level %d"),Combat->TalentLevel(HoverTalent/3)),Blue,11);
                Y += 8;
            }
            if (Ability == P::Empty) return Layer + 3;
            Line(Data.Name,Blue,16);
            Paragraph(Data.Description);
            Y += 7;
            if (Data.Maximum > 0)
            {
                Line(FString::Printf(TEXT("Equipped damage per hit    %s"),*Combat->DamageRange(Ability,Rank)),Gold,13);
                if (!Combat->IsRoach())
                    Line(FString::Printf(TEXT("Equipped total per target    %s"),*Combat->GetCastTotal(Ability,Rank)),Blue,12);
                if (bRose && Ability == P::Storm)
                    Line(FString::Printf(TEXT("Healing    %.0f / sec for 6 s"),Combat->GetSignatureHealing(Rank)),Gold,12);
                const float RankFactor = bRanked ? FMath::Pow(1.15f,float(Rank-1)) : 1.f;
                Line(FString::Printf(TEXT("Base damage    %.0f–%.0f"),Data.Minimum * RankFactor,Data.Maximum * RankFactor),Gray,11);
                if (Combat->IsRoach() && Ability == P::Storm)
                    Line(TEXT("11 hits maximum   •   1 center hit"),Gray,11);
                if (Combat->IsRoach() && Ability == P::Ultimate)
                    Line(FString::Printf(TEXT("Stored damage    %.0f"),Combat->GetStoredDamage()),Gray,11);
            }
            const FString Energy = !Combat->IsRoach() ?
                (Ability == P::Basic ? TEXT("+5%") : bRose && Ability == P::PowerPunch ? TEXT("+8%") :
                (bRose && Ability == P::EnergyRecovery) || (bHyper && Ability == P::Frenzy) ? TEXT("+40%") :
                bRose && Ability == P::Rebound ? TEXT("60 / sec") : FString::FromInt(FMath::RoundToInt(Combat->GetPowerCost(Ability)))) : Combat->GetRelentlessRemaining() > 0.f && Data.Energy > 0.f ? TEXT("0 (Relentless)") :
                Ability == P::Basic ? TEXT("+22 per hit") : Ability == P::Pursuit ?
                (Combat->HasTalent(T::SecondWind) ? TEXT("+55 on hit") : TEXT("+25 on hit")) :
                Ability == P::EnergyRecovery ? TEXT("+150") : Ability == P::Frenzy ? TEXT("60 / sec") :
                FString::FromInt(FMath::RoundToInt(Data.Energy));
            const FString Cooldown = Ability == P::Ultimate ? TEXT("5 min") :
                FString::Printf(TEXT("%.0f s"),Data.Cooldown);
            Line(FString::Printf(TEXT("Energy    %s       Cooldown    %s"),*Energy,*Cooldown),FLinearColor::White,11);
            if (bRanked)
            {
                Line(FString::Printf(TEXT("Rank %d / 20"),Rank),Gold,12);
                if (Rank < 20)
                {
                    Line(FString::Printf(TEXT("Next ultimate    %s"),*Combat->DamageRange(P::Ultimate,Rank+1)),Blue,11);
                    Line(FString::Printf(TEXT("Next storm    %s per hit"),*Combat->DamageRange(P::Storm,Rank+1)),Blue,11);
                }
                if (Combat->IsRoach() && (Combat->HasTalent(T::Aftershock) || HoverTalent == int32(T::Aftershock)))
                    Line(FString::Printf(TEXT("Aftershock    %s"),*Combat->DamageRange(P::Storm,Rank,true)),Gold,11);
            }
            for (int32 Index = 0; Index < 15; ++Index)
                if (Combat->HasChoice(Index) && Links[Index] == Ability)
                    Line(FString::Printf(TEXT("Active    %s"),Combat->HeroTalent(Index).Name),Gold,11);
            Line(FString::Printf(TEXT("Unlocks at level %d"),Data.Level),Gold,12);
        }
        return Layer + 3;
    }

private:
    TWeakObjectPtr<APortalPlayerController> Controller;
    TMap<P,FSlateBrush> Icons;
    TMap<int32,FSlateBrush> TalentIcons;
    FVector2D Cursor = FVector2D::ZeroVector;
    FVector2D Start = FVector2D::ZeroVector;
    P Drag = P::Empty;
    int32 SourceSlot = INDEX_NONE;
};

TSharedRef<SWidget> CreatePowers(APortalPlayerController* Controller)
{
    return SNew(SPowersPage).Controller(Controller);
}
