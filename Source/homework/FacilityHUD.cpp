#include "FacilityHUD.h"
#include "FacilityGameMode.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"

namespace FacilityUI
{
    const FLinearColor Ink(0.005f, 0.021f, 0.029f, .93f);
    const FLinearColor Shade(0.001f, 0.009f, 0.012f, .75f);
    const FLinearColor Track(.042f, .11f, .12f);
    const FLinearColor Ivory(1.f, .95f, .81f);
    const FLinearColor Muted(.55f, .73f, .73f);
    const FLinearColor Aqua(.10f, .96f, .86f);
    const FLinearColor Brass(1.f, .59f, .14f);
    const FLinearColor Orange(1.f, .23f, .06f);
    const FLinearColor Ice(.24f, .58f, 1.f);
    const FLinearColor Mint(.23f, 1.f, .65f);
    const FLinearColor Violet(.79f, .39f, 1.f);

    // Координаты в условных единицах. Края остаются привязаны к окну, в том числе в PIE.
    struct FPanel
    {
        AHUD& HUD;
        UCanvas& Surface;
        float Scale;
        float Width;
        float Height;

        void Box(float X, float Y, float W, float H, FLinearColor Color) const
        {
            HUD.DrawRect(Color, X * Scale, Y * Scale, W * Scale, H * Scale);
        }

        // X и Y задают центр строки. Размер шрифта в пунктах.
        void Label(float X, float Y, const FString& Text, float Size, FLinearColor Color, bool bBold = true) const
        {
            const FName Face = bBold ? TEXT("Bold") : TEXT("Regular");
            const FSlateFontInfo Font(UEngine::GetLargeFont(), Size * Scale, Face);
            FCanvasTextItem Item(FVector2D(X * Scale, Y * Scale), FText::FromString(Text), Font, Color);
            Item.bCentreX = Item.bCentreY = true;
            Surface.DrawItem(Item);
        }

        void Gauges(const FFacilityDisplay& D) const
        {
            if (D.HitFlash > 0.f)
            {
                Box(0, 0, Width, Height, FLinearColor(1.f, .04f, .01f, .20f * D.HitFlash));
            }

            const float Fraction = FMath::Clamp(D.Health / FMath::Max(D.MaxHealth, 1.f), 0.f, 1.f);
            const FLinearColor Color = Fraction <= .3f ? Orange : Aqua;
            Box(24, 22, 262, 72, Ink);
            Box(24, 22, 4, 72, Color);
            Box(42, 42, 16, 5, Color);
            Box(47.5f, 36.5f, 5, 16, Color);
            Label(107, 44, TEXT("ЗДОРОВЬЕ"), 10, Muted);
            Label(216, 43, FString::Printf(TEXT("%.0f / %.0f"), D.Health, D.MaxHealth), 15, Ivory);
            Box(42, 65, 226, 11, Track);
            Box(42, 65, 226 * Fraction, 11, Color);

            const float Right = Width - 292;
            Box(Right, 22, 268, 72, Ink);
            Box(Right + 264, 22, 4, 72, Brass);
            Label(Right + 79, 43, FString::Printf(TEXT("ШЛЮЗ  %02d / %02d"), D.Room, D.TotalRooms), 13, Ivory);
            Label(Right + 205, 43, FString::Printf(TEXT("РИСК  %02d"), D.Tier + 1), 11, Brass);
            for (int32 I = 0; I < D.TotalRooms; ++I)
            {
                const float Step = 234.f / D.TotalRooms;
                const FLinearColor Tint = I + 1 == D.Room ? Brass : (I < D.Room ? Aqua : Track);
                Box(Right + 17 + I * Step, 65, Step - 4, 11, Tint);
            }

            float Y = 101;
            auto Effect = [&](float Seconds, const TCHAR* Name, FLinearColor Tint)
            {
                if (Seconds <= 0.f) return;
                Box(24, Y, 262, 31, Ink);
                Box(24, Y, 4, 31, Tint);
                Label(124, Y + 15, Name, 11, Tint);
                Label(249, Y + 15, FString::Printf(TEXT("%.1f с"), Seconds), 11, Ivory);
                Y += 35;
            };
            Effect(D.StasisSeconds, TEXT("Замедление ловушек"), Ice);
            Effect(D.PhaseSeconds, TEXT("Защита от плит"), Mint);
            Effect(D.SludgeSeconds, TEXT("Вязкость"), Violet);
        }

        void Prompts(const FFacilityDisplay& D) const
        {
            const float X = Width * .5f;
            const bool bFinal = D.Room == D.TotalRooms;
            if (bFinal)
            {
                Box(X - 133, 22, 266, 42, Ink);
                Label(X, 43, TEXT("КОСНИТЕСЬ КАМНЯ"), 13, Brass);
            }
            if (D.bAtExits && !bFinal)
            {
                const float Y = Height - 104;
                Box(X - 308, Y, 298, 80, Ink);
                Box(X - 308, Y, 298, 3, Aqua);
                Label(X - 159, Y + 26, TEXT("СЛЕВА   /   ТОТ ЖЕ РИСК"), 13, Aqua);
                Label(X - 159, Y + 55, TEXT("Без лечения"), 12, Ivory, false);
                Box(X + 10, Y, 298, 80, Ink);
                Box(X + 10, Y, 298, 3, Brass);
                Label(X + 159, Y + 26, TEXT("СПРАВА   /   РИСК +1"), 13, Brass);
                Label(X + 159, Y + 55, FString::Printf(TEXT("Аптечка   +%.0f здоровья"), D.HealAmount), 12, Ivory, false);
            }
            else
            {
                const float Y = Height - 41;
                Box(X - 341, Y - 20, 682, 40, Ink);
                auto Key = [&](float Offset, const TCHAR* Button, float W, const TCHAR* Action, float TextWidth)
                {
                    Box(X + Offset, Y - 12, W, 24, Track);
                    Label(X + Offset + W * .5f, Y, Button, 10, Aqua);
                    Label(X + Offset + W + 8 + TextWidth * .5f, Y, Action, 11, Ivory, false);
                };
                Key(-325, TEXT("WASD"), 52, TEXT("Движение"), 72);
                Key(-172, TEXT("Space"), 54, TEXT("Прыжок"), 58);
                Key(-31, TEXT("ЛКМ"), 45, TEXT("Выстрел"), 60);
                Key(103, TEXT("P"), 24, TEXT("Пауза"), 44);
                Key(200, TEXT("R"), 24, TEXT("Новый забег"), 92);
            }
            if (!D.Notice.IsEmpty())
            {
                const float Y = Height - (D.bAtExits && !bFinal ? 137 : 95);
                Box(X - 235, Y - 20, 470, 40, Ink);
                Label(X, Y, D.Notice, FMath::Min(13.f, 500.f / D.Notice.Len()), Ivory);
            }
        }

        void Pause(const FFacilityDisplay& D) const
        {
            const float X = Width * .5f;
            const float Y = Height * .5f;
            Box(0, 0, Width, Height, Shade);
            Box(X - 371, Y - 242, 742, 484, Ink);
            Box(X - 371, Y - 242, 742, 4, Brass);
            Label(X, Y - 203, TEXT("ОЗП    /    ОБЩЕСТВО ЗАЩИТЫ ПЛОТИН"), 11, Brass);
            Label(X, Y - 157, TEXT("ПАУЗА"), 28, Ivory);
            Label(X, Y - 115, TEXT("Пройдите шлюзы и коснитесь камня, чтобы спасти плотину."), 13, Muted, false);

            Box(X - 329, Y - 87, 658, 1, Track);
            auto Row = [&](float Offset, const TCHAR* Icon, FLinearColor Tint, const FString& Description)
            {
                Label(X - 262, Y + Offset, Icon, 12, Tint);
                Label(X + 68, Y + Offset, Description, 12, Ivory, false);
            };
            Row(-60, TEXT("II"), Ice, TEXT("Все движущиеся ловушки замедляются"));
            Row(-28, TEXT("ЩИТ"), Mint, TEXT("Статичные плиты временно безопасны"));
            Row(4, TEXT("X"), Violet, TEXT("Вязкость замедляет движение стажёра"));
            Row(36, TEXT("?"), Brass, TEXT("Случайный полезный или вредный эффект"));
            Row(68, TEXT("+"), Mint, FString::Printf(TEXT("Лечение в шлюзе повышенного риска   +%.0f"), D.HealAmount));
            Box(X - 329, Y + 94, 658, 1, Track);
            Label(X, Y + 120, TEXT("ЛКМ   /   Выстрел по ближайшей ловушке впереди"), 12, Orange);
            Label(X, Y + 148, TEXT("Оранжевые ловушки разрушаются. Стальные с белыми полосами неуязвимы."), 11, Muted, false);
            Label(X, Y + 202, TEXT("[ P ]   ПРОДОЛЖИТЬ           [ R ]   НОВЫЙ ЗАБЕГ"), 13, Aqua);
        }

        void Result(const FFacilityDisplay& D) const
        {
            const float X = Width * .5f;
            const float Y = Height * .5f;
            const FLinearColor Accent = D.bWon ? Aqua : Orange;
            Box(0, 0, Width, Height, Shade);
            Box(X - 312, Y - 190, 624, 380, Ink);
            Box(X - 312, Y - 190, 624, 4, Accent);
            Label(X, Y - 149, FString::Printf(TEXT("ОЗП    /    ЗАБЕГ  %d"), D.Seed), 11, Muted);
            Label(X, Y - 100, D.bWon ? TEXT("ПЛОТИНА СПАСЕНА") : TEXT("ШЛЮЗ ЗАТОПЛЕН"), 26, Accent);
            Label(X, Y - 57, D.bWon ? TEXT("Легендарный камень найден.") : TEXT("Здоровье закончилось."), 13, Ivory, false);
            Box(X - 267, Y - 22, 534, 1, Track);
            Label(X - 178, Y + 24, FString::Printf(TEXT("%02d / %02d"), D.Room, D.TotalRooms), 20, Ivory);
            Label(X, Y + 24, FString::FromInt(D.Destroyed), 20, Ivory);
            Label(X + 178, Y + 24, FString::FromInt(D.Collected), 20, Ivory);
            Label(X - 178, Y + 60, TEXT("ШЛЮЗ"), 10, Muted);
            Label(X, Y + 60, TEXT("РАЗБИТО ЛОВУШЕК"), 10, Muted);
            Label(X + 178, Y + 60, TEXT("ПОДОБРАНО"), 10, Muted);
            Box(X - 267, Y + 98, 534, 1, Track);
            Label(X, Y + 142, TEXT("[ R ]   НОВЫЙ ЗАБЕГ"), 14, Accent);
        }
    };
}

void AFacilityHUD::DrawHUD()
{
    Super::DrawHUD();
    const AFacilityGameMode* Game = GetWorld()->GetAuthGameMode<AFacilityGameMode>();
    if (!Canvas || !Game || Canvas->SizeX <= 0 || Canvas->SizeY <= 0) return;

    const float Scale = FMath::Min(Canvas->SizeX / 1080.f, Canvas->SizeY / 720.f);
    const FacilityUI::FPanel Panel{*this, *Canvas, Scale, Canvas->SizeX / Scale, Canvas->SizeY / Scale};
    const FFacilityDisplay Display = Game->GetDisplay();
    if (Display.bWon || Display.bLost)
    {
        Panel.Result(Display);
    }
    else if (Display.bPaused)
    {
        Panel.Pause(Display);
    }
    else
    {
        Panel.Gauges(Display);
        Panel.Prompts(Display);
    }
}
