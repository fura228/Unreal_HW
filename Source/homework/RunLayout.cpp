#include "RunLayout.h"
#include "Algo/RandomShuffle.h"

FRunLayout FRunLayout::Generate(int32 Seed, int32 Tier, bool bHealing, const FRunRules& Rules)
{
    FRandomStream Random(Seed);
    FRunLayout Room;

    // Один проход на ряд, две соседние полосы на подвижную ловушку.
    // Сначала проверяем вместимость, чтобы заполнение не требовало повторных попыток.
    const int32 MaxRows = FMath::Max(2, Rules.MaxRows);
    const int32 MaxSide = FMath::Max(2, (Rules.MaxLanes - 1) / 2);
    const int32 Sweepers = FMath::Clamp(Rules.BaseSweepers + Tier / FMath::Max(1, Rules.TiersPerSweeper), 1, MaxRows);
    int32 Plates = FMath::Clamp(Rules.BasePlates + Tier * Rules.ExtraPlatesPerTier, 1, 2 * MaxSide * MaxRows - 2 * Sweepers);
    const int32 Cells = Plates + 2 * Sweepers;
    const int32 NeededRows = FMath::Max(Sweepers, FMath::DivideAndRoundUp(Cells, 2 * MaxSide));
    const int32 Rows = Random.RandRange(FMath::Clamp(Rules.MinRows, NeededRows, MaxRows), MaxRows);
    const int32 NeededSide = FMath::Max(2, FMath::DivideAndRoundUp(Cells, 2 * Rows));
    const int32 Center = Random.RandRange(FMath::Clamp(Rules.MinLanes / 2, NeededSide, MaxSide), MaxSide);
    const int32 Lanes = 2 * Center + 1;
    Room.Length = Rules.FirstRowX + (Rows - 1) * Rules.RowSpacing + Rules.EndMargin;
    Room.HalfWidth = Lanes * Rules.LaneSpacing * .5f;

    TArray<int32> RowOrder;
    for (int32 Row = 0; Row < Rows; ++Row)
    {
        RowOrder.Add(Row);
    }
    Algo::RandomShuffle(RowOrder, Random);

    TArray<FVector> PlateSlots;
    TArray<FVector> PickupSlots;
    int32 Previous = Center;
    for (int32 Row = 0; Row < Rows; ++Row)
    {
        const float X = Rules.FirstRowX + Row * Rules.RowSpacing;
        const float GapX = Row == 0 ? (Rules.StartX + X) * .5f : X - Rules.RowSpacing * .5f;

        // Сменить полосу можно на середине промежутка. От стен оставляем по полосе,
        // чтобы с обратной стороны от поворота всегда поместилась вторая часть рельса.
        const bool bRight = Previous == 1 || (Previous < Lanes - 2 && Random.RandRange(0, 1) == 1);
        const int32 Step = bRight ? 1 : -1;
        const int32 Safe = Previous + Step;
        Room.SafeLanes.Add(Safe);

        const bool bMoving = RowOrder[Row] < Sweepers;
        const float Y = (Previous - Center) * Rules.LaneSpacing;
        if (bMoving)
        {
            const float Travel = Rules.LaneSpacing * .5f;
            Room.Placements.Add({EFacilityItem::Sweeper, FVector(X, Y - Step * Travel, 0), Travel, Random.FRand() * UE_TWO_PI});
        }
        else if (Plates > 0)
        {
            Room.Placements.Add({EFacilityItem::Plate, FVector(X, Y, 0)});
            --Plates;
        }

        for (int32 Lane = 0; Lane < Lanes; ++Lane)
        {
            if (Lane == Safe || Lane == Previous)
            {
                continue;
            }

            // Даже неизвестный предмет можно обойти, двигаясь по свободному пути.
            const float LaneY = (Lane - Center) * Rules.LaneSpacing;
            PickupSlots.Add(FVector(GapX, LaneY, 0));
            if (!bMoving || Lane != Previous - Step)
            {
                PlateSlots.Add(FVector(X, LaneY, 0));
            }
        }
        Previous = Safe;
    }

    Algo::RandomShuffle(PlateSlots, Random);
    for (int32 Index = 0; Index < Plates; ++Index)
    {
        Room.Placements.Add({EFacilityItem::Plate, PlateSlots[Index]});
    }

    // В каждой комнате игрок может проверить оба варианта прочности.
    int32 Armored = 0;
    for (FPlacement& Trap : Room.Placements)
    {
        Trap.bArmored = Random.FRand() < Rules.ArmorChance;
        Armored += Trap.bArmored ? 1 : 0;
    }
    if (Armored == 0 || Armored == Room.Placements.Num())
    {
        Room.Placements[Random.RandHelper(Room.Placements.Num())].bArmored = Armored == 0;
    }

    Algo::RandomShuffle(PickupSlots, Random);
    // В первую очередь резервируем место под четыре обязательных вида предметов.
    const int32 Buffs = FMath::Clamp(Rules.BaseBuffs, 2, PickupSlots.Num() - 2);
    const int32 Sludge = FMath::Clamp(Rules.BaseSludge + Tier / FMath::Max(1, Rules.TiersPerSludge), 1, PickupSlots.Num() - Buffs - 1);
    const int32 Mystery = FMath::Clamp(Rules.BaseMystery, 1, PickupSlots.Num() - Buffs - Sludge);
    const int32 Offset = Random.RandRange(0, 1);
    for (int32 Index = 0; Index < Buffs + Sludge + Mystery; ++Index)
    {
        EFacilityItem Kind = Index < Buffs + Sludge ? EFacilityItem::Sludge : EFacilityItem::Mystery;
        if (Index < Buffs)
        {
            Kind = (Index + Offset) % 2 == 0 ? EFacilityItem::Stasis : EFacilityItem::Phase;
        }
        Room.Placements.Add({Kind, PickupSlots[Index]});
    }
    if (bHealing)
    {
        Room.Placements.Add({EFacilityItem::Heal, FVector(Room.Length - Rules.EndMargin * .6f, 0, 0)});
    }
    return Room;
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Math/Box2D.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunLayoutTest, "Homework.Layout",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext |
    EAutomationTestFlags::CommandletContext | EAutomationTestFlags::EngineFilter)

namespace RunLayoutTests
{
    // Проверяем весь путь капсулы, включая поперечные переходы и крайние позиции ловушек.
    static bool IsValidRoom(const FRunLayout& Room, const FRunRules& R, int32 Tier, bool bHealing)
    {
        const int32 Rows = Room.SafeLanes.Num();
        const int32 Lanes = FMath::RoundToInt(2.f * Room.HalfWidth / R.LaneSpacing);
        if (!FMath::IsWithinInclusive(Rows, R.MinRows, R.MaxRows) ||
            !FMath::IsWithinInclusive(Lanes, R.MinLanes, R.MaxLanes) || Lanes % 2 == 0)
        {
            return false;
        }

        TArray<FBox2D> Path;
        FVector2D Last(R.StartX, 0);
        auto WalkTo = [&Path, &Last](FVector2D Next)
        {
            FBox2D Segment(ForceInit);
            Segment += Last;
            Segment += Next;
            Path.Add(Segment.ExpandBy(42.0));
            Last = Next;
        };
        for (int32 Row = 0; Row < Rows; ++Row)
        {
            const float X = R.FirstRowX + Row * R.RowSpacing;
            const float Y = (Room.SafeLanes[Row] - Lanes / 2) * R.LaneSpacing;
            const double Gap = (Last.X + X) * .5;
            if (FMath::Abs(Y - Last.Y) > R.LaneSpacing || FMath::Abs(Y) >= Room.HalfWidth)
            {
                return false;
            }
            WalkTo({Gap, Last.Y});
            WalkTo({Gap, Y});
            WalkTo({X, Y});
        }
        WalkTo({Room.Length - .5 * R.EndMargin, Last.Y});
        WalkTo({Last.X, 0});

        TArray<FBox2D> Occupied;
        const FBox2D Floor({0, -Room.HalfWidth}, {Room.Length, Room.HalfWidth});
        TMap<EFacilityItem, int32> Counts;
        int32 Armored = 0;
        for (const FPlacement& Item : Room.Placements)
        {
            ++Counts.FindOrAdd(Item.Kind);
            Armored += Item.bArmored ? 1 : 0;
            FVector2D Extent(R.PickupRadius, R.PickupRadius);
            if (Item.Kind == EFacilityItem::Plate)
            {
                Extent = {R.PlateHalfDepth, R.PlateHalfWidth};
            }
            else if (Item.Kind == EFacilityItem::Sweeper)
            {
                if (Item.Travel <= 0.f)
                {
                    return false;
                }
                Extent = {R.SweeperRadius, R.SweeperRadius + Item.Travel};
            }
            const FVector2D Center(Item.Location.X, Item.Location.Y);
            const FBox2D Bounds(Center - Extent, Center + Extent);
            auto Touches = [&Bounds](const FBox2D& Other) { return Bounds.Intersect(Other); };
            if (!Floor.IsInside(Bounds) || Occupied.ContainsByPredicate(Touches) ||
                (Item.Kind != EFacilityItem::Heal && Path.ContainsByPredicate(Touches)))
            {
                return false;
            }
            Occupied.Add(Bounds);
        }
        using E = EFacilityItem;
        const int32 Plates = Counts.FindRef(E::Plate);
        const int32 Movers = Counts.FindRef(E::Sweeper);
        return Plates == R.BasePlates + Tier * R.ExtraPlatesPerTier &&
            Movers == R.BaseSweepers + Tier / FMath::Max(1, R.TiersPerSweeper) &&
            Armored > 0 && Armored < Plates + Movers &&
            Counts.Contains(E::Stasis) && Counts.Contains(E::Phase) &&
            Counts.FindRef(E::Sludge) == R.BaseSludge + Tier / FMath::Max(1, R.TiersPerSludge) &&
            Counts.FindRef(E::Mystery) == R.BaseMystery && Counts.FindRef(E::Heal) == int32(bHealing);
    }
}

bool FRunLayoutTest::RunTest(const FString& Parameters)
{
    const UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Facility/DT_RunRules.DT_RunRules"));
    if (!TestNotNull(TEXT("DT_RunRules"), Table))
    {
        return false;
    }
    const FRunRules* Rules = Table->FindRow<FRunRules>(TEXT("Standard"), TEXT("LayoutTest"));
    if (!TestNotNull(TEXT("Standard"), Rules) || !TestTrue(TEXT("Lane spacing"), Rules->LaneSpacing > 0.f))
    {
        return false;
    }

    TSet<int32> Widths;
    TSet<int32> Heights;
    for (int32 Tier = 0; Tier < 10; ++Tier)
    {
        for (int32 Seed = 0; Seed < 256; ++Seed)
        {
            const bool bHealing = Seed % 2 == 1;
            const FRunLayout Room = FRunLayout::Generate(Seed, Tier, bHealing, *Rules);
            if (!RunLayoutTests::IsValidRoom(Room, *Rules, Tier, bHealing))
            {
                AddError(FString::Printf(TEXT("Invalid room, seed %d, tier %d, healing %d"), Seed, Tier, int32(bHealing)));
                return false;
            }
            Widths.Add(FMath::RoundToInt(Room.HalfWidth));
            Heights.Add(Room.SafeLanes.Num());
        }
    }
    TestTrue(TEXT("Variable row count"), Heights.Num() > 1);
    TestTrue(TEXT("Variable lane count"), Widths.Num() > 1);
    return true;
}
#endif
