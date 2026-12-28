#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Lanai.h"
#include "LanaiSite.generated.h"

class UProceduralMeshComponent;
class UAudioComponent;
class USoundWaveProcedural;
class UBoxComponent;
struct FMinimalViewInfo;

UCLASS()
class ALanaiSite : public AActor
{
    GENERATED_BODY()
public:
    ALanaiSite();
    virtual void BeginPlay() override;
    Ranch::Lanai Plan;
    bool Building = false, Crew = false, Overview = false;
    float Progress = 0, Pencil = 0;

    void Select(int Depth);
    void Restore(Ranch::Lanai State, bool Active);
    void Press();
    void Release();
    void ToggleCrew();
    bool Work(float Dt, float Slide);
    void View(FMinimalViewInfo& Out) const;
    FString Prompt() const;
    void StopTool();
    void Sound(Ranch::Job Tool, int Index);
    bool OnLine() const { return FMath::Abs(Pencil)<=1.f; }
    TArray<FVector> Vertices() const;

private:
    UProceduralMeshComponent *Structure, *Tools, *Labels;
    UBoxComponent* Floor;
    TArray<TWeakObjectPtr<AActor>> Plantings;
    TArray<UBoxComponent*> Columns;
    UAudioComponent* Speaker;
    UPROPERTY() TObjectPtr<USoundWaveProcedural> Effect;
    bool Held = false;
    void Rebuild();
    void Animate();
};
