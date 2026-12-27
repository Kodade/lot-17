#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/HUD.h"
#include "LoaderMesh.h"
#include "TrackLoader.generated.h"

class ARanchWalker;
class UAudioComponent;
class USoundWaveProcedural;

UCLASS()
class ATrackLoader : public APawn
{
    GENERATED_BODY()
public:
    ATrackLoader();
    virtual void BeginPlay() override;
    virtual void Tick(float Seconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    virtual void CalcCamera(float Seconds, FMinimalViewInfo& Out) override;
    void Enter(ARanchWalker* Player);

    Ranch::Loader Rig;
    bool Follow = false;
    FString Message;

private:
    void Exit();
    void SwitchView();
    void Save();
    void Reload();
    void ResetYard();
    void Tell(const FString& Text);
    void UpdateMachine();
    void UpdateGround(bool Walking);
    void EngineAudio();
    void LookAcross(float Amount);
    void LookUp(float Amount);
    UPROPERTY() TObjectPtr<ARanchWalker> Walker;
    UPROPERTY() TObjectPtr<USoundWaveProcedural> Diesel;
    UAudioComponent* Motor;
    UProceduralMeshComponent *Body, *Arms, *Bucket, *Soil, *Belt, *Hydraulics, *Ground, *Stream;
    Ranch::Mesh Surface;
    float Balance = 0, GroundAge = 0, NoticeTime = 0, ResetTime = 0;
    float Azimuth = 0, Elevation = -21;
    double Phase = 0, Rattle = 0, LeftTravel = 0, RightTravel = 0;
    bool BeltDirty = true;
};

UCLASS()
class ARanchHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};

#if !UE_BUILD_SHIPPING
void StartLoaderTest(UWorld* World, ATrackLoader* Machine);
#endif
