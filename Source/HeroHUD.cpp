#include "HeroCombat.h"
#include "LevelPortal.h"
#include "EngineUtils.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"

class SHeroHUD final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SHeroHUD) {}
        SLATE_ARGUMENT(APortalPlayerController*, Controller)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args)
    {
        Controller = Args._Controller;
        SetVisibility(EVisibility::HitTestInvisible);
    }

    virtual FVector2D ComputeDesiredSize(float) const override
    {
        return FVector2D(760, 100);
    }

    virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
        FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
    {
        if (!Controller.IsValid() || !Controller->GetCombat())
        {
            return Layer;
        }
        const UHeroCombat& Combat = *Controller->GetCombat();
        const FVector2D Size = Geometry.GetLocalSize();
        const float Scale = FMath::Min(1.0, Size.X / 800.0);
        const FVector2D Origin(Size.X / 2 - 380 * Scale, Size.Y - 100 * Scale);
        const auto Rect = [&](float X, float Y, float W, float H)
        {
            return Geometry.ToPaintGeometry(FVector2f(W * Scale, H * Scale),
                FSlateLayoutTransform(FVector2f(Origin + FVector2D(X, Y) * Scale)));
        };
        const auto Box = [&](float X, float Y, float W, float H, FLinearColor Color)
        {
            FSlateDrawElement::MakeBox(Out, Layer, Rect(X,Y,W,H), FCoreStyle::Get().GetBrush("WhiteBrush"),
                ESlateDrawEffect::None, Color);
        };
        const auto Label = [&](float X, float Y, const TCHAR* Text)
        {
            FSlateDrawElement::MakeText(Out, Layer + 2, Rect(X,Y,60,20), FString(Text),
                FCoreStyle::GetDefaultFontStyle("Bold", FMath::Max(8, FMath::RoundToInt(10 * Scale))),
                ESlateDrawEffect::None, FLinearColor::White);
        };
        const FLinearColor Panel(0.015f, 0.025f, 0.04f, 0.92f);
        Box(0, 26, 126, 52, Panel);
        Label(10, 32, TEXT("Health"));
        Box(10, 55, 106 * Combat.GetHealth() / UHeroCombat::MaxHealth, 12, FLinearColor(0.85f, 0.06f, 0.08f));
        const TArray<FHeroSlot>& Slots = Combat.GetSlots();
        for (int32 Index = 0; Index < 8; ++Index)
        {
            const float X = 140 + Index * 60;
            Box(X, 18, 56, 60, Panel);
            if (!Slots.IsValidIndex(Index)) continue;
            const FHeroSlot& Slot = Slots[Index];
            const FString Key = Slot.Key == EKeys::LeftMouseButton ? TEXT("LMB") :
                Slot.Key == EKeys::RightMouseButton ? TEXT("RMB") : Slot.Key.GetDisplayName().ToString();
            Label(X + 5, 55, *Key);
            if (Slot.Ability == EHeroAbility::Empty) continue;
            const auto Stroke = [&](TArray<FVector2f> Points, FLinearColor Color)
            {
                FSlateDrawElement::MakeLines(Out, Layer + 1, Rect(X + 10, 21, 36, 24),
                    MoveTemp(Points), ESlateDrawEffect::None, Color, true, 2.f * Scale);
            };
            const FLinearColor Gold(1.f, 0.5f, 0.08f);
            if (Slot.Ability == EHeroAbility::Dash)
            {
                const FLinearColor Blue(0.1f, 0.8f, 1.f);
                Stroke({{12,2},{23,12},{12,22}}, Blue);
                Stroke({{22,2},{33,12},{22,22}}, Blue);
                Stroke({{2,8},{12,8}}, Blue);
                Stroke({{5,16},{12,16}}, Blue);
            }
            else
            {
                const bool bPower = Slot.Ability == EHeroAbility::PowerPunch;
                const FLinearColor Ink = bPower ? Gold : FLinearColor::White;
                Stroke({{9,22},{9,17},{5,12},{5,6},{8,3},{21,3},{24,6},{24,13},
                    {20,18},{20,22},{9,22}}, Ink);
                Stroke({{9,17},{20,17}}, Ink);
                Stroke({{5,10},{14,10},{16,13},{11,13}}, Ink);
                Stroke({{11,3},{11,10}}, Ink);
                Stroke({{17,3},{17,9}}, Ink);
                if (bPower)
                {
                    Stroke({{27,7},{32,2}}, Gold);
                    Stroke({{28,11},{35,11}}, Gold);
                    Stroke({{27,15},{32,20}}, Gold);
                }
            }
            if (Slot.Ability == EHeroAbility::Dash)
            {
                const int32 MaxCharges = Combat.GetMaxDashCharges();
                const float Width = 46.f / MaxCharges;
                for (int32 Charge = 0; Charge < MaxCharges; ++Charge)
                {
                    const FLinearColor Color = Charge < Combat.GetDashCharges()
                        ? FLinearColor(0.1f, 0.8f, 1.f) : FLinearColor(0.19f, 0.23f, 0.3f);
                    Box(X + 5 + Charge * Width, 45, Width - 2, 5, Color);
                }
            }
            const float Cooldown = Combat.GetCooldownFraction(Slot.Ability);
            if (Cooldown > 0.f)
            {
                Box(X, 18, 56, 60 * Cooldown, FLinearColor(0.18f, 0.32f, 0.5f, 0.75f));
            }
        }
        Box(632, 18, 128, 60, Panel);
        Label(644, 30, TEXT("Energy"));
        Label(644, 49, *FString::FromInt(FMath::RoundToInt(Combat.GetEnergy())));
        const float Fill = Combat.GetEnergy() / UHeroCombat::MaxEnergy;
        TArray<FVector2f> Ring;
        for (int32 Index = 0; Index <= 64; ++Index)
        {
            const float Angle = Index * 2 * PI / 64 - PI / 2;
            Ring.Add(FVector2f(23 + 20 * FMath::Cos(Angle), 23 + 20 * FMath::Sin(Angle)) * Scale);
        }
        const FLinearColor RingColor = Combat.IsEnergyFlashing() ? FLinearColor::Red : FLinearColor(0.12f, 0.16f, 0.2f);
        FSlateDrawElement::MakeLines(Out, Layer + 1, Rect(704,25,46,46), Ring,
            ESlateDrawEffect::None, RingColor, true, 5 * Scale);
        if (Fill > 0 && !Combat.IsEnergyFlashing())
        {
            Ring.SetNum(1 + FMath::RoundToInt(64 * Fill));
            FSlateDrawElement::MakeLines(Out, Layer + 2, Rect(704,25,46,46), MoveTemp(Ring),
                ESlateDrawEffect::None, FLinearColor(0.05f, 0.65f, 1.f), true, 5 * Scale);
        }
        const float Progress = Combat.GetWaveProgress();
        if (Progress < 1.f)
        {
            const float Fade = 1.f - Progress;
            const FVector Center = Combat.GetWaveOrigin() + FVector(0, 0, 25);
            for (int32 Arc = 0; Arc < 3; ++Arc)
            {
                const float Radius = UHeroCombat::WaveRange * (0.28f + 0.18f * Arc + 0.36f * Progress);
                TArray<FVector2f> Points;
                for (int32 Index = 0; Index <= 24; ++Index)
                {
                    const float Angle = UHeroCombat::WaveHalfAngle * (Index / 12.f - 1.f);
                    const FVector Point = Center + Combat.GetWaveDirection().RotateAngleAxis(Angle, FVector::UpVector) * Radius;
                    FVector2D Screen;
                    if (Controller->ProjectWorldLocationToScreen(Point, Screen))
                    {
                        Points.Add(FVector2f(Geometry.AbsoluteToLocal(Geometry.LocalToAbsolute(FVector2D::ZeroVector) + Screen)));
                    }
                }
                if (Points.Num() < 2) continue;
                // Layer translucent strokes to soften the edges of the thin brown arc.
                for (int32 Pass = 0; Pass < 3; ++Pass)
                {
                    const float Alpha = Pass == 2 ? 0.85f : 0.14f;
                    FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), Points,
                        ESlateDrawEffect::None, FLinearColor(0.29f, 0.105f, 0.035f, Alpha * Fade),
                        true, (7.f - Pass * 2.5f) * Scale);
                }
            }
        }
        for (TActorIterator<ATrainingTarget> It(Controller->GetWorld()); It; ++It)
        {
            FVector2D Screen;
            if (!Controller->ProjectWorldLocationToScreen(It->GetActorLocation() + FVector(0,0,120), Screen)) continue;
            const FVector2D Anchor = Geometry.AbsoluteToLocal(Geometry.LocalToAbsolute(FVector2D::ZeroVector) + Screen);
            const float X = (Anchor.X - Origin.X) / Scale - 50;
            const float Y = (Anchor.Y - Origin.Y) / Scale;
            if (It->GetHealth() > 0)
            {
                Box(X, Y, 100, 10, Panel);
                Box(X + 2, Y + 2, 96 * It->GetHealth() / ATrainingTarget::MaxHealth, 6, FLinearColor::Red);
                Label(X + 4, Y - 20, *FString::Printf(TEXT("Dummy  %d"), FMath::RoundToInt(It->GetHealth())));
            }
            if (It->GetDamageTimeLeft() > 0.f)
            {
                Label(X + 38, Y - 60 + 25 * It->GetDamageTimeLeft(), *FString::Printf(TEXT("-%d"), FMath::RoundToInt(It->GetLastDamage())));
            }
        }
        return Layer + 2;
    }

private:
    TWeakObjectPtr<APortalPlayerController> Controller;
};

TSharedRef<SWidget> CreateHeroHUD(APortalPlayerController* Controller)
{
    return SNew(SHeroHUD).Controller(Controller);
}
