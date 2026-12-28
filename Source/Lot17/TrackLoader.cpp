#include "TrackLoader.h"
#include "RanchWalker.h"
#include "LanaiSite.h"
#include "CottageSite.h"
#include "LakeviewSale.h"
#include "ShedDemolition.h"
#include "Camera/CameraTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/InputComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Sound/SoundWaveProcedural.h"
#include "UObject/ConstructorHelpers.h"

ATrackLoader::ATrackLoader()
{
    PrimaryActorTick.bCanEverTick = true;
    // BeginPlay positions the rig from the yard state, away from the map origin.
    SpawnCollisionHandlingMethod = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Origin"));
    auto Hull = [&](const TCHAR* Name, FVector Center, FVector Extent) {
        auto* Box = CreateDefaultSubobject<UBoxComponent>(Name);
        Box->SetupAttachment(RootComponent);
        Box->SetRelativeLocation(Center);
        Box->InitBoxExtent(Extent);
        Box->SetCollisionProfileName(TEXT("BlockAllDynamic"));
        return Box;
    };
    Frame = Hull(TEXT("Frame"),{-9,0,99},{121,87,98});
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Paint(TEXT("/Game/Lot17/Surfaces/M_Equipment"));
    auto Part = [&](const TCHAR* Name) {
        auto* P = CreateDefaultSubobject<UProceduralMeshComponent>(Name);
        P->SetupAttachment(RootComponent);
        P->SetMaterial(0,Paint.Object);
        P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        return P;
    };
    Body = Part(TEXT("Cab"));
    Arms = Part(TEXT("Lift"));
    Bucket = Part(TEXT("Cutting edge"));
    Soil = Part(TEXT("Payload"));
    Soil->SetupAttachment(Bucket);
    Lip = Hull(TEXT("Attachment"),{46,0,8},{48,96,27});
    Lip->SetupAttachment(Bucket);
    Belt = Part(TEXT("Shoes"));
    Hydraulics = Part(TEXT("Cylinders"));
    Stream = Part(TEXT("Discharge"));
    Ground = Part(TEXT("Work area"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Sand(TEXT("/Game/Lot17/Surfaces/M_Earth"));
    Ground->SetMaterial(0,Sand.Object);
    Ground->SetAbsolute(true,true,true);
    Ground->SetCollisionProfileName(TEXT("BlockAll"));
    Ground->SetCastShadow(true);
    Motor = CreateDefaultSubobject<UAudioComponent>(TEXT("Engine"));
    Motor->SetupAttachment(RootComponent);
    Motor->bAutoActivate = false;
}

void ATrackLoader::BeginPlay()
{
    Super::BeginPlay();
    if (GetWorld()->GetMapName().EndsWith(TEXT("CypressPoint")))
        House = GetWorld()->SpawnActor<ACottageSite>();
    else
    {
        Sale = GetWorld()->SpawnActor<ALakeviewSale>();
        Shed = GetWorld()->SpawnActor<AShedDemolition>();
    }
    Site = GetWorld()->SpawnActor<ALanaiSite>();
    auto Build = [](auto Make, UProceduralMeshComponent* Target) {
        Ranch::Mesh Geometry;
        Make(Geometry);
        Geometry.Send(Target);
    };
    Build(Ranch::Chassis,Body);
    Build(Ranch::Boom,Arms);
    Build(Ranch::Scoop,Bucket);
    Build(Ranch::Payload,Soil);
    UpdateMachine();
    UpdateGround(true);
    Diesel = NewObject<USoundWaveProcedural>(this);
    Diesel->SetSampleRate(24000);
    Diesel->NumChannels = 1;
    Diesel->Duration = INDEFINITELY_LOOPING_DURATION;
    Diesel->bLooping = false;
    Motor->SetSound(Diesel);
    SetActorTickEnabled(false);
}

void ATrackLoader::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    for (const TCHAR* Axis : {TEXT("Forward"), TEXT("Strafe"), TEXT("Boom"), TEXT("Tilt"), TEXT("DigPosition")})
        Input->BindAxis(Axis);
    Input->BindAxis("LookX",this,&ATrackLoader::LookAcross);
    Input->BindAxis("LookY",this,&ATrackLoader::LookUp);
    Input->BindAction("Operate",IE_Pressed,this,&ATrackLoader::Exit);
    Input->BindAction("View",IE_Pressed,this,&ATrackLoader::SwitchView);
    Input->BindAction("SaveYard",IE_Pressed,this,&ATrackLoader::Save);
    Input->BindAction("LoadYard",IE_Pressed,this,&ATrackLoader::Reload);
    Input->BindAction("ResetYard",IE_Pressed,this,&ATrackLoader::ResetYard);
    Input->BindAction("FaceDoors",IE_Pressed,this,&ATrackLoader::LineUpDoors);
    Input->BindAction("FaceSide",IE_Pressed,this,&ATrackLoader::LineUpSide);
    Input->BindAction("Park",IE_Pressed,this,&ATrackLoader::Park);
    Input->BindAxis("Doorway");
    Input->BindAxis("PhotoAlbum");
    Input->BindAction("FinishHouse",IE_Pressed,this,&ATrackLoader::FinishHouse);
    Input->BindAction("ListHouse",IE_Pressed,this,&ATrackLoader::ListHouse);
    Input->BindAction("TakeOffer",IE_Pressed,this,&ATrackLoader::AcceptOffer);
    Input->BindAction("BuildLanai",IE_Pressed,this,&ATrackLoader::ToggleBuild);
    Input->BindAction("Work",IE_Pressed,this,&ATrackLoader::PressTool);
    Input->BindAction("Work",IE_Released,this,&ATrackLoader::ReleaseTool);
    Input->BindAction("Crew",IE_Pressed,this,&ATrackLoader::RepeatWork);
}

void ATrackLoader::Presentation()
{
    if (House)
    {
        // Park the machine off site. Keep the graded soil under the house.
        TInlineComponentArray<UProceduralMeshComponent*> Parts(this);
        for (auto* Part : Parts)
            Part->SetHiddenInGame(Part==Ground ? House->Plan.Done() : !House->Driving());
        SetActorEnableCollision(House->Driving());
        if (!House->Driving()) Motor->Stop();
        else if (!Motor->IsPlaying()) Motor->Play();
        return;
    }
    const bool Showing = Sale->Active();
    SetActorHiddenInGame(Showing);
    SetActorEnableCollision(!Showing);
    if (Showing) Motor->Stop();
}

void ATrackLoader::FinishHouse()
{
    if (House) { if (House->Mode==EHouseMode::Offers) House->List(); return; }
    if (Site->Plan.Next()!=Ranch::Job::Enjoy || Sale->Sold()) return;
    if (!Site->Building) ToggleBuild();
    Message.Reset();
    Sale->Open(Site->Plan);
    Presentation();
}

void ATrackLoader::ListHouse()
{
    if (House) { if (House->Mode==EHouseMode::Build) House->List(); return; }
    if (Sale->Active()) Sale->List();
}

void ATrackLoader::AcceptOffer()
{
    if (House) { if (!Preview) House->Sell(); return; }
    if (!Sale->Album && !Preview) Sale->Accept();
}

void ATrackLoader::ToggleBuild()
{
    if (House)
    {
        House->Survey(Rig);
        Presentation();
        Message.Reset();
        return;
    }
    if (Sale->Active()) return;
    if (!Shed->IsDown() || !Shed->CanSave())
    {
        Tell(TEXT("Take down the shed and let the pieces settle"));
        return;
    }
    if (!Site->Building) Park();
    Message.Reset();
    Site->Restore(Site->Plan,!Site->Building);
    if (Site->Building) Motor->Stop();
    else Motor->Play();
}

void ATrackLoader::PressTool()
{
    if (House) { if (!Preview) House->Press(*Site); return; }
    if (Site->Building && !Preview) Site->Press();
}

void ATrackLoader::ReleaseTool()
{
    if (House)
    {
        if (House->Held) Site->StopTool();
        House->Release();
        return;
    }
    Site->Release();
}

void ATrackLoader::RepeatWork()
{
    if (Site->Building) Site->ToggleCrew();
}

void ATrackLoader::Position(float X, float Y, float Heading, float ArmAngle, float View)
{
    CabPitch = CabRoll = LastSpeed = 0;
    Rig.X = X;
    Rig.Y = Y;
    Rig.Yaw = Heading;
    Rig.Speed = Rig.Spin = Rig.Curl = 0;
    Rig.Lift = ArmAngle;
    Rig.Pose();
    Follow = true;
    Azimuth = View;
    Elevation = -17;
    UpdateMachine();
}

void ATrackLoader::LineUpDoors()
{
    if (House) { House->Choose(0); return; }
    if (Sale->Active()) { Sale->Choose(0); return; }
    if (Site->Building) { Site->Select(Ranch::Lanai::Compact); return; }
    if (Rig.LanaiDepth) { Tell(TEXT("Lanai in place. Use B to inspect it.")); return; }
    WideView = true;
    Position(232,0,0,10,-102);
    Tell(TEXT("Double doors     /     W to drive"));
}

void ATrackLoader::LineUpSide()
{
    if (House) { House->Choose(1); return; }
    if (Sale->Active()) { Sale->Choose(1); return; }
    if (Site->Building) { Site->Select(Ranch::Lanai::Deep); return; }
    if (Rig.LanaiDepth) { Tell(TEXT("Lanai in place. Use B to inspect it.")); return; }
    WideView = true;
    Position(715,880,-90,8,-66);
    Tell(TEXT("Side wall     /     W to drive"));
}

void ATrackLoader::Park()
{
    if (House && !House->Driving()) { House->Choose(2); return; }
    if (Sale && Sale->Active()) { Sale->Choose(2); return; }
    if (Site->Building) return;
    WideView = false;
    Position(430,800,0,0,-56);
    Tell(House ? TEXT("Lined up with the mound") : TEXT("Parked     /     Hold V for the doorway"));
}

void ATrackLoader::Enter(ARanchWalker* Player)
{
    AController* Driver = Player->GetController();
    if (Walker || !Driver)
        return;
    Walker = Player;
    Player->Visiting = false;
    Preview = false;
    WideView = false;
    Player->GetCharacterMovement()->DisableMovement();
    Player->SetActorEnableCollision(false);
    Player->SetActorHiddenInGame(true);
    Driver->Possess(this);
    if (House) House->PhotographLot();
    if (Shed && Shed->HasDoorway && !Shed->IsDown()) Sale->Start(Shed->Doorway);
    Follow = false;
    Azimuth = 0;
    Elevation = -21;
    UpdateGround(false);
    EngineAudio();
    if (!Site->Building && (!House || House->Driving())) Motor->Play();
    SetActorTickEnabled(true);
}

void ATrackLoader::Exit()
{
    if (!Controller || !Walker)
        return;
    if ((Sale && Sale->Active()) || (House && !House->Driving()))
    {
        if (House) ReleaseTool();
        const FVector Entry = House ? House->Entry() : FVector(120,0,118);
        const FRotator Facing = House ? House->GetActorRotation() : FRotator::ZeroRotator;
        if (!Walker->TeleportTo(Entry,Facing,true,true)) return;
        Walker->SetActorRotation(Facing);
        Controller->SetControlRotation(Facing);
        Walker->Visiting = true;
        Walker->SetActorEnableCollision(true);
        Walker->SetActorHiddenInGame(false);
        Walker->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        Controller->Possess(Walker);
        Walker = nullptr;
        SetActorTickEnabled(false);
        return;
    }
    if (Site->Building) ToggleBuild();
    Rig.Speed = Rig.Spin = 0;
    UpdateGround(true);
    // Try the other side if a wall or loose debris blocks the first exit.
    const FVector Side = FRotator(0,Rig.Yaw,0).RotateVector({0.,-160.,0.});
    for (int Sign : {1,-1})
    {
        FVector P = GetActorLocation() + Side*Sign;
        P.Z = 100 + Rig.Height(P.X,P.Y);
        Walker->SetActorEnableCollision(true);
        if (!Walker->TeleportTo(P,FRotator(0,Rig.Yaw+90*Sign,0)))
        {
            Walker->SetActorEnableCollision(false);
            continue;
        }
        Walker->SetActorHiddenInGame(false);
        Walker->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        Controller->Possess(Walker);
        Walker = nullptr;
        Motor->Stop();
        Diesel->ResetAudio();
        SetActorTickEnabled(false);
        return;
    }
    UpdateGround(false);
    Tell(TEXT("Move to a clear spot to exit"));
}

void ATrackLoader::SwitchView()
{
    GetWorld()->GetFirstPlayerController()->PlayerCameraManager->SetGameCameraCutThisFrame();
    if (House && !House->Driving()) { House->SwitchView(); return; }
    if (Sale && Sale->Active()) { Sale->CloseView = !Sale->CloseView; return; }
    if (Site->Building) { Site->Overview = !Site->Overview; return; }
    WideView = false;
    Follow = !Follow;
    Azimuth = Follow ? -56 : 0;
    Elevation = Follow ? -19 : -21;
}

void ATrackLoader::LookAcross(float Amount)
{
    Azimuth = FRotator::NormalizeAxis(Azimuth + Amount*(Follow ? .24f : .17f));
    if (!Follow)
        Azimuth = FMath::Clamp(Azimuth,-106.f,106.f);
}

void ATrackLoader::LookUp(float Amount)
{
    Elevation = FMath::Clamp(Elevation - Amount*(Follow ? .24f : .17f),-65.f,Follow ? -4.f : 50.f);
}

void ATrackLoader::CalcCamera(float Seconds, FMinimalViewInfo& Out)
{
    if (House && !House->Driving()) { House->View(Out,Preview); return; }
    if (Preview && Shed && Shed->HasDoorway)
    {
        Out.Location = Shed->Doorway.GetLocation();
        Out.Rotation = Shed->Doorway.Rotator();
        Out.FOV = 85;
        return;
    }
    if (Sale && Sale->Active())
    {
        Sale->View(Out);
        return;
    }
    if (Site && Site->Building)
    {
        Site->View(Out);
        return;
    }
    if (!Follow)
    {
        Out.Location = GetActorTransform().TransformPosition({34-CabPitch,CabRoll,176});
        Out.Rotation = (GetActorQuat()*FRotator(Elevation+CabPitch,Azimuth,CabRoll).Quaternion()).Rotator();
        Out.FOV = 98;
        return;
    }
    const FVector Center = GetActorTransform().TransformPosition(WideView ? FVector(177,0,118) : FVector(57,0,95));
    Out.Rotation = FRotator(Elevation,Rig.Yaw+Azimuth,0);
    Out.Location = Center - Out.Rotation.Vector()*(WideView ? 805 : 610);
    FHitResult Hit;
    if (GetWorld()->SweepSingleByChannel(Hit,Center,Out.Location,FQuat::Identity,ECC_Camera,
        FCollisionShape::MakeSphere(15),FCollisionQueryParams(SCENE_QUERY_STAT(LoaderView),false,this)))
        Out.Location = Hit.Location;
    Out.FOV = 70;
}

void ATrackLoader::UpdateGround(bool Walking)
{
    Ground->SetCollisionEnabled(Walking ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
    Ranch::Yard(Surface,Rig);
    Surface.Send(Ground,Walking);
    Rig.Dirty = false;
    GroundAge = 0;
}

void ATrackLoader::UpdateMachine()
{
    SetActorLocationAndRotation({Rig.X,Rig.Y,Rig.Z+2.},FRotator(Rig.Pitch,Rig.Yaw,Rig.Roll));
    const FVector Pivot(-94,0,151);
    const FRotator Rotation(Rig.Lift,0,0);
    Arms->SetRelativeLocationAndRotation(Pivot - Rotation.RotateVector(Pivot),Rotation);
    Bucket->SetRelativeLocationAndRotation({Rig.HingeX,0,Rig.HingeZ},FRotator(Rig.Curl,0,0));
    Soil->SetVisibility(Rig.Bucket>0);
    Soil->SetRelativeLocation({0,0,-14});
    Soil->SetRelativeScale3D({1,1,FMath::Max(.001,double(Rig.Bucket)/Rig.Capacity)});
    const bool Tipping = Rig.Bucket>0 && Rig.Discharging;
    Stream->SetVisibility(Tipping);
    if (Tipping)
    {
        Ranch::Mesh Clumps;
        Ranch::FallingSoil(Clumps,Rig,GetWorld()->GetTimeSeconds());
        Clumps.Send(Stream);
    }
    Ranch::Mesh HydraulicParts;
    Ranch::Rams(HydraulicParts,Rig);
    HydraulicParts.Send(Hydraulics);
    if (BeltDirty)
    {
        Ranch::Mesh Shoes;
        Ranch::Tracks(Shoes,LeftTravel,RightTravel);
        Shoes.Send(Belt);
        BeltDirty = false;
    }
}

void ATrackLoader::Tick(float Seconds)
{
    Super::Tick(Seconds);
    if (!Controller)
        return;
    const bool ShowView = (!House || !House->Driving()) && GetInputAxisValue("Doorway")>0;
    if (ShowView!=Preview)
        GetWorld()->GetFirstPlayerController()->PlayerCameraManager->SetGameCameraCutThisFrame();
    Preview = ShowView;
    if (Sale) Sale->Album = GetInputAxisValue("PhotoAlbum")>0 && Sale->HasAlbum();
    Ranch::Input In{GetInputAxisValue("Forward"),GetInputAxisValue("Strafe"),
        GetInputAxisValue("Boom"),GetInputAxisValue("Tilt")};
    GroundAge += Seconds;
    NoticeTime -= Seconds;
    ResetTime -= Seconds;
    if (NoticeTime <= 0)
        Message.Reset();
    if (House)
    {
        House->Album = House->Mode==EHouseMode::Sold && GetInputAxisValue("PhotoAlbum")>0 && House->HasAlbum();
        if (House->Driving() && Rig.Bucket>=House->Plan.Threshold) House->Error.Reset();
        if (!House->Driving())
        {
            if (House->Work(Seconds,Rig)) UpdateGround(false);
            Ground->SetHiddenInGame(House->Plan.Done());
            return;
        }
    }
    if (Sale && (Sale->Active() || Sale->Album)) return;
    if (Site->Building)
    {
        if (Site->Work(Seconds,In.Turn) && Site->Plan.Step==1)
        {
            Shed->HaulAway();
            Rig.LanaiDepth = Site->Plan.Depth;
        }
        return;
    }
    Balance += FMath::Min(Seconds,.15f);
    bool Changed = false;
    while (Balance >= Rig.Dt)
    {
        Balance -= Rig.Dt;
        const float OldLift = Rig.Lift, OldCurl = Rig.Curl;
        const int OldFill = Rig.Bucket;
        const bool WasDischarging = Rig.Discharging;
        if (GetInputAxisValue("DigPosition")>0)
        {
            In.Raise = Rig.Lift>0 ? -1 : 0;
            In.Curl = FMath::Clamp(-Rig.Curl/(65*Rig.Dt),-1.f,1.f);
        }
        Rig.Tick(In);
        if (Rig.Speed || Rig.Spin)
        {
            const double Diff = FMath::DegreesToRadians(Rig.Spin)*67;
            LeftTravel = FMath::Fmod(LeftTravel + (Rig.Speed+Diff)*Rig.Dt,312+58*UE_DOUBLE_PI);
            RightTravel = FMath::Fmod(RightTravel + (Rig.Speed-Diff)*Rig.Dt,312+58*UE_DOUBLE_PI);
            BeltDirty = true;
        }
        Changed |= BeltDirty || OldLift != Rig.Lift || OldCurl != Rig.Curl || OldFill != Rig.Bucket ||
            WasDischarging != Rig.Discharging || Rig.Dirty;
    }
    if (Changed)
    {
        const FVector Previous = Lip->GetComponentLocation();
        UpdateMachine();
        if (!House && !Shed->IsDown())
        {
            const FVector Motion = (Lip->GetComponentLocation()-Previous)/FMath::Max(Seconds,Rig.Dt);
            if (Shed->Strike(Lip,Motion) || Shed->Strike(Frame,Motion))
            {
                Rig.Speed *= .52f;
                Rig.Load = 1;
                CrashSample = 36000;
                Tell(TEXT("Push the debris clear     /     3 to park"));
            }
        }
    }
    if (Rig.Dirty && GroundAge>.04f)
        UpdateGround(false);
    // Ease into acceleration, braking and cross-slope. Keep mouse aiming immediate.
    const float Accel = (Rig.Speed-LastSpeed)/FMath::Max(.01f,Seconds);
    CabPitch = FMath::FInterpTo(CabPitch,FMath::Clamp(Accel*.003f-Rig.Pitch*.4f,-3.f,3.f),Seconds,8);
    CabRoll = FMath::FInterpTo(CabRoll,FMath::Clamp(Rig.Speed*Rig.Spin*.00011f-Rig.Roll*.46f,-3.f,3.f),Seconds,7);
    LastSpeed = Rig.Speed;
    Pump = FMath::FInterpTo(Pump,FMath::Min(1.f,FMath::Abs(In.Raise)+FMath::Abs(In.Curl)),Seconds,12);
    EngineAudio();
}

// Generate short mono blocks so the pulse rate follows drive and hydraulic load.
void ATrackLoader::EngineAudio()
{
    if (Diesel->GetAvailableAudioByteCount() > 3600)
        return;
    int16 Samples[1920];
    const double Hz = 33 + 36*Rig.Load + .07*FMath::Abs(Rig.Speed);
    const double Clank = .18*FMath::Abs(Rig.Speed) + .21*FMath::Abs(Rig.Spin);
    for (int16& Sample : Samples)
    {
        Phase = FMath::Fmod(Phase + 2*UE_DOUBLE_PI*Hz/24000, 2*UE_DOUBLE_PI);
        Rattle = FMath::Fmod(Rattle + 2*UE_DOUBLE_PI*Clank/24000, 2*UE_DOUBLE_PI);
        const double Pulse = FMath::Sin(Phase)+.52*FMath::Sin(2*Phase)+.21*FMath::Sin(5*Phase);
        double Value = (1800+2100*Rig.Load)*Pulse + Clank*12*FMath::Sin(7*Rattle);
        // Track shoes slap at the sprocket. High pressure adds a separate pump whine.
        Whine = FMath::Fmod(Whine+2*UE_DOUBLE_PI*(359+6*Hz)/24000,2*UE_DOUBLE_PI);
        const double Noise = RattleNoise.FRandRange(-1.f,1.f);
        Gravel += .24*(Noise-Gravel);
        const double Travel = FMath::Min(1.,Clank/28);
        Value += Pump*(560*FMath::Sin(Whine)+1800*Gravel) +
            Travel*(1800+4800*FMath::Exp(-4*Rattle))*Gravel;
        if (CrashSample>0)
        {
            // A short crack, then successively quieter metallic impacts as the roof lands.
            const double T = (36000-CrashSample--)/24000.;
            const double Hit = FMath::Exp(-10*T)+.6*FMath::Exp(-12*FMath::Abs(T-.28))
                + .45*FMath::Exp(-10*FMath::Abs(T-.63)) + .21*FMath::Exp(-9*FMath::Abs(T-.92));
            Value += Hit*(10000*RattleNoise.FRandRange(-1.f,1.f) + 3900*FMath::Sin(T*433)
                + 3000*FMath::Sin(T*1867) + 1800*FMath::Sin(T*2272));
        }
        Sample = int16(FMath::Clamp(Value,-32000.,32000.));
    }
    Diesel->QueueAudio(reinterpret_cast<uint8*>(Samples),sizeof(Samples));
}

void ATrackLoader::Tell(const FString& Text)
{
    Message = Text;
    NoticeTime = 3;
}

static FString YardFile()
{
    if (FParse::Param(FCommandLine::Get(),TEXT("Lot17SaleTest")))
        return FPaths::ProjectSavedDir() / TEXT("SaveGames/SaleTest.bin");
    if (FParse::Param(FCommandLine::Get(),TEXT("Lot17LanaiTest")))
        return FPaths::ProjectSavedDir() / TEXT("SaveGames/LanaiTest.bin");
    if (FParse::Param(FCommandLine::Get(),TEXT("Lot17ShedTest")))
        return FPaths::ProjectSavedDir() / TEXT("SaveGames/ShedTest.bin");
    const bool Testing = FParse::Param(FCommandLine::Get(),TEXT("Lot17LoaderTest"));
    return FPaths::ProjectSavedDir() / TEXT("SaveGames") / (Testing ? TEXT("Automation.bin") : TEXT("Lakeview.bin"));
}

// M1 is bare soil, M2 adds settled debris. M3 replaces hauled debris with a construction record.
static bool ReadYard(const FString& Path, Ranch::Loader& Target, TArray<FTransform>& Poses, int Pieces,
    Ranch::Lanai& Plan, Ranch::Finishes& Picks, FGuid& Run)
{
    TArray<uint8> Data;
    const int64 Size = IFileManager::Get().FileSize(*Path);
    const int64 YardSize = Target.Encode().size();
    if (Size<YardSize || Size>YardSize+4096 || !FFileHelper::LoadFileToArray(Data,*Path) || Data.Num()!=Size)
        return false;
    Plan = {};
    Picks = {};
    // Older saves lack a run ID. Give the same imported file a stable identity.
    Run = FGuid(0x4c313700,0,Data.Num(),FCrc::MemCrc32(Data.GetData(),Data.Num()));
    Poses.Reset();
    if (Size>YardSize)
    {
        FMemoryReader In(Data);
        In.Seek(YardSize);
        int32 Version = 0, Count = 0;
        In << Version << Count;
        if ((Version<2 || Version>4) || (Count!=0 && Count!=Pieces))
            return false;
        for (int I=0; I<Count; ++I)
        {
            FVector Center;
            FQuat Rotation;
            In << Center << Rotation;
            if (In.IsError() || Center.ContainsNaN() || Center.GetAbsMax()>10000 ||
                Rotation.ContainsNaN() || !Rotation.IsNormalized())
                return false;
            Poses.Emplace(Rotation,Center);
        }
        if (Version>=3)
        {
            In << Plan.Depth << Plan.Step;
            if (!Plan.Valid() || (Count && Plan.Step)) return false;
        }
        if (Version==4)
        {
            In << Run << Picks.Paint << Picks.Yard << Picks.Furniture;
            if (!Run.IsValid() || !Picks.Valid() || (Picks.Cents() && Plan.Next()!=Ranch::Job::Enjoy))
                return false;
        }
        if (In.IsError() || In.Tell()!=Size)
            return false;
    }
    return Target.Decode({Data.GetData(),Data.GetData()+YardSize});
}

void ATrackLoader::Save()
{
    if (House)
    {
        Tell(House->Save(Rig) ? TEXT("Cypress Point saved") : TEXT("Save failed. Existing file kept."));
        return;
    }
    const FString Path = YardFile(), Temp = Path + TEXT(".tmp");
    if (!Shed->CanSave())
    {
        Tell(TEXT("Let the debris settle, then press K"));
        return;
    }
    Ranch::Loader Check;
    TArray<FTransform> Poses;
    Ranch::Lanai CheckPlan;
    Ranch::Finishes CheckPicks;
    FGuid CheckRun;
    auto& Files = IFileManager::Get();
    if (Files.FileExists(*Path) && !ReadYard(Path,Check,Poses,Shed->PieceCount(),CheckPlan,CheckPicks,CheckRun))
    {
        Tell(TEXT("Unknown save format - file preserved"));
        return;
    }
    Files.MakeDirectory(*FPaths::GetPath(Path),true);
    const auto Base = Rig.Encode();
    TArray<uint8> Data(Base.data(),int32(Base.size()));
    Poses.Reset();
    if (!Site->Plan.Step) Shed->Snapshot(Poses);
    FMemoryWriter Out(Data,false,true);
    int32 Version = 4, Count = Poses.Num();
    Out << Version << Count;
    for (const auto& Pose : Poses)
    {
        FVector Center = Pose.GetLocation();
        FQuat Rotation = Pose.GetRotation();
        Out << Center << Rotation;
    }
    Out << Site->Plan.Depth << Site->Plan.Step;
    Out << Sale->Run << Sale->Picks.Paint << Sale->Picks.Yard << Sale->Picks.Furniture;
    if (FFileHelper::SaveArrayToFile(Data,*Temp) && ReadYard(Temp,Check,Poses,Shed->PieceCount(),CheckPlan,CheckPicks,CheckRun) &&
        Files.Move(*Path,*Temp,true))
        Tell(TEXT("Yard saved"));
    else
        Tell(TEXT("Save failed"));
}

void ATrackLoader::Reload()
{
    CabPitch = CabRoll = LastSpeed = Pump = 0;
    if (House)
    {
        if (!House->Load(Rig)) { Tell(TEXT("No compatible Cypress save")); return; }
        UpdateMachine();
        UpdateGround(false);
        Presentation();
        Tell(TEXT("Cypress Point restored"));
        return;
    }
    TArray<FTransform> Poses;
    Ranch::Lanai Plan;
    Ranch::Finishes Picks;
    FGuid Run;
    if (!ReadYard(YardFile(),Rig,Poses,Shed->PieceCount(),Plan,Picks,Run))
    {
        Tell(TEXT("No compatible save"));
        return;
    }
    UpdateGround(false);
    UpdateMachine();
    Sale->Restore(Run,Picks,Plan);
    Presentation();
    Rig.LanaiDepth = Plan.Step ? Plan.Depth : 0;
    if (Plan.Step) Shed->HaulAway();
    else Shed->Restore(Poses);
    Site->Restore(Plan,Plan.Step!=0);
    if (Site->Building) Motor->Stop();
    else if (!Motor->IsPlaying()) Motor->Play();
    CrashSample = 0;
    Tell(TEXT("Yard restored"));
}

void ATrackLoader::ResetYard()
{
    if (ResetTime<=0)
    {
        ResetTime = 3;
        Tell(TEXT("Press H again to reset the whole lot"));
        return;
    }
    ResetTime = 0;
    WideView = false;
    CabPitch = CabRoll = LastSpeed = Pump = 0;
    Rig = Ranch::Loader();
    if (House)
    {
        House->Reset();
        UpdateMachine();
        UpdateGround(false);
        Presentation();
        Follow = false;
        Azimuth = 0;
        Elevation = -21;
        Tell(TEXT("Vacant lot restored. Checkpoint kept."));
        return;
    }
    Sale->Reset();
    Presentation();
    Site->Restore({},false);
    if (!Motor->IsPlaying()) Motor->Play();
    Shed->Restore({});
    CrashSample = 0;
    Follow = false;
    Azimuth = 0;
    Elevation = -21;
    UpdateGround(false);
    UpdateMachine();
    Tell(TEXT("Shed and yard reset - save unchanged"));
}
