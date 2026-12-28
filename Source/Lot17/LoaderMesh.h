#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "Earthworks.h"

namespace Ranch
{
// Matches the material selector on M_Workshop. Keep mixed finishes in one draw.
enum class Surface : uint8 { Painted, Timber, Oak, Concrete, Sod, Lit };

struct Coating
{
    FColor Tint;
    Surface Kind;
    Coating(FColor Color, Surface Type = Surface::Painted) : Tint(Color), Kind(Type) {}
};

// Build each rigid group as a single section. A vertex's alpha controls roughness.
struct Mesh
{
    TArray<FVector> Points, Normals;
    TArray<FVector2D> UV, HalfSize, Finish;
    TArray<FProcMeshTangent> Tangents;
    TArray<FColor> Colors;
    TArray<int32> Triangles;

    void Face(FVector A, FVector B, FVector C, FVector D, Coating Color);
    void Print(FVector A, FVector B, FVector C, FVector D);
    void Box(FVector Center, FVector Size, Coating Color, FRotator Rotation = FRotator::ZeroRotator);
    void Beam(FVector A, FVector B, double Width, double Depth, Coating Color);
    void Tube(FVector A, FVector B, double Radius, Coating Color, int Sides = 12);
    void Send(UProceduralMeshComponent* Target, bool Collision = false) const;
};

void Chassis(Mesh& M);
void Boom(Mesh& M);
void Scoop(Mesh& M);
void Tracks(Mesh& M, double LeftTravel, double RightTravel);
void Rams(Mesh& M, const Loader& State);
void Payload(Mesh& M);
void FallingSoil(Mesh& M, const Loader& State, double Time);
void Yard(Mesh& M, const Loader& State);
}

namespace Staging
{
void Furniture(Ranch::Mesh& M, const FVector& P, bool Dining);
void Pot(Ranch::Mesh& M, FVector P, double R);
}
