#include "HeroCombat.h"
#include "LevelPortal.h"
#include "EngineUtils.h"
#include "Engine/Texture2D.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Pawn.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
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
        const UHeroCombat& Combat = *Controller->GetCombat();
        for (const FHeroSlot& Slot : Combat.GetSlots())
        {
            if (UTexture2D* Texture = Combat.GetSlotIcon(Slot))
            {
                FSlateBrush& Brush = Icons.Add(Texture);
                Brush.SetResourceObject(Texture);
                Brush.DrawAs = ESlateBrushDrawType::Image;
            }
        }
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
        Box(0, 18, 128, 60, Panel);
        Label(66, 39, TEXT("Health"));
        const TArray<FHeroSlot>& Slots = Combat.GetSlots();
        for (int32 Index = 0; Index < 8; ++Index)
        {
            const float X = 140 + Index * 60;
            Box(X, 18, 56, 60, Panel);
            if (!Slots.IsValidIndex(Index)) continue;
            const FHeroSlot& Slot = Slots[Index];
            const FString Key = Slot.Key == EKeys::LeftMouseButton ? TEXT("LMB") :
                Slot.Key == EKeys::RightMouseButton ? TEXT("RMB") : Slot.Key.GetDisplayName().ToString();
            Label(X + 5, 61, *Key);
            const FSlateBrush* Icon = Icons.Find(Combat.GetSlotIcon(Slot));
            if (!Icon) continue;
            const float Seconds = Combat.GetCooldownSeconds(Slot.Ability);
            const bool bDim = Seconds > 0.f || !Combat.HasResources(Slot.Ability);
            FSlateDrawElement::MakeBox(Out, Layer + 1, Rect(X + 7, 19, 42, 42), Icon,
                ESlateDrawEffect::None, FLinearColor(1.f, 1.f, 1.f, bDim ? 0.6f : 1.f));
            if (Seconds > 0.f)
            {
                const FString Countdown = FString::Printf(TEXT("%.1f"), FMath::CeilToFloat(Seconds * 10.f) / 10.f);
                const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", FMath::Max(9, FMath::RoundToInt(15 * Scale)));
                const FVector2D Extent = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Countdown, Font);
                FSlateDrawElement::MakeText(Out, Layer + 2,
                    Rect(X + 28 - Extent.X / (2 * Scale), 40 - Extent.Y / (2 * Scale), Extent.X / Scale, Extent.Y / Scale),
                    Countdown, Font, ESlateDrawEffect::None, FLinearColor::White);
            }
            if (Slot.Ability == EHeroAbility::Dash)
            {
                const int32 MaxCharges = Combat.GetMaxDashCharges();
                const float Width = 46.f / MaxCharges;
                for (int32 Charge = 0; Charge < MaxCharges; ++Charge)
                {
                    const FLinearColor Color = Charge < Combat.GetDashCharges()
                        ? FLinearColor(0.1f, 0.8f, 1.f) : FLinearColor(0.19f, 0.23f, 0.3f);
                    Box(X + 5 + Charge * Width, 57, Width - 2, 3, Color);
                }
            }
        }
        Box(632, 18, 128, 60, Panel);
        Label(644, 39, TEXT("Energy"));
        TArray<FVector2f> Ring;
        for (int32 Index = 0; Index <= 64; ++Index)
        {
            const float Angle = Index * 2 * PI / 64 - PI / 2;
            Ring.Add(FVector2f(23 + 20 * FMath::Cos(Angle), 23 + 20 * FMath::Sin(Angle)) * Scale);
        }
        const auto DrawRing = [&](float X, float Value, float Maximum, FLinearColor Color, bool bFlash)
        {
            const FString Text = FString::FromInt(FMath::RoundToInt(Value));
            const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", FMath::Max(8, FMath::RoundToInt(11 * Scale)));
            const FVector2D Extent = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Font);
            FSlateDrawElement::MakeText(Out, Layer + 2,
                Rect(X + 23 - Extent.X / (2 * Scale), 48 - Extent.Y / (2 * Scale), Extent.X / Scale, Extent.Y / Scale),
                Text, Font, ESlateDrawEffect::None, FLinearColor::White);
            const float Fill = bFlash ? 1.f : Value / Maximum;
            FSlateDrawElement::MakeLines(Out, Layer + 1, Rect(X,25,46,46), Ring,
                ESlateDrawEffect::None, FLinearColor(0.12f, 0.16f, 0.2f), true, 5 * Scale);
            const int32 Segments = FMath::RoundToInt(64 * FMath::Clamp(Fill, 0.f, 1.f));
            if (Segments == 0) return;
            TArray<FVector2f> Arc(Ring.GetData(), Segments + 1);
            FSlateDrawElement::MakeLines(Out, Layer + 2, Rect(X,25,46,46), MoveTemp(Arc),
                ESlateDrawEffect::None, Color, true, 5 * Scale);
        };
        DrawRing(10, Combat.GetHealth(), UHeroCombat::MaxHealth, FLinearColor(0.85f, 0.06f, 0.08f), false);
        DrawRing(704, Combat.GetEnergy(), UHeroCombat::MaxEnergy,
            Combat.IsEnergyFlashing() ? FLinearColor::Red : FLinearColor(0.05f, 0.65f, 1.f), Combat.IsEnergyFlashing());
        const float Shield = Combat.GetShieldPoints();
        if (Shield > 0.f)
        {
            const FVector Center = Controller->GetPawn()->GetActorLocation();
            FVector2D Screen, Edge;
            if (Controller->ProjectWorldLocationToScreen(Center, Screen) &&
                Controller->ProjectWorldLocationToScreen(Center + Controller->PlayerCameraManager->GetCameraRotation().Quaternion().GetRightVector() * 110.f, Edge))
            {
                const FVector2D Position = Geometry.AbsoluteToLocal(Geometry.LocalToAbsolute(FVector2D::ZeroVector) + Screen);
                const float Radius = FVector2D::Distance(Screen, Edge);
                TArray<FVector2f> Bubble;
                for (int32 Index = 0; Index <= 64; ++Index)
                {
                    const float Angle = Index * 2 * PI / 64;
                    Bubble.Add(FVector2f(Position) + FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius);
                }
                for (int32 Pass = 0; Pass < 3; ++Pass)
                {
                    const float Alpha = Pass == 2 ? 0.9f : 0.14f;
                    FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), Bubble,
                        ESlateDrawEffect::None, FLinearColor(1.f, 0.55f, 0.06f, Alpha), true, (10.f - Pass * 4.f) * Scale);
                }
            }
            const int32 Segments = FMath::Max(1, FMath::RoundToInt(64 * Shield / UHeroCombat::ShieldCapacity));
            TArray<FVector2f> ShieldArc(Ring.GetData(), Segments + 1);
            FSlateDrawElement::MakeLines(Out, Layer + 2, Rect(10,25,46,46), MoveTemp(ShieldArc),
                ESlateDrawEffect::None, FLinearColor(1.f, 0.55f, 0.06f), true, 2.f * Scale);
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
        FHitResult CursorHit;
        Controller->GetHitResultUnderCursor(ECC_Visibility, true, CursorHit);
        const ATrainingTarget* Hovered = Cast<ATrainingTarget>(CursorHit.GetActor());
        int32 Row = 0;
        const auto EnemyBar = [&](const ATrainingTarget& Enemy, float Opacity)
        {
            const float X = 220.f;
            const float Y = (20.f - Origin.Y) / Scale + Row++ * 42.f;
            const float Fill = Enemy.GetHealth() / ATrainingTarget::MaxHealth;
            Box(X, Y, 320, 38, FLinearColor(0.015f, 0.025f, 0.04f, Opacity));
            Box(X + 6, Y + 23, 308, 9, FLinearColor(0.12f, 0.12f, 0.12f, Opacity));
            Box(X + 6, Y + 23, 308 * Fill, 9, FLinearColor(0.85f, 0.06f, 0.08f, Opacity));
            const FString Text = FString::Printf(TEXT("Dummy    %d / %d"), FMath::RoundToInt(Enemy.GetHealth()),
                FMath::RoundToInt(ATrainingTarget::MaxHealth));
            FSlateDrawElement::MakeText(Out, Layer + 2, Rect(X + 8, Y + 3, 304, 20), Text,
                FCoreStyle::GetDefaultFontStyle("Bold", FMath::Max(8, FMath::RoundToInt(11 * Scale))),
                ESlateDrawEffect::None, FLinearColor(1.f, 1.f, 1.f, Opacity));
        };
        if (Hovered && !Hovered->IsHidden() && Hovered->GetHealth() > 0.f)
        {
            EnemyBar(*Hovered, 1.f);
        }
        for (TActorIterator<ATrainingTarget> It(Controller->GetWorld()); It; ++It)
        {
            const float DamageTime = It->GetDamageTimeLeft();
            if (*It != Hovered && It->GetHealth() > 0.f &&
                (DamageTime > 0.f || (Combat.IsAttacking() && Combat.GetTarget() == *It)))
            {
                EnemyBar(**It, 0.5f);
            }
            if (DamageTime <= 0.f) continue;
            FVector2D Screen;
            if (!Controller->ProjectWorldLocationToScreen(It->GetActorLocation() + FVector(0,0,120), Screen)) continue;
            const FVector2D Anchor = Geometry.AbsoluteToLocal(Geometry.LocalToAbsolute(FVector2D::ZeroVector) + Screen);
            const float X = (Anchor.X - Origin.X) / Scale - 50;
            const float Y = (Anchor.Y - Origin.Y) / Scale;
            Label(X + 38, Y - 60 + 25 * DamageTime, *FString::Printf(TEXT("-%d"), FMath::RoundToInt(It->GetLastDamage())));
        }
        return Layer + 2;
    }

private:
    TMap<UTexture2D*, FSlateBrush> Icons;
    TWeakObjectPtr<APortalPlayerController> Controller;
};

TSharedRef<SWidget> CreateHeroHUD(APortalPlayerController* Controller)
{
    return SNew(SHeroHUD).Controller(Controller);
}
