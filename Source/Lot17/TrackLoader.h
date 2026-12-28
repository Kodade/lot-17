#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/HUD.h"
#include "LoaderMesh.h"
#include "TrackLoader.generated.h"

class ARanchWalker;
class ALanaiSite;
class ACottageSite;
class ALakeviewSale;
class UAudioComponent;
class USoundWaveProcedural;
class AShedDemolition;
class UBoxComponent;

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

    UPROPERTY() TObjectPtr<ACottageSite> House;
    Ranch::Loader Rig;
    bool Follow = false;
    bool Preview = false;
    UPROPERTY() TObjectPtr<AShedDemolition> Shed;
    FString Message;
    UPROPERTY() TObjectPtr<ALakeviewSale> Sale;
    UPROPERTY() TObjectPtr<ALanaiSite> Site;

private:
    void FinishHouse();
    void ListHouse();
    void AcceptOffer();
    void Presentation();
    void ToggleBuild();
    void PressTool();
    void ReleaseTool();
    void RepeatWork();
    void Exit();
    void SwitchView();
    void Save();
    void Reload();
    void ResetYard();
    void LineUpDoors();
    void LineUpSide();
    void Park();
    void Position(float X, float Y, float Heading, float ArmAngle, float View);
    void Tell(const FString& Text);
    void UpdateMachine();
    void UpdateGround(bool Walking);
    void EngineAudio();
    void LookAcross(float Amount);
    void LookUp(float Amount);
    UPROPERTY() TObjectPtr<ARanchWalker> Walker;
    UPROPERTY() TObjectPtr<USoundWaveProcedural> Diesel;
    UAudioComponent* Motor;
    UBoxComponent *Frame, *Lip;
    UProceduralMeshComponent *Body, *Arms, *Bucket, *Soil, *Belt, *Hydraulics, *Ground, *Stream;
    Ranch::Mesh Surface;
    float Balance = 0, GroundAge = 0, NoticeTime = 0, ResetTime = 0;
    float Azimuth = 0, Elevation = -21;
    double Phase = 0, Rattle = 0, LeftTravel = 0, RightTravel = 0;
    bool BeltDirty = true, WideView = false;
    // Suspension and pump response follow the rig without moving its cutting edge.
    float CabPitch = 0, CabRoll = 0, LastSpeed = 0, Pump = 0;
    double Whine = 0, Gravel = 0;
    int CrashSample = 0;
    FRandomStream RattleNoise{17};
};

UCLASS()
class ARanchHUD : public AHUD
{
    GENERATED_BODY()
public:
    ARanchHUD();
    virtual void DrawHUD() override;
private:
    UPROPERTY() TMap<FName,TObjectPtr<UTexture2D>> Art;
    UPROPERTY() TObjectPtr<UFont> Faces;
};

#if !UE_BUILD_SHIPPING
void StartHouseTest(ATrackLoader* Machine);
void StartLoaderTest(UWorld* World, ATrackLoader* Machine);
void StartSaleTest(ATrackLoader* Machine);
void StartLanaiTest(ATrackLoader* Machine, bool DeepRun=false);
void StartShedTest(ATrackLoader* Machine);
#endif
