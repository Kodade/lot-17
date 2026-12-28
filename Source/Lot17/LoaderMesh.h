#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "Earthworks.h"

namespace Ranch
{
// Build each rigid group as a single section. A vertex's alpha controls roughness.
struct Mesh
{
    TArray<FVector> Points, Normals;
    TArray<FVector2D> UV;
    TArray<FColor> Colors;
    TArray<int32> Triangles;

    void Face(FVector A, FVector B, FVector C, FVector D, FColor Color);
    void Box(FVector Center, FVector Size, FColor Color, FRotator Rotation = FRotator::ZeroRotator);
    void Beam(FVector A, FVector B, double Width, double Depth, FColor Color);
    void Tube(FVector A, FVector B, double Radius, FColor Color, int Sides = 12);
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
