#include "TrackLoader.h"
#include "RanchWalker.h"
#include "ShedDemolition.h"
#include "Camera/CameraTypes.h"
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
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Paint(TEXT("/Game/Lot17/Materials/M_Machine.M_Machine"));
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
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Sand(TEXT("/Game/Lot17/Materials/M_Fill.M_Fill"));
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
    Shed = GetWorld()->SpawnActor<AShedDemolition>();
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
}

void ATrackLoader::Position(float X, float Y, float Heading, float ArmAngle, float View)
{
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
    WideView = true;
    Position(232,0,0,10,-102);
    Tell(TEXT("Double doors     /     W to drive"));
}

void ATrackLoader::LineUpSide()
{
    WideView = true;
    Position(715,880,-90,8,-66);
    Tell(TEXT("Side wall     /     W to drive"));
}

void ATrackLoader::Park()
{
    WideView = false;
    Position(430,800,0,0,-56);
    Tell(TEXT("Parked     /     Hold V for the doorway"));
}

void ATrackLoader::Enter(ARanchWalker* Player)
{
    AController* Driver = Player->GetController();
    if (Walker || !Driver)
        return;
    Walker = Player;
    Preview = false;
    WideView = false;
    Player->GetCharacterMovement()->DisableMovement();
    Player->SetActorEnableCollision(false);
    Player->SetActorHiddenInGame(true);
    Driver->Possess(this);
    Follow = false;
    Azimuth = 0;
    Elevation = -21;
    UpdateGround(false);
    EngineAudio();
    Motor->Play();
    SetActorTickEnabled(true);
}

void ATrackLoader::Exit()
{
    if (!Controller || !Walker)
        return;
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
    WideView = false;
    Follow = !Follow;
    Azimuth = Follow ? -56 : 0;
    Elevation = Follow ? -19 : -21;
}

void ATrackLoader::LookAcross(float Amount)
{
    Azimuth = FRotator::NormalizeAxis(Azimuth + Amount*.24f);
    if (!Follow)
        Azimuth = FMath::Clamp(Azimuth,-106.f,106.f);
}

void ATrackLoader::LookUp(float Amount)
{
    Elevation = FMath::Clamp(Elevation - Amount*.24f,-65.f,Follow ? -4.f : 50.f);
}

void ATrackLoader::CalcCamera(float Seconds, FMinimalViewInfo& Out)
{
    if (Preview && Shed && Shed->HasDoorway)
    {
        Out.Location = Shed->Doorway.GetLocation();
        Out.Rotation = Shed->Doorway.Rotator();
        Out.FOV = 85;
        return;
    }
    if (!Follow)
    {
        Out.Location = GetActorTransform().TransformPosition({34,0,176});
        Out.Rotation = (GetActorQuat()*FRotator(Elevation,Azimuth,0).Quaternion()).Rotator();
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
    Preview = GetInputAxisValue("Doorway")>0;
    Ranch::Input In{GetInputAxisValue("Forward"),GetInputAxisValue("Strafe"),
        GetInputAxisValue("Boom"),GetInputAxisValue("Tilt")};
    Balance += FMath::Min(Seconds,.15f);
    GroundAge += Seconds;
    NoticeTime -= Seconds;
    ResetTime -= Seconds;
    if (NoticeTime <= 0)
        Message.Reset();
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
        if (!Shed->IsDown())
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
    if (FParse::Param(FCommandLine::Get(),TEXT("Lot17ShedTest")))
        return FPaths::ProjectSavedDir() / TEXT("SaveGames/ShedTest.bin");
    const bool Testing = FParse::Param(FCommandLine::Get(),TEXT("Lot17LoaderTest"));
    return FPaths::ProjectSavedDir() / TEXT("SaveGames") / (Testing ? TEXT("Automation.bin") : TEXT("Lakeview.bin"));
}

// Accept M1 saves as intact lots. M2 adds a fixed-order list of settled rigid bodies.
static bool ReadYard(const FString& Path, Ranch::Loader& Target, TArray<FTransform>& Poses, int Pieces)
{
    TArray<uint8> Data;
    const int64 Size = IFileManager::Get().FileSize(*Path);
    const int64 YardSize = Target.Encode().size();
    if (Size<YardSize || Size>YardSize+4096 || !FFileHelper::LoadFileToArray(Data,*Path) || Data.Num()!=Size)
        return false;
    Poses.Reset();
    if (Size>YardSize)
    {
        FMemoryReader In(Data);
        In.Seek(YardSize);
        int32 Version = 0, Count = 0;
        In << Version << Count;
        if (Version!=2 || (Count!=0 && Count!=Pieces))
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
        if (In.IsError() || In.Tell()!=Size)
            return false;
    }
    return Target.Decode({Data.GetData(),Data.GetData()+YardSize});
}

void ATrackLoader::Save()
{
    const FString Path = YardFile(), Temp = Path + TEXT(".tmp");
    if (!Shed->CanSave())
    {
        Tell(TEXT("Let the debris settle, then press K"));
        return;
    }
    Ranch::Loader Check;
    TArray<FTransform> Poses;
    auto& Files = IFileManager::Get();
    if (Files.FileExists(*Path) && !ReadYard(Path,Check,Poses,Shed->PieceCount()))
    {
        Tell(TEXT("Unknown save format - file preserved"));
        return;
    }
    Files.MakeDirectory(*FPaths::GetPath(Path),true);
    const auto Base = Rig.Encode();
    TArray<uint8> Data(Base.data(),int32(Base.size()));
    Shed->Snapshot(Poses);
    FMemoryWriter Out(Data,false,true);
    int32 Version = 2, Count = Poses.Num();
    Out << Version << Count;
    for (const auto& Pose : Poses)
    {
        FVector Center = Pose.GetLocation();
        FQuat Rotation = Pose.GetRotation();
        Out << Center << Rotation;
    }
    if (FFileHelper::SaveArrayToFile(Data,*Temp) && ReadYard(Temp,Check,Poses,Shed->PieceCount()) &&
        Files.Move(*Path,*Temp,true))
        Tell(TEXT("Yard saved"));
    else
        Tell(TEXT("Save failed"));
}

void ATrackLoader::Reload()
{
    TArray<FTransform> Poses;
    if (!ReadYard(YardFile(),Rig,Poses,Shed->PieceCount()))
    {
        Tell(TEXT("No compatible save"));
        return;
    }
    UpdateGround(false);
    UpdateMachine();
    Shed->Restore(Poses);
    CrashSample = 0;
    Tell(TEXT("Yard restored"));
}

void ATrackLoader::ResetYard()
{
    if (ResetTime<=0)
    {
        ResetTime = 3;
        Tell(TEXT("Press H again to reset the shed and yard"));
        return;
    }
    ResetTime = 0;
    WideView = false;
    Rig = Ranch::Loader();
    Shed->Restore({});
    CrashSample = 0;
    Follow = false;
    Azimuth = 0;
    Elevation = -21;
    UpdateGround(false);
    UpdateMachine();
    Tell(TEXT("Shed and yard reset - save unchanged"));
}

void ARanchHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || !PlayerOwner)
        return;
    const float S = FMath::Clamp(Canvas->SizeX/1536.f,.65f,2.f);
    const float Y = Canvas->SizeY/S-32;
    const FLinearColor Gold(1,.51,.04), Panel(.007,.012,.016,.87);
    auto Box = [&](float X,float Top,float W,float H,FLinearColor Color) {
        DrawRect(Color,X*S,Top*S,W*S,H*S);
    };
    auto Label = [&](const FString& Text,float X,float Top,FLinearColor Color,float Size=1.f) {
        DrawText(Text,Color,X*S,Top*S,GEngine->GetMediumFont(),Size*S);
    };
    const auto* Machine = Cast<ATrackLoader>(PlayerOwner->GetPawn());
    if (!Machine)
    {
        Box(32,Y-40,256,40,Panel);
        Box(32,Y-40,4,40,Gold);
        Label(TEXT("E"),50,Y-30,Gold,1.15f);
        Label(TEXT("Operate track loader"),80,Y-29,FLinearColor::White);
        return;
    }
    if (Machine->Preview)
        return;
    const auto& L = Machine->Rig;
    Box(32,Y-100,365,100,Panel);
    Box(32,Y-100,4,100,Gold);
    Label(TEXT("L17   /   TRACK LOADER"),48,Y-88,Gold);
    Label(FString::Printf(TEXT("%s   %.1f km/h"), L.Speed<0 ? TEXT("REV") : TEXT("FWD"),FMath::Abs(L.Speed)*.036),251,Y-88,FLinearColor::White);
    Label(FString::Printf(TEXT("Bucket    %d / 520 L"),L.Bucket/1000),48,Y-59,FLinearColor::White);
    Label(FString::Printf(TEXT("Load   %.0f%%"),L.Load*100),251,Y-59,FLinearColor::White);
    Box(48,Y-25,179,6,FLinearColor(.09,.1,.11));
    Box(48,Y-25,179.f*L.Bucket/L.Capacity,6,Gold);
    Box(251,Y-25,125,6,FLinearColor(.09,.1,.11));
    Box(251,Y-25,125*L.Load,6,Gold);
    if (Canvas->SizeX/S > 1010)
    {
        const float X = Canvas->SizeX/S-530;
        Box(X,Y-120,498,120,Panel);
        Label(TEXT("1  Doors     2  Side     3  Park     Hold V  Doorway"),X+16,Y-110,Gold);
        Label(FString::Printf(TEXT("Space  Return to dig       Lift  %.0f°      Tilt  %.0f°"),L.Lift,L.Curl),X+16,Y-83,FLinearColor::White);
        Label(TEXT("WASD  Drive     Up / Down  Lift     Left / Right  Curl / Tip"),X+16,Y-57,FLinearColor::White);
        Label(TEXT("C  Camera     E  Exit     K  Save     L  Load     H  Reset"),X+16,Y-31,Gold);
    }
    FString Text = Machine->Message;
    if (Text.IsEmpty() && L.Blocked)
        Text = TEXT("Lot boundary - reverse or steer away");
    if (!Text.IsEmpty())
    {
        Box(32,30,476,42,Panel);
        Label(Text,48,42,Gold);
    }
}
