#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShedDemolition.generated.h"

class UBoxComponent;
class UMaterialInterface;
class UProceduralMeshComponent;

// The intact level stays untouched. Only the tagged shed swaps to rigid sections.
UCLASS()
class AShedDemolition : public AActor
{
    GENERATED_BODY()
public:
    AShedDemolition();
    virtual void BeginPlay() override;
    virtual void Tick(float Seconds) override;
    bool Strike(UBoxComponent* Tool, FVector Velocity);
    bool IsDown() const { return Broken; }
    bool CanSave() const;
    void Snapshot(TArray<FTransform>& Poses) const;
    void HaulAway();
    void Restore(const TArray<FTransform>& Poses);
    int PieceCount() const { return Pieces.Num(); }
    FVector Impact;
    FTransform Doorway;
    bool HasDoorway = false;

private:
    struct FSection
    {
        UBoxComponent* Body;
        FTransform Home;
        float Delay = 0;
        bool Released = false;
    };
    TArray<FSection> Pieces;
    TArray<TWeakObjectPtr<AActor>> Original;
    UPROPERTY() TObjectPtr<UMaterialInterface> Finish;
    UProceduralMeshComponent* Fragments;
    FVector Direction;
    float Age = 0, Force = 0;
    bool Broken = false;

    void SetBroken(bool Value);
    void BuildSections();
    void Release(FSection& Section, int Index);
    void Scatter();
};
