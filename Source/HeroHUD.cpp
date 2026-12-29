#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"

class SHeroHUD final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SHeroHUD) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&)
    {
        SetVisibility(EVisibility::HitTestInvisible);
    }

    virtual FVector2D ComputeDesiredSize(float) const override
    {
        return FVector2D(760, 100);
    }

    virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
        FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
    {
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
        Box(10, 55, 106, 12, FLinearColor(0.85f, 0.06f, 0.08f));
        const TCHAR* Keys[] = {TEXT("LMB"), TEXT("A"), TEXT("S"), TEXT("D"), TEXT("F"), TEXT("G"), TEXT("H"), TEXT("RMB")};
        for (int32 Index = 0; Index < 8; ++Index)
        {
            const float X = 140 + Index * 60;
            Box(X, 18, 56, 60, Panel);
            Label(X + 5, 55, Keys[Index]);
        }
        Box(632, 18, 128, 60, Panel);
        Label(644, 39, TEXT("Energy"));
        TArray<FVector2f> Ring;
        for (int32 Index = 0; Index <= 64; ++Index)
        {
            const float Angle = Index * 2 * PI / 64;
            Ring.Add(FVector2f(23 + 20 * FMath::Cos(Angle), 23 + 20 * FMath::Sin(Angle)) * Scale);
        }
        FSlateDrawElement::MakeLines(Out, Layer + 1, Rect(704,25,46,46), MoveTemp(Ring),
            ESlateDrawEffect::None, FLinearColor(0.05f, 0.65f, 1.f), true, 5 * Scale);
        return Layer + 2;
    }
};

TSharedRef<SWidget> CreateHeroHUD()
{
    return SNew(SHeroHUD);
}
