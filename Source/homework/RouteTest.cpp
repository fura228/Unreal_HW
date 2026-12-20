#include "RunLayout.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "FacilityGameMode.h"
#include "FacilityHUD.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSafeRouteTest, "Homework.Route",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

// Сквозное прохождение по свободным полосам. На каждом шаге контроллер получает
// нажатие или отпускание реальной клавиши. Телепортаций, лечения из кода и выстрелов нет.
class FWalkRoute final : public IAutomationLatentCommand
{
    FAutomationTestBase& Test;
    FRandomStream Rooms;
    FRunRules Rules;
    int32 Number = 0;
    int32 Leg = 0;
    FKey Held;
    TArray<FVector2D> Turns;

    void SetKey(APlayerController* PC, FKey Key)
    {
        if (Key == Held) return;
        if (Held.IsValid()) PC->InputKey(FInputKeyEventArgs::CreateSimulated(Held, IE_Released, 0.f));
        Held = Key;
        if (Held.IsValid()) PC->InputKey(FInputKeyEventArgs::CreateSimulated(Held, IE_Pressed, 1.f));
    }

    void Plan(const FFacilityDisplay& D)
    {
        const FRunLayout Layout = FRunLayout::Generate(Rooms.GetUnsignedInt(), D.Tier, D.Room > 1, Rules);
        const int32 Middle = FMath::FloorToInt(Layout.HalfWidth / Rules.LaneSpacing);
        Number = D.Room;
        Turns.Reset();
        Leg = 0;
        float Y = 0;
        float Last = Rules.StartX;
        if (D.Room == 1) Turns.Emplace(Last - 170.f, Y); // проверка S
        for (int32 I=0; I<Layout.SafeLanes.Num(); ++I)
        {
            const float X = Rules.FirstRowX + I * Rules.RowSpacing;
            const float Gap = (Last+X)*.5f;
            Turns.Emplace(Gap,Y);
            Y = (Layout.SafeLanes[I]-Middle) * Rules.LaneSpacing;
            Turns.Emplace(Gap,Y);
            Last = X;
        }
        Turns.Emplace(Last + Rules.EndMargin*.45f,Y);
        Y = Number == D.TotalRooms ? 0.f : Rules.ExitOffset;
        Turns.Emplace(Last + Rules.EndMargin*.45f,Y);
        Turns.Emplace(Layout.Length,Y);
    }
public:
    explicit FWalkRoute(FAutomationTestBase& InTest) : Test(InTest) {}

    virtual bool Update() override
    {
        UWorld* World = nullptr;
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
            if (Context.WorldType == EWorldType::Game) World = Context.World();
        auto* Game = World ? World->GetAuthGameMode<AFacilityGameMode>() : nullptr;
        auto* PC = World ? World->GetFirstPlayerController() : nullptr;
        if (!Game || !PC || !PC->GetPawn() || !World->HasBegunPlay())
        {
            if (GetCurrentRunTime() < 15) return false;
            Test.AddError(TEXT("Run this test in -game on L_Sluice"));
            return true;
        }

        if (Number == 0)
        {
            const auto* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Facility/DT_RunRules.DT_RunRules"));
            const auto* Row = Table ? Table->FindRow<FRunRules>(TEXT("Standard"), TEXT("Route")) : nullptr;
            if (!Test.TestNotNull(TEXT("DT_RunRules.Standard"), Row)) return true;
            Rules = *Row;
            Game->NewRun();
            Rooms.Initialize(Game->GetDisplay().Seed);
            Rooms.RandRange(Rules.MinRooms, Rules.MaxRooms);
        }

        const FFacilityDisplay D = Game->GetDisplay();
        if (D.bWon || D.bLost || D.Health < D.MaxHealth || GetCurrentRunTime() > 210 || World->GetTimeSeconds() > 10000)
        {
            SetKey(PC, EKeys::Invalid);
            Test.AddInfo(FString::Printf(TEXT("WASD seed %d: %d/%d rooms, risk %d, %.0f HP"),
                D.Seed, D.Room, D.TotalRooms, D.Tier+1, D.Health));
            Test.TestTrue(TEXT("Victory by the hardest route at full health"),
                D.bWon && D.Health == D.MaxHealth && D.Tier + 1 == D.TotalRooms);
            Game->NewRun();
            return true;
        }

        if (D.Room != Number) Plan(D);
        const FVector2D Position(PC->GetPawn()->GetActorLocation());
        while (Turns.IsValidIndex(Leg))
        {
            const FVector2D Offset = Turns[Leg] - Position;
            if (FMath::Abs(Offset.X) > 40.)
                SetKey(PC, Offset.X > 0 ? EKeys::W : EKeys::S);
            else if (FMath::Abs(Offset.Y) > 40.)
                SetKey(PC, Offset.Y > 0 ? EKeys::D : EKeys::A);
            else
            {
                ++Leg;
                continue;
            }
            return false;
        }
        SetKey(PC, EKeys::Invalid);
        Test.AddError(TEXT("Goal trigger missed"));
        return true;
    }
};

bool FSafeRouteTest::RunTest(const FString& Parameters)
{
    ADD_LATENT_AUTOMATION_COMMAND(FWalkRoute(*this));
    return true;
}
#endif
