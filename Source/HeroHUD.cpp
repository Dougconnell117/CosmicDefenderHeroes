#include "HeroCombat.h"
#include "TrainingEncounter.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "LevelPortal.h"
#include "EngineUtils.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "UObject/StrongObjectPtr.h"


#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Fonts/CompositeFont.h"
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
        HealthArt.Reset(LoadObject<UTexture2D>(nullptr,TEXT("/Game/UI/T_Health.T_Health")));
        QuiverArt.Reset(LoadObject<UTexture2D>(nullptr,TEXT("/Game/UI/T_Quiver.T_Quiver")));
        RoseArt.Reset(LoadObject<UTexture2D>(nullptr,TEXT("/Game/UI/T_RosePower.T_RosePower")));
        RoseBrush.SetResourceObject(RoseArt.Get());
        RoseBrush.DrawAs = ESlateBrushDrawType::Image;
        HealthBrush.SetResourceObject(HealthArt.Get());
        QuiverBrush.SetResourceObject(QuiverArt.Get());
        HealthBrush.DrawAs = QuiverBrush.DrawAs = ESlateBrushDrawType::Image;
        SetVisibility(EVisibility::HitTestInvisible);
        const UHeroCombat& Combat = *Controller->GetCombat();
        for (int32 Index = 1; Index < int32(EHeroAbility::Count); ++Index)
        {
            FHeroSlot Slot;
            Slot.Ability = EHeroAbility(Index);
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
        return FVector2D(760, 130);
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
        const float Scale = FMath::Min(1.25, Size.X / 800.0);
        const FVector2D Origin(Size.X / 2 - 380 * Scale, Size.Y - 118 * Scale);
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
        if (Combat.IsInPractice())
        {
            Box(283, -44, 194, 20, Panel);
            Label(294, -41, TEXT("Practice   •   All powers unlocked"));
        }
        const auto DrawCountdown = [&](float Center, float Seconds, float FontSize)
        {
            if (Seconds <= 0.f) return;
            const FString Countdown = FString::Printf(TEXT("%.1f"), FMath::CeilToFloat(Seconds * 10.f) / 10.f);
            const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", FMath::Max(9, FMath::RoundToInt(FontSize * Scale)));
            const FVector2D Extent = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Countdown, Font);
            FSlateDrawElement::MakeText(Out, Layer + 2,
                Rect(Center - Extent.X / (2 * Scale), 40 - Extent.Y / (2 * Scale), Extent.X / Scale, Extent.Y / Scale),
                Countdown, Font, ESlateDrawEffect::None, FLinearColor::White);
        };
        const float MedkitSeconds = Combat.GetMedkitCooldown();
        Box(124, 24, 32, 54, Panel);
        const FLinearColor KitColor(0.85f, 0.06f, 0.08f, MedkitSeconds > 0.f ? 0.6f : 1.f);
        Box(127, 28, 26, 24, KitColor);
        if (MedkitSeconds <= 0.f)
        {
            Box(137, 31, 6, 18, FLinearColor::White);
            Box(131, 37, 18, 6, FLinearColor::White);
        }
        DrawCountdown(140, MedkitSeconds, 10);
        Label(136, 59, *Combat.GetMedkitKey().GetDisplayName().ToString());
        const TArray<FHeroSlot>& Slots = Combat.GetSlots();
        for (int32 Index = 0; Index < 8; ++Index)
        {
            const float X = 160 + Index * 58;
            Box(X, 18, 54, 60, Panel);
            if (!Slots.IsValidIndex(Index)) continue;
            const FHeroSlot& Slot = Slots[Index];
            const FString Key = Slot.Key == EKeys::LeftMouseButton ? TEXT("LMB") :
                Slot.Key == EKeys::RightMouseButton ? TEXT("RMB") : Slot.Key.GetDisplayName().ToString();
            Label(X + 5, 61, *Key);
            const FSlateBrush* Icon = Icons.Find(Combat.GetSlotIcon(Slot));
            if (!Icon && Slot.Ability != EHeroAbility::Empty)
                Label(X + 4, 26, *FString(Combat.HeroPower(Slot.Ability).Name).Left(7));
            const float Seconds = Combat.GetCooldownSeconds(Slot.Ability);
            const bool bDim = Seconds > 0.f || !Combat.HasResources(Slot.Ability);
            if (Icon) FSlateDrawElement::MakeBox(Out, Layer + 1, Rect(X + 6, 19, 42, 42), Icon,
                ESlateDrawEffect::None, FLinearColor(1.f, 1.f, 1.f, bDim ? 0.6f : 1.f));
            DrawCountdown(X + 27, Seconds, 15);
            if (Slot.Ability == EHeroAbility::Relentless && Combat.GetRelentlessRemaining() > 0.f)
                Box(X + 5, 56, 44 * Combat.GetRelentlessRemaining() / UHeroCombat::RelentlessDuration,
                    4, FLinearColor(1.f, .76f, .12f));
            if (Combat.IsRoach() && Slot.Ability == EHeroAbility::DashPunch)
            {
                Box(X + 5, 56, 44, 4, FLinearColor(1.f,.38f,.04f));
            }
            if (Combat.IsRose() && Slot.Ability == EHeroAbility::Pursuit && Combat.HasChoice(4))
                Label(X+37,61,*FString::FromInt(Combat.GetUppercutCharges()));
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
        if (Combat.IsUnlocked(EHeroAbility::Ultimate))
        {
            Box(618, 22, 38, 58, Panel);
            FHeroSlot Ultimate;
            Ultimate.Ability = EHeroAbility::Ultimate;
            if (const auto* Art = Icons.Find(Combat.GetSlotIcon(Ultimate)))
                FSlateDrawElement::MakeBox(Out,Layer+1,Rect(619,23,36,36),Art);
            else Label(624, 28, TEXT("ULT"));
            Label(632, 61, *Combat.GetBinding(UHeroCombat::Ultimate).GetDisplayName().ToString());
            DrawCountdown(637, Combat.GetCooldownSeconds(EHeroAbility::Ultimate), 12);
        }
        if (Combat.IsUltimateActive() && Combat.IsRoach())
            Label(260,-36,*FString::Printf(TEXT("AFTER THE END    Stored damage %d"),FMath::RoundToInt(Combat.GetStoredDamage())));
        const float Level = FMath::Clamp(Combat.GetLevelProgress(), 0.f, 1.f);
        const float Tenth = Level >= 1.f ? 1.f : FMath::Frac(Level * 10.f);
        Box(140, -4, 476, 6, Panel);
        Box(141, -3, 474 * Tenth, 4, FLinearColor(0.08f, 0.65f, 1.f));
        for (int32 Index = 0; Index < 10; ++Index)
        {
            const float X = 140 + Index * 48;
            Box(X, 5, 44, 10, Panel);
            const float Fill = FMath::Clamp(Level * 10.f - Index, 0.f, 1.f);
            Box(X + 1, 6, 42 * Fill, 8, FLinearColor(0.05f, 0.35f, 0.8f));
        }
        TArray<FVector2f> Ring;
        for (int32 Index = 0; Index <= 64; ++Index)
        {
            const float Angle = Index * 2 * PI / 64 - PI / 2;
            Ring.Add(FVector2f(60 + 50 * FMath::Cos(Angle), 60 + 50 * FMath::Sin(Angle)) * Scale);
        }
        const auto DrawRing = [&](float X, float Value, float Maximum, FLinearColor Color, bool bFlash)
        {
            const bool bQuiver = Combat.IsHyper() && X == 640.f;
            const bool bRose = Combat.IsRose() && X == 640.f;
            const FSlateBrush* Art = X == 0.f ? &HealthBrush : bQuiver ? &QuiverBrush : bRose ? &RoseBrush : nullptr;
            const bool bTextured = Art && Art->GetResourceObject();
            const auto Number = [&](float Amount, float Y, float Size, FLinearColor Tint)
            {
                const FString Text = FString::FromInt(FMath::RoundToInt(Amount));
                auto Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
                int32 Points = FMath::Max(1, FMath::RoundToInt(Size * Scale));
                FSlateFontInfo Font;
                FVector2D Extent;
                do
                {
                    Font = FCoreStyle::GetDefaultFontStyle("Bold", Points--);
                    Extent = Measure->Measure(Text, Font);
                }
                while (Points > 0 && bTextured && (Extent.X > 33 * Scale || Extent.Y > Size * Scale));
                FSlateDrawElement::MakeText(Out, Layer + 2,
                    Rect(X + 60 - Extent.X / (2 * Scale), Y - Extent.Y / (2 * Scale), Extent.X / Scale, Extent.Y / Scale),
                    Text, Font, ESlateDrawEffect::None, Tint);
            };
            Number(Value, bTextured ? 38.f : 32.f, bTextured ? 15.f : 24.f, FLinearColor::White);
            Number(Maximum, bTextured ? 51.f : 61.f, bTextured ? 10.f : 13.f, FLinearColor(.8f,.84f,.9f));
            const float Fill = bFlash ? 1.f : FMath::Clamp(Value / Maximum, 0.f, 1.f);
            static const FSlateRoundedBoxBrush Dial(FLinearColor::White);
            FSlateDrawElement::MakeBox(Out, Layer, Rect(X,-16,120,120), &Dial,
                ESlateDrawEffect::None, Panel);
            if (bTextured)
            {
                // Sample the circular artwork inside each PNG's transparent margins.
                const FVector2f Center = bQuiver || bRose ? FVector2f(1024,1046) : FVector2f(1054,1005);
                const float Radius = bQuiver || bRose ? 812.f : 686.f;
                const int32 Segments = bQuiver ? 24 : 120;
                TArray<FSlateVertex> Vertices;
                TArray<SlateIndex> Indices;
                const auto Vertex = [&](float Angle, float Distance, FColor Tint)
                {
                    const FVector2f Axis(FMath::Sin(Angle), -FMath::Cos(Angle));
                    const FVector2f Local = FVector2f(Origin) + (FVector2f(X+60,44) + Axis * Distance) * Scale;
                    const FVector2f UV = (Center + Axis * (Distance * Radius / 60.f)) / 2048.f;
                    Vertices.Add(FSlateVertex::Make(Geometry.GetAccumulatedRenderTransform(), Local, UV, Tint));
                };
                for (int32 Index = 0; Index < Segments; ++Index)
                {
                    const float Lit = FMath::Clamp(Fill * Segments - Index, 0.f, 1.f);
                    const FColor Tint = FMath::Lerp(FLinearColor(.15f,.15f,.15f), FLinearColor::White, Lit).ToFColorSRGB();
                    const float Start = (Index - (bQuiver ? .5f : 0.f)) * 2.f * PI / Segments;
                    const float End = Start + 2.f * PI / Segments;
                    const SlateIndex Base = Vertices.Num();
                    Vertex(Start, bRose ? 0.f : 21.5f, Tint);
                    Vertex(Start, 60.f, Tint);
                    Vertex(End, 60.f, Tint);
                    Vertex(End, bRose ? 0.f : 21.5f, Tint);
                    Indices.Append({Base, SlateIndex(Base+1), SlateIndex(Base+2), Base, SlateIndex(Base+2), SlateIndex(Base+3)});
                }
                FSlateDrawElement::MakeCustomVerts(Out, Layer+1,
                    FSlateApplication::Get().GetRenderer()->GetResourceHandle(*Art), Vertices, Indices, nullptr, 0, 0);
                return;
            }
            FSlateDrawElement::MakeLines(Out, Layer + 1, Rect(X,-16,120,120), Ring,
                ESlateDrawEffect::None, FLinearColor(0.12f, 0.16f, 0.2f), true, 12 * Scale);
            const int32 Segments = FMath::RoundToInt(64 * FMath::Clamp(Fill, 0.f, 1.f));
            if (Segments == 0) return;
            TArray<FVector2f> Arc(Ring.GetData(), Segments + 1);
            FSlateDrawElement::MakeLines(Out, Layer + 2, Rect(X,-16,120,120), MoveTemp(Arc),
                ESlateDrawEffect::None, Color, true, 12 * Scale);
        };
        DrawRing(0, Combat.GetHealth(), Combat.GetMaxHealth(), FLinearColor(0.85f, 0.06f, 0.08f), false);
        DrawRing(640, Combat.GetEnergy(), Combat.GetMaxEnergy(),
            Combat.IsEnergyFlashing() ? FLinearColor::Red : FLinearColor(0.05f, 0.65f, 1.f), Combat.IsEnergyFlashing());
        const float Shield = Combat.GetShieldPoints();
        if (Combat.IsCharging())
        {
            const float Y = Shield > 0.f ? -28.f : -14.f;
            Box(140, Y, 476, 7, Panel);
            Box(141, Y + 1, 474 * Combat.GetChargeFraction(), 5, FLinearColor(1.f,.38f,.04f));
        }
        if (Shield > 0.f)
        {
            Box(140, -18, 476, 11, Panel);
            Box(141, -17, 474 * Shield / Combat.GetShieldCapacity(), 9, FLinearColor(0.65f, 0.31f, 0.055f));
        }
        if (Combat.IsOrbiting())
        {
            const float Time = Combat.GetStormElapsed();
            const float Fade = FMath::Min(1.f, (Combat.GetStormDuration() - Time) * 8.f);
            const FVector Center = Combat.GetStormCenter();
            for (int32 Trail = 0; Trail < 9; ++Trail)
            {
                const float Head = Time * 14.f + Trail * 2.4f;
                const float Radius = 600.f + (Trail - 4) * 32.f;
                TArray<FVector2f> Points;
                Points.Reserve(81);
                for (int32 Step = 0; Step <= 80; ++Step)
                {
                    const float Angle = Head - Step * .065f;
                    const float Distance = Radius - Step * 1.5f + 18.f * FMath::Sin(Angle * 3.f);
                    const FVector Point = Center + FVector(Distance * FMath::Cos(Angle),
                        Distance * FMath::Sin(Angle), 45.f * FMath::Sin(Angle + Trail));
                    FVector2D Screen;
                    if (Controller->ProjectWorldLocationToScreen(Point, Screen))
                        Points.Add(FVector2f(Geometry.AbsoluteToLocal(Geometry.LocalToAbsolute(FVector2D::ZeroVector) + Screen)));
                }
                if (Points.Num() < 2) continue;
                const float Width = Trail % 3 == 0 ? 1.f : .45f;
                const auto Stroke = [&](float Thickness, FLinearColor Color)
                {
                    Color.A *= Fade;
                    FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), Points,
                        ESlateDrawEffect::None, Color, true, Thickness * Width * Scale);
                };
                Stroke(32.f, FLinearColor(1.f, .16f, .005f, .14f));
                Stroke(13.f, FLinearColor(1.f, .38f, .01f, .48f));
                Stroke(5.f, FLinearColor(1.f, .74f, .08f, .9f));
                Stroke(2.f, FLinearColor(1.f, .98f, .68f, .95f));
            }
        }
        if (Combat.IsRose() && (Combat.IsStormActive() || Combat.IsUltimateActive() || Combat.GetBlastFade() > 0.f))
        {
            const bool bUltimate = Combat.IsUltimateActive();
            const float Now = Controller->GetWorld()->TimeSeconds;
            const auto Project = [&](FVector Position)
            {
                FVector2D Screen;
                Controller->ProjectWorldLocationToScreen(Position,Screen);
                return FVector2f(Geometry.AbsoluteToLocal(Geometry.LocalToAbsolute(FVector2D::ZeroVector) + Screen));
            };
            const FVector Center = Controller->GetCharacter()->GetMesh()->GetComponentLocation() + FVector(0,0,100);
            const auto DrawGlow = [&](const TArray<FVector2f>& Points,float Alpha)
            {
                FSlateDrawElement::MakeLines(Out,Layer,Geometry.ToPaintGeometry(),Points,ESlateDrawEffect::None,
                    FLinearColor(.4f,.02f,1.f,.35f*Alpha),true,22.f*Scale);
                FSlateDrawElement::MakeLines(Out,Layer,Geometry.ToPaintGeometry(),Points,ESlateDrawEffect::None,
                    FLinearColor(bUltimate ? 1.f : .52f,.06f,1.f,.85f*Alpha),true,6.f*Scale);
                FSlateDrawElement::MakeLines(Out,Layer,Geometry.ToPaintGeometry(),Points,ESlateDrawEffect::None,
                    FLinearColor(1.f,.55f,.95f,Alpha),true,2.f*Scale);
            };
            if (Combat.IsStormActive() || bUltimate)
            {
                for (int32 i=0; i<(bUltimate ? 8 : 4); ++i)
                {
                    TArray<FVector2f> Points;
                    for (int32 j=0; j<=48; ++j)
                    {
                        const float Angle = j*PI/24 + Now*2.f + i;
                        const float Radius = 65.f + 12.f*i + 14.f*FMath::Sin(Angle*5.f+Now*4.f);
                        Points.Add(Project(Center + FVector(Radius*FMath::Cos(Angle),Radius*FMath::Sin(Angle),24.f*FMath::Sin(Angle*3.f))));
                    }
                    DrawGlow(Points,bUltimate ? .8f : .5f);
                }
            }
            if (Combat.GetBlastFade() > 0.f)
            {
                const auto* Mesh = Controller->GetCharacter()->GetMesh();
                for (const TCHAR* Hand : {TEXT("pasted__r_wrist"),TEXT("pasted__l_wrist")})
                {
                    const FVector Start = Mesh->DoesSocketExist(Hand) ? Mesh->GetSocketLocation(Hand) : Center;
                    const FVector2f A = Project(Start), B = Project(Combat.GetBlastEnd());
                    TArray<FVector2f> Points;
                    for (int32 i=0; i<=20; ++i)
                        Points.Add(A+(B-A)*(i/20.f)+FVector2f(0,5.f*FMath::Sin(i*2.f+Now*60.f)));
                    DrawGlow(Points,Combat.GetBlastFade());
                    FSlateDrawElement::MakeLines(Out,Layer+1,Geometry.ToPaintGeometry(),Points,ESlateDrawEffect::None,
                        FLinearColor(.015f,.005f,.02f,Combat.GetBlastFade()),true,1.f*Scale);
                    if (!Combat.IsTwinBlast()) break;
                }
            }
        }
        if (Combat.IsHyper() && Combat.GetArrowFade() > 0.f)
        {
            FVector2D Start;
            if (Controller->ProjectWorldLocationToScreen(Combat.GetArrowOrigin(),Start))
            {
                const FVector2D Offset = Geometry.LocalToAbsolute(FVector2D::ZeroVector);
                for (const FVector& End : Combat.GetArrowEnds())
                {
                    FVector2D Screen;
                    if (!Controller->ProjectWorldLocationToScreen(End,Screen)) continue;
                    const FVector2f A(Geometry.AbsoluteToLocal(Offset+Start));
                    const float Fade = Combat.GetArrowFade();
                    const FVector2f B(Geometry.AbsoluteToLocal(Offset+Screen));
                    const TArray<FVector2f> Trail{FMath::Lerp(A,B,FMath::Max(0.f,.8f-Fade)),FMath::Lerp(A,B,1.f-Fade)};
                    FSlateDrawElement::MakeLines(Out,Layer,Geometry.ToPaintGeometry(),Trail,
                        ESlateDrawEffect::None,FLinearColor(1.f,.025f,.01f,.45f*Fade),true,5.f*Scale);
                    FSlateDrawElement::MakeLines(Out,Layer,Geometry.ToPaintGeometry(),Trail,
                        ESlateDrawEffect::None,FLinearColor(1.f,.85f,.65f,Fade),true,1.6f*Scale);
                }
            }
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
        const AActor* Hovered = CursorHit.GetActor();
        const auto EnemyBar = [&](float Health, float Maximum, const FString& Name, FLinearColor Color, float Opacity, const TArray<FText>* Affixes)
        {
            const float X = 220.f;
            const float Y = (20.f - Origin.Y) / Scale;
            const float Fill = Health / Maximum;
            Box(X, Y, 320, 50, FLinearColor(0.015f, 0.025f, 0.04f, Opacity));
            Box(X + 6, Y + 23, 308, 9, FLinearColor(0.12f, 0.12f, 0.12f, Opacity));
            Box(X + 6, Y + 23, 308 * Fill, 9, FLinearColor(0.85f, 0.06f, 0.08f, Opacity));
            const FString Text = FString::Printf(TEXT("%s    %d / %d"), *Name, FMath::RoundToInt(Health),
                FMath::RoundToInt(Maximum));
            Color.A = Opacity;
            FSlateDrawElement::MakeText(Out, Layer + 2, Rect(X + 8, Y + 3, 304, 20), Text,
                FCoreStyle::GetDefaultFontStyle("Bold", FMath::Max(8, FMath::RoundToInt(11 * Scale))),
                ESlateDrawEffect::None, Color);
            if (Affixes && !Affixes->IsEmpty())
            {
                const FString Description = FText::Join(FText::FromString(TEXT("  ")), *Affixes).ToString();
                FSlateDrawElement::MakeText(Out, Layer + 2, Rect(X + 8, Y + 33, 304, 16), Description,
                    FCoreStyle::GetDefaultFontStyle("Regular", FMath::Max(8, FMath::RoundToInt(9 * Scale))),
                    ESlateDrawEffect::None, Color);
            }
        };
        for (const FDamageNumber& Number : Combat.GetDamageNumbers())
        {
            FVector2D Screen;
            if (!Controller->ProjectWorldLocationToScreen(Number.Location, Screen)) continue;
            const float Age = FMath::Clamp((Controller->GetWorld()->TimeSeconds - Number.Time) / 1.2f, 0.f, 1.f);
            const FVector2D Anchor = Geometry.AbsoluteToLocal(Geometry.LocalToAbsolute(FVector2D::ZeroVector) + Screen);
            const FVector2D Position = Anchor + (Number.Offset - FVector2D(0, 35 + 60 * Age)) * Scale;
            const FString Value = FString::FromInt(FMath::RoundToInt(Number.Damage));
            const float FontSize = Number.bBrutal ? 34.f : Number.bCritical ? 29.f : 21.f;
            const float Alpha = 1.f - FMath::SmoothStep(.45f, 1.f, Age);
            static const auto DamageFace = MakeShared<FCompositeFont>(NAME_None,
                FPaths::EngineContentDir() / TEXT("Slate/Fonts/Roboto-BlackItalic.ttf"),
                EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
            FSlateFontInfo Font(DamageFace, FontSize * Scale);
            Font.OutlineSettings.OutlineSize = 2;
            Font.OutlineSettings.OutlineColor = FLinearColor(0,0,0,Alpha);
            const FVector2D Extent = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Value, Font);
            const FLinearColor Tint = Number.bBrutal ? FLinearColor(1,.013f,.018f) :
                Number.bCritical ? FLinearColor(1,.25f,.005f) : FLinearColor::White;
            FSlateDrawElement::MakeText(Out, Layer + 3, Geometry.ToPaintGeometry(FVector2f(Extent),
                FSlateLayoutTransform(FVector2f(Position - Extent * .5))), Value, Font,
                ESlateDrawEffect::None, Tint.CopyWithNewOpacity(Alpha));
        }
        const AActor* SelectedEnemy = nullptr;
        double NearestDistance = 200.0;
        const auto Consider = [&](const auto& Enemy)
        {
            if (Enemy.IsHidden() || Enemy.GetHealth() <= 0.f || (Hovered && SelectedEnemy == Hovered)) return;
            if (&Enemy == Hovered)
            {
                SelectedEnemy = &Enemy;
                return;
            }
            const double Distance = FVector::Dist2D(Controller->GetPawn()->GetActorLocation(), Enemy.GetActorLocation());
            if (Distance <= NearestDistance)
            {
                NearestDistance = Distance;
                SelectedEnemy = &Enemy;
            }
        };
        if (Controller->GetPawn())
        {
            for (TActorIterator<ATrainingKnight> It(Controller->GetWorld()); It; ++It) Consider(**It);
            for (TActorIterator<ATrainingTarget> It(Controller->GetWorld()); It; ++It) Consider(**It);
        }
        const float Opacity = SelectedEnemy == Hovered ? 1.f : .5f;
        if (const auto* Knight = Cast<ATrainingKnight>(SelectedEnemy))
        {
            const FEnemyTier& Tier = Knight->GetTier();
            EnemyBar(Knight->GetHealth(), Tier.Health, TEXT("Skeleton Knight"), Tier.Color, Opacity, &Knight->GetAffixes());
        }
        else if (const auto* Dummy = Cast<ATrainingTarget>(SelectedEnemy))
        {
            EnemyBar(Dummy->GetHealth(), ATrainingTarget::MaxHealth,
                Dummy->IsPracticeTarget() ? TEXT("Practice • ∞") : TEXT("Dummy"), FLinearColor::White, Opacity, nullptr);
        }
        return Layer + 3;
    }

private:
    TStrongObjectPtr<UTexture2D> HealthArt, QuiverArt, RoseArt;
    FSlateBrush HealthBrush, QuiverBrush, RoseBrush;
    TMap<UTexture2D*, FSlateBrush> Icons;
    TWeakObjectPtr<APortalPlayerController> Controller;
};

TSharedRef<SWidget> CreateHeroHUD(APortalPlayerController* Controller)
{
    return SNew(SHeroHUD).Controller(Controller);
}
