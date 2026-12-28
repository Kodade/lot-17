#include "LanaiSite.h"
#include "Camera/CameraTypes.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "LoaderMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundWaveProcedural.h"
#include "UObject/ConstructorHelpers.h"

using Ranch::Job;

ALanaiSite::ALanaiSite()
{
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Site"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Paint(TEXT("/Game/Lot17/Surfaces/M_Workshop"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Stake(TEXT("/Game/Lot17/Signs/M_Stake"));
    auto Part = [&](const TCHAR* Name, UMaterialInterface* Material) {
        auto* Mesh = CreateDefaultSubobject<UProceduralMeshComponent>(Name);
        Mesh->SetupAttachment(RootComponent);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetMaterial(0,Material);
        return Mesh;
    };
    Structure = Part(TEXT("Timber and concrete"),Paint.Object);
    Tools = Part(TEXT("Work in progress"),Paint.Object);
    Labels = Part(TEXT("Flagging"),Stake.Object);
    auto Solid = [&](FName Name) {
        auto* Box = CreateDefaultSubobject<UBoxComponent>(Name);
        Box->SetupAttachment(RootComponent);
        Box->SetCollisionProfileName(TEXT("BlockAll"));
        Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        return Box;
    };
    Floor = Solid(TEXT("Slab"));
    for (int I=0; I<4; ++I)
        Columns.Add(Solid(*FString::Printf(TEXT("Post%d"),I)));
    Speaker = CreateDefaultSubobject<UAudioComponent>(TEXT("Tool sounds"));
    Speaker->SetupAttachment(RootComponent);
    Speaker->bAutoActivate = false;
}

void ALanaiSite::BeginPlay()
{
    Super::BeginPlay();
    for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
    {
        const FVector P = It->GetActorLocation();
        if (P.X<0 || P.X>590 || FMath::Abs(P.Y)>390) continue;
        const UStaticMesh* Mesh = It->GetStaticMeshComponent()->GetStaticMesh();
        if (Mesh && Mesh->GetFName()==TEXT("SM_Fans")) Plantings.Add(*It);
    }
}

void ALanaiSite::Select(int Depth)
{
    if (Plan.Step || Held) return;
    Plan.Depth = Depth;
    Rebuild();
}

void ALanaiSite::Restore(Ranch::Lanai State, bool Active)
{
    Plan = State;
    Building = Active;
    Held = Crew = Overview = false;
    Progress = 0;
    Pencil = -12;
    Speaker->Stop();
    Rebuild();
}

void ALanaiSite::Press()
{
    if (Crew || Held || Plan.Next()==Job::Enjoy || (Plan.Next()==Job::Mark && !OnLine()))
        return;
    Held = true;
    Sound(Plan.Next(),Plan.Step);
}

void ALanaiSite::Release()
{
    if (Held)
    {
        Held = false;
        Speaker->Stop();
        Progress = 0;
        Animate();
    }
}

void ALanaiSite::ToggleCrew()
{
    if (Crew || (!Held && Plan.CanRepeat()))
    {
        Crew = !Crew;
        Progress = 0;
        if (Crew) Sound(Plan.Next(),Plan.Step);
        Animate();
    }
}

bool ALanaiSite::Work(float Dt, float Slide)
{
    const Job Task = Plan.Next();
    if (!Held && !Crew)
    {
        if (Task==Job::Mark && Slide)
        {
            Pencil = FMath::Clamp(Pencil+Slide*FMath::Min(Dt,.1f)*18,-25.f,25.f);
            Animate();
        }
        return false;
    }
    const bool Long = Task==Job::Grade || Task==Job::Screed || Task==Job::Pour;
    Progress += FMath::Min(.1f,Dt)/(Crew ? .22f : Long ? 1.65f : Task==Job::Nail ? .28f : .72f);
    if (Progress<1)
    {
        Animate();
        return false;
    }
    Plan.Advance();
    Held = false;
    Progress = 0;
    Pencil = Plan.Fastened()%2 ? 12 : -12;
    if (Plan.Next()==Job::Enjoy) Crew = Overview = false;
    Rebuild();
    if (Crew) Sound(Plan.Next(),Plan.Step);
    return true;
}

FString ALanaiSite::Prompt() const
{
    switch (Plan.Next())
    {
    case Job::Stake: return TEXT("Haul debris and stake pad");
    case Job::Grade: return TEXT("Grade the pad");
    case Job::Form: return TEXT("Set the forms");
    case Job::Pour: return FString::Printf(TEXT("Pour %d L of concrete"),Plan.Depth*6);
    case Job::Screed: return TEXT("Screed the slab");
    case Job::Post: return FString::Printf(TEXT("Stand post %d of 4"),Plan.Posts()+1);
    case Job::Beam: return FString::Printf(TEXT("Set beam %d of 2"),Plan.Beams()+1);
    case Job::Mark: return FString::Printf(TEXT("Mark rafter %d at %d cm"),Plan.Fastened()+1,Plan.CutLength());
    case Job::Saw: return TEXT("Saw on the line");
    case Job::Set: return TEXT("Seat the rafter");
    case Job::Nail: return TEXT("Fire the nailer");
    case Job::Roof: return FString::Printf(TEXT("Roof bay %d of 10"),Plan.Panels()+1);
    default: return TEXT("Lanai complete");
    }
}

void ALanaiSite::View(FMinimalViewInfo& Out) const
{
    const Job Task = Plan.Next();
    const double D = Plan.Depth;
    auto Aim = [&](FVector Eye, FVector Target, float Fov) {
        Out.Location = Eye;
        Out.Rotation = (Target-Eye).Rotation();
        Out.FOV = Fov;
    };
    if (Overview || Crew || Task==Job::Post || Task==Job::Beam || Task==Job::Set || Task==Job::Roof)
        Aim({D+562,-606,409},{D*.46,0,144},61);
    else if (Task==Job::Enjoy)
        Aim({44,0,180},{600,0,206},93);
    else if (Task==Job::Mark || Task==Job::Saw)
        Aim({D+119,170,195},{D+85,170,112},57);
    else if (Task==Job::Nail)
    {
        const double Y = Plan.RafterY(Plan.Fastened());
        Aim({D+119,Y+91,321},{D-8,Y,247},54);
    }
    else
        Aim({D+455,-365,465},{D*.47,0,30},65);
}

void ALanaiSite::StopTool()
{
    Speaker->Stop();
}

// Short impacts, aggregate, saw motor and pneumatic exhaust. No looping assets.
void ALanaiSite::Sound(Job Task, int Index)
{
    Speaker->Stop();
    if (!Effect)
    {
        Effect = NewObject<USoundWaveProcedural>(this);
        Effect->SetSampleRate(24000);
        Effect->NumChannels = 1;
        Effect->bLooping = false;
        Speaker->SetSound(Effect);
    }
    Effect->ResetAudio();
    const bool Scrape = Task==Job::Grade || Task==Job::Pour || Task==Job::Screed;
    Effect->Duration = Crew ? .21f : Scrape ? 1.65f : .65f;
    TArray<int16> Samples;
    Samples.SetNumUninitialized(int(24000*Effect->Duration));
    FRandomStream Noise(423+Index);
    double Low = 0;
    for (int I=0; I<Samples.Num(); ++I)
    {
        const double T = I/24000., N = Noise.FRandRange(-1,1);
        Low += (N-Low)*(Task==Job::Pour ? .058 : .18);
        double V = (Low*1.9+.36*FMath::Sin(T*(650+Index*24)))*FMath::Exp(-12*T);
        if (Scrape) V = (Low+.08*N)*(.69+.25*FMath::Cos(T*(Task==Job::Grade ? 23 : 37)));
        if (Task==Job::Mark) V = N*.12*FMath::Exp(-8*T);
        if (Task==Job::Saw) V = .26*N+.16*FMath::Sin(3900*T+65*FMath::Sin(11*T));
        if (Task==Job::Post || Task==Job::Beam || Task==Job::Set)
        {
            const double Ring = FMath::Sin((516+Index*4)*T)+.41*FMath::Sin(1350*T);
            V = .68*Ring*FMath::Exp(-17*T)+Low*2*FMath::Exp(-9*T);
        }
        if (Task==Job::Nail)
        {
            const double Snap = FMath::Exp(-57*T)+.42*FMath::Exp(-95*FMath::Abs(T-.042));
            V = (N*1.32+.38*FMath::Sin(1650*T))*Snap+.42*Low*FMath::Exp(-8*T);
        }
        const double Fade = FMath::Min(1.,(Samples.Num()-I)/640.);
        Samples[I] = int16(FMath::Clamp(V*Fade*14500.,-31000.,31000.));
    }
    Effect->QueueAudio(reinterpret_cast<uint8*>(Samples.GetData()),Samples.Num()*2);
    Speaker->Play();
}
