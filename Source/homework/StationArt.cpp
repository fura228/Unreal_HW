#include "StationArt.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Station;

namespace
{
    struct FCoating
    {
        uint32 RGB;
        float Glow = .09f;
        float Metal = .23f;
        float Roughness = .58f;

        FLinearColor Color() const { return FLinearColor::FromSRGBColor(FColor(0xff000000 | RGB)); }
    };

    const FCoating Palette[] = {
        {0x172531}, {0x516975, .12f, .52f}, {0x17616a}, {0xce8841, .10f, .46f},
        {0x697b80}, {0x5d7279}, {0x45535e}, {0x0d7886, .35f, .39f, .13f}, {0xef5215, .28f},
        {0x469fff, 2.2f}, {0x44ffce, 2.f}, {0xc04bff, 2.f}, {0xff9520, 1.45f}, {0x59ff60, 2.f},
        {0xfff3d9, 1.65f}, {0x09d6dd, 1.45f}, {0xff2908, 1.65f}, {0xff9f28, 1.95f}, {0x82c9dc, 1.35f}
    };
    static_assert(UE_ARRAY_COUNT(Palette) == Sky + 1);
}

void FStationArt::Put(EShape Shape, EFinish Paint, FVector Center, FVector Size, FRotator Rotation)
{
    UStaticMesh* Mesh = Room.Shapes[Shape];
    if (!Mesh) return;
    const FBox Bounds = Mesh->GetBoundingBox();
    const FVector Scale = Size / Bounds.GetSize();
    const FVector Origin = Center - Rotation.RotateVector(Bounds.GetCenter() * Scale);
    const int32 Key = int32(Shape) * 100 + int32(Paint);
    Groups.FindOrAdd(Key).Emplace(Rotation, Origin, Scale);
}

void FStationArt::Commit()
{
    for (const auto& Group : Groups)
    {
        const int32 Type = Group.Key / 100;
        const int32 Tint = Group.Key % 100;
        auto& Material = Room.Paint.FindOrAdd(Tint);
        if (!Material)
        {
            const FCoating& Finish = Palette[Tint];
            Material = UMaterialInstanceDynamic::Create(Room.Surface, &Room);
            Material->SetVectorParameterValue(TEXT("Color"), Finish.Color());
            Material->SetScalarParameterValue(TEXT("Glow"), Finish.Glow);
            Material->SetScalarParameterValue(TEXT("Metal"), Finish.Metal);
            Material->SetScalarParameterValue(TEXT("Roughness"), Finish.Roughness);
        }
        auto* Parts = NewObject<UInstancedStaticMeshComponent>(&Owner, NAME_None, RF_Transient | RF_DuplicateTransient);
        Parts->SetupAttachment(Owner.GetRootComponent());
        Parts->SetStaticMesh(Room.Shapes[Type]);
        for (int32 I = 0; I < Parts->GetNumMaterials(); ++I) Parts->SetMaterial(I, Material);
        Parts->SetCanEverAffectNavigation(false);
        Parts->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Parts->SetGenerateOverlapEvents(false);
        Parts->SetCastShadow(Palette[Tint].Glow < 1.f);
        Parts->AddInstances(Group.Value, false, false, false);
        Parts->RegisterComponent();
    }
}

void FStationArt::Light(FVector Center, EFinish Paint, float Radius, float Intensity)
{
    auto* Lamp = NewObject<UPointLightComponent>(&Owner, NAME_None, RF_Transient | RF_DuplicateTransient);
    Lamp->SetupAttachment(Owner.GetRootComponent());
    Lamp->SetRelativeLocation(Center);
    Lamp->SetCastShadows(false);
    Lamp->SetLightColor(Palette[Paint].Color());
    Lamp->SetIntensityUnits(ELightUnits::Candelas);
    Lamp->SetAttenuationRadius(Radius);
    Lamp->SetIntensity(Intensity);
    Lamp->RegisterComponent();
}

void FStationArt::Label(FVector Center, const FString& Text, float Height, float Yaw)
{
    auto* Sign = NewObject<UTextRenderComponent>(&Owner, NAME_None, RF_Transient | RF_DuplicateTransient);
    Sign->SetupAttachment(Owner.GetRootComponent());
    Sign->SetRelativeLocationAndRotation(Center, FRotator(0,Yaw,0));
    Sign->SetHorizontalAlignment(EHTA_Center);
    Sign->SetVerticalAlignment(EVRTA_TextCenter);
    Sign->SetWorldSize(Height);
    Sign->SetText(FText::FromString(Text));
    Sign->SetCastShadow(false);
    Sign->RegisterComponent();
}
