#pragma once

#include "StationRoom.h"

// Только готовые Static Mesh из движка. Размеры задаются в см независимо от масштаба ассета.
namespace Station
{
    enum EShape { Block, Drum, Ring, Boulder, Bevel };
    enum EFinish
    {
        Graphite, Iron, Teal, Brass, Tile, TileAlt, Stone, Water, Orange,
        Ice, Mint, Purple, Gold, Green, White, Aqua, Alarm, Sun, Sky
    };
}

struct FStationArt
{
    AStationRoom& Room;
    AActor& Owner;
    TMap<int32,TArray<FTransform>> Groups;

    FStationArt(AStationRoom& InRoom, AActor& InOwner) : Room(InRoom), Owner(InOwner) {}

    void Put(Station::EShape Shape, Station::EFinish Paint, FVector Center, FVector Size,
             FRotator Rotation = FRotator::ZeroRotator);
    void Box(Station::EFinish Paint, FVector Center, FVector Size, FRotator Rotation = FRotator::ZeroRotator)
    {
        Put(Station::Block, Paint, Center, Size, Rotation);
    }
    void Light(FVector Center, Station::EFinish Paint, float Radius, float Intensity);
    void Label(FVector Center, const FString& Text, float Height, float Yaw = 180);
    void Commit();
};
