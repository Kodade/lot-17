#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Cottage.h"
#include "CottageSite.generated.h"

class ALanaiSite;
class UProceduralMeshComponent;
class UPointLightComponent;
struct FMinimalViewInfo;

enum class EHouseMode { Drive, Build, Offers, Sold };

UCLASS()
class ACottageSite : public AActor
{
    GENERATED_BODY()
public:
    ACottageSite();
    virtual void BeginPlay() override;
    void PhotographLot();
    void Survey(Ranch::Loader& Rig);
    void Choose(int Slot);
    void Press(ALanaiSite& Audio);
    void Release();
    bool Work(float Seconds,Ranch::Loader& Rig);
    void SwitchView();
    void View(FMinimalViewInfo& Out,bool Inside) const;
    void List();
    void Sell();
    void Reset();
    bool Save(const Ranch::Loader& Rig) const;
    bool Load(Ranch::Loader& Rig);
    FString Prompt() const;
    int ClearRays() const;
    bool Driving() const { return Mode==EHouseMode::Drive; }
    bool HasAlbum() const { return BeforeImage && AfterImage; }
    FVector Entry() const { return GetActorTransform().TransformPosition({-690,-110,115}); }
    static FString RootPath();

    Ranch::Cottage Plan;
    Ranch::Listing Bids;
    EHouseMode Mode = EHouseMode::Drive;
    int Selected = 0;
    float Progress = 0;
    bool Held = false, Album = false;
    int Camera = 0;
    FString Error;
    FGuid Run;
    UPROPERTY() TObjectPtr<UTexture2D> BeforeImage;
    UPROPERTY() TObjectPtr<UTexture2D> AfterImage;

private:
    UProceduralMeshComponent *Body, *Workpiece, *Glazing, *Board, *Rider;
    UPointLightComponent *Light, *TableLight;
    FTransform Corner;
    TArray64<uint8> Before;
    void Rebuild();
    void Animate();
    void ShowPhotos();
};
