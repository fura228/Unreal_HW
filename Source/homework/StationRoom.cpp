#include "StationRoom.h"
#include "StationArt.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

using namespace Station;

AStationRoom::AStationRoom()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Room")));
    Surface = ConstructorHelpers::FObjectFinder<UMaterialInterface>(TEXT("/Game/Facility/M_Station")).Object;
    for (const TCHAR* Path : {
        TEXT("/Engine/BasicShapes/Cube"),
        TEXT("/Engine/BasicShapes/Cylinder"),
        TEXT("/NetworkPredictionExtras/Art/Meshes/SM_Ring_01"),
        TEXT("/PCG/SampleContent/SimpleForest/Meshes/PCG_Boulder_02"),
        TEXT("/NetworkPredictionExtras/Art/Meshes/SM_Cube_02") })
    {
        Shapes.Add(ConstructorHelpers::FObjectFinder<UStaticMesh>(Path).Object);
    }
}

void AStationRoom::PostRegisterAllComponents()
{
    Super::PostRegisterAllComponents();
#if WITH_EDITOR
    // Образец зала виден до Play. Редакторский актор исключён из игры и сборки.
    if (GetWorld() && GetWorld()->WorldType == EWorldType::Editor && Paint.IsEmpty() && !IsRunningCommandlet())
    {
        if (const auto* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Facility/DT_RunRules.DT_RunRules")))
        {
            if (const auto* Row = Table->FindRow<FRunRules>(TEXT("Standard"), TEXT("Preview")))
                BuildShell(FRunLayout::Generate(1, 0, false, *Row), *Row, 1, false);
        }
    }
#endif
}

void AStationRoom::AddBarrier(FVector Center, FVector HalfSize)
{
    auto* Barrier = NewObject<UBoxComponent>(this);
    Barrier->SetupAttachment(GetRootComponent());
    Barrier->SetRelativeLocation(Center);
    Barrier->InitBoxExtent(HalfSize);
    Barrier->SetCollisionProfileName(TEXT("BlockAll"));
    Barrier->SetGenerateOverlapEvents(false);
    Barrier->RegisterComponent();
}

void AStationRoom::Build(const FRunLayout& Layout, const FRunRules& R, int32 Number, bool bLast)
{
    BuildShell(Layout, R, Number, bLast);
    const float L = Layout.Length;
    const float W = Layout.HalfWidth;
    // Пять простых коллайдеров вместо стыков отдельных панелей под ногами.
    AddBarrier({L/2, 0, -50}, {L/2, W, 50});
    AddBarrier({-30, 0, 400}, {30, W, 450});
    AddBarrier({L+30, 0, 400}, {30, W, 450});
    for (float Side : {-1.f, 1.f}) AddBarrier({L/2, Side*(W+20), 400}, {L/2, 20, 450});

    auto Spawn = [&](const FPlacement& Spec)
    {
        auto* Item = GetWorld()->SpawnActor<AStationItem>();
        Item->Setup(*this, Spec, R);
        Items.Add(Item);
    };
    for (const FPlacement& Spec : Layout.Placements) Spawn(Spec);
    if (bLast) Spawn({EFacilityItem::Stone, FVector(L - R.StoneOffset, 0, 0)});
}

void AStationRoom::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Reason == EEndPlayReason::Destroyed)
    {
        for (AStationItem* Item : Items)
            if (IsValid(Item)) Item->Destroy();
    }
    Super::EndPlay(Reason);
}

void AStationRoom::TracePulse(FVector From, FVector To)
{
    FStationArt Beam(*this, *this);
    const FVector Line = To - From;
    Beam.Box(Aqua, (To+From)/2, {Line.Size(), 4, 4}, Line.Rotation());
    Beam.Put(Ring, White, To, {50,50,5}, FRotationMatrix::MakeFromZ(Line).Rotator());
    // Отдельные группы нужны только на время вспышки.
    TArray<USceneComponent*> Old;
    GetRootComponent()->GetChildrenComponents(false, Old);
    Beam.Commit();
    for (USceneComponent* Child : GetRootComponent()->GetAttachChildren())
    {
        if (Old.Contains(Child)) continue;
        FTimerHandle Flash;
        GetWorldTimerManager().SetTimer(Flash, FTimerDelegate::CreateWeakLambda(Child, [Child]()
        {
            Child->DestroyComponent();
        }), .105f, false);
    }
}

void AStationRoom::BuildShell(const FRunLayout& Layout, const FRunRules& R, int32 Number, bool bLast)
{
    FStationArt A(*this, *this);
    const float L = Layout.Length;
    const float W = Layout.HalfWidth;
    const float Mid = L/2;
    const int32 Lanes = FMath::RoundToInt(2*W/R.LaneSpacing);
    const int32 Bays = Layout.SafeLanes.Num()+3;
    const float Step = L/Bays;

    // Плиты мостика, швы, центральная разметка и направляющие подвижных роторов.
    A.Box(Graphite, {Mid,0,-34}, {L, 2*W+40, 61});
    for (int32 I=0; I<Bays*2; ++I)
    {
        const float X = (I+.5f)*Step/2;
        for (int32 J=0; J<Lanes; ++J)
        {
            const float Y = (J-Lanes/2)*R.LaneSpacing;
            A.Box(((I+J*2+Number)%5 == 0) ? TileAlt : Tile, {X,Y,-3}, {Step/2-2,R.LaneSpacing-2,6});
            for (float Side : {-1.f,1.f})
                A.Box(Iron, {X-Step/4+15,Y+Side*(R.LaneSpacing/2-14),.2}, {16,6,.45});
        }
    }
    for (const FPlacement& Spec : Layout.Placements)
    {
        if (Spec.Kind != EFacilityItem::Sweeper) continue;
        const FVector C = Spec.Location;
        const float Span = 2*Spec.Travel + R.SweeperRadius*2;
        A.Box(Graphite, C+FVector(0,0,.7), {45,Span,1});
        A.Box(Orange, C+FVector(0,0,1.3), {6,Span,1});
        for (float Side : {-1.f,1.f})
            A.Box(Alarm, C+FVector(0,Side*(Span/2-7),2), {78,9,3});
    }

    // Два водосброса вдоль зала. Между опорами чередуются окна и напорные трубы.
    A.Box(Water, {Mid,0,-172}, {L+600,2*W+2100,10});
    A.Box(Sky, {Mid,0,2700}, {18000,18000,50});
    for (float S : {-1.f,1.f})
    {
        const EFinish Lamp = Number%3==0 ? Sun : Aqua;
        A.Box(Teal, {Mid,S*(W+820),520}, {L+600,100,1750});
        A.Box(Sky, {Mid,S*(W+755),695}, {L,20,840});
        A.Box(Brass, {Mid,S*(W-26),.65}, {L,10,1});
        A.Box(Graphite, {Mid,S*(W+7),8}, {L,35,20});
        A.Box(Brass, {Mid,S*(W+5),105}, {L,12,10});
        A.Box(Iron, {Mid,S*(W+5),59}, {L,7,5});
        for (int32 I=0; I<=Bays; ++I)
        {
            const float X=I*Step;
            A.Box(Graphite, {X,S*(W+5),53}, {18,20,106});
            A.Box(Lamp, {X,S*(W-6),77}, {11,3,33});
            A.Box(Stone, {X,S*(W+463),540}, {160,490,1540});
            A.Box(Teal, {X,S*(W+225),565}, {125,45,1380});
            A.Box(Brass, {X,S*(W+191),405}, {143,27,40});
            A.Box(Graphite, {X,S*(W+196),680}, {50,28,445});
            A.Box(Lamp, {X,S*(W+178),684}, {17,13,402});
            A.Put(Drum, Iron, {X+90,S*(W+350),440}, {82,82,1300});
            for (float Z : {60.f,385.f,710.f,1035.f})
                A.Put(Drum, Brass, {X+90,S*(W+350),Z}, {103,103,30});
            if (I==Bays) continue;
            const float Panel=X+Step/2;
            A.Box(Iron, {Panel,S*(W+5),54}, {10,12,100});
            A.Box(White, {Panel,S*(W-3),102}, {Step*.4,5,4});
            for (float Z : {130.f,250.f})
                A.Put(Drum, Z>200 ? Teal : Brass, {Panel,S*(W+550),Z}, {98,98,Step}, {90,0,0});
            for (int32 J=0; J<4; ++J)
                A.Box(Iron, {Panel+(J-1.5)*Step*.2,S*(W+718),690}, {14,29,850});
            if (I%2==0) A.Light({Panel,S*(W+80),265},Lamp,730,73);
        }
    }

    // Вход позади игрока заперт. Номер на торце позволяет отличить каждый новый шлюз.
    A.Box(Stone, {-70,0,615}, {120,W*2+1800,1600});
    A.Box(Graphite, {-5,0,205}, {15,454,415});
    for (int32 I=0; I<10; ++I) A.Box(Iron, {6,0,I*39.+20}, {7,403,34});
    for (int S : {-1,1}) A.Box(Alarm, {12,0,207}, {8,430,10}, {0,0, S*42.});
    A.Box(Stone, {L+95,0,575}, {145,W*2+1800,1600});
    A.Box(Teal, {L+12,0,480}, {18,W*2+100,1040});
    A.Box(Graphite, {L+2,0,212}, {12,W*2,435});
    A.Box(Brass, {L-7,0,460}, {22,W*2+50,21});
    A.Put(Drum, Graphite, {L-16,0,713}, {458,458,28},{90,0,0});
    A.Put(Ring, Brass, {L-35,0,713}, {462,462,14},{90,0,0});
    A.Label({L-39,0,708},FString::Printf(TEXT("%02d"),Number),254);
    for (float S : {-1.f,1.f})
    {
        for (int32 I=0; I<3; ++I)
            A.Box(I==0 ? White : Brass, {L-16,S*(W/2+57),763-I*43.}, {23,W-400-I*60.,15});
        A.Box(Iron, {L-24,S*(W-31),600}, {103,135,1250});
        A.Box(Sun, {L-79,S*(W-31),540}, {12,25,885});
        if (bLast) continue;
        const EFinish Glow = S<0 ? Aqua : Sun;
        const float Y = S*R.ExitOffset;
        const float Width = R.ExitRadius*2;
        A.Box(Teal, {L-6,Y,177}, {30,Width+64,354});
        A.Box(Stone, {L-23,Y,164}, {13,Width,328});
        for (int32 I=0; I<8; ++I) A.Box(Iron, {L-30,Y,20+40.*I}, {6,Width,32});
        for (float Sign : {-1.f,1.f})
        {
            A.Box(Glow, {L-39,Y+Sign*Width/2,166}, {16,16,334});
            A.Box(Glow, {L-108,Y+Sign*Width/2,1.5}, {210,10,3});
        }
        A.Box(Glow, {L-39,Y,329}, {17,Width,15});
        A.Put(Drum, Graphite, {L-47,Y,206}, {149,149,9}, {90,0,0});
        A.Put(Ring, Glow, {L-54,Y,206}, {148,148,5}, {90,0,0});
        if (S>0)
        {
            A.Box(Glow, {L-60,Y,206}, {8,81,22});
            A.Box(Glow, {L-60,Y,206}, {8,22,81});
        }
        else
        {
            for (int K : {-1,1}) A.Box(Glow, {L-60,Y,206+K*17.}, {8,83,13});
        }
        A.Light({L-169,Y,159}, Glow, 590, 38);
        for (int K=0; K<3; ++K)
            for (int D : {-1,1})
                A.Box(Glow, {L-115-K*75.,Y+D*46,1.2}, {13,105,1}, {0.,D*27.,0.});
    }
    A.Commit();
}
