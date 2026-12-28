#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Flip.h"
#include "LakeviewSale.generated.h"

class UProceduralMeshComponent;
class UStaticMeshComponent;
class UMaterialInterface;
class UBoxComponent;
struct FMinimalViewInfo;

enum class EMarket { Closed, Finish, Offers, Sold };

struct FClosing
{
    FGuid Id;
    Ranch::Finishes Choices;
    int Depth = 0, Buyer = 0, Rays = 0;
    Ranch::Listing Price;
};

UCLASS()
class ALakeviewSale : public AActor
{
    GENERATED_BODY()
public:
    ALakeviewSale();
    virtual void BeginPlay() override;
    void Start(const FTransform& Camera);
    void Open(const Ranch::Lanai& Plan);
    void Restore(const FGuid& Id, Ranch::Finishes Picks, Ranch::Lanai& Plan);
    void Choose(int Slot);
    void List();
    void Accept();
    void View(FMinimalViewInfo& Out) const;
    void Reset();
    bool Active() const { return Mode!=EMarket::Closed; }
    bool Sold() const { return Mode==EMarket::Sold; }
    bool HasAlbum() const { return BeforeImage && AfterImage; }
    int ClearRays() const;
    FString Folder() const;
    static FString AlbumRoot();
    static bool Photo(AActor* Owner, const FTransform& Camera, TArray64<uint8>& Bytes, float Exposure = .65f);
    static bool ReadClosing(const FGuid& Id, FClosing& Record);

    EMarket Mode = EMarket::Closed;
    FGuid Run;
    FClosing Latest;
    Ranch::Finishes Picks;
    Ranch::Listing Price;
    Ranch::Lanai Built;
    int Selected = 0;
    bool CloseView = false, Album = false;
    FString Error;
    UPROPERTY() TObjectPtr<UTexture2D> BeforeImage;
    UPROPERTY() TObjectPtr<UTexture2D> AfterImage;

private:
    UProceduralMeshComponent *Yard, *Sign, *Rider;
    UBoxComponent *Table, *Seat;
    UPROPERTY() TMap<TObjectPtr<UStaticMeshComponent>,TObjectPtr<UMaterialInterface>> Walls;
    UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> Colors;
    TArray<TWeakObjectPtr<AActor>> OldYard;
    FTransform Door;
    TArray64<uint8> Before;
    void Refresh();
    void DressYard();
    void ShowRecord(const FClosing& Record);
};
