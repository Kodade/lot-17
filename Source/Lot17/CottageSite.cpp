#include "CottageSite.h"
#include "LakeviewSale.h"
#include "LanaiSite.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraTypes.h"
#include "Components/PointLightComponent.h"
#include "EngineUtils.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "UObject/ConstructorHelpers.h"

using Ranch::Task;

ACottageSite::ACottageSite()
{
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Foundation center"));
    auto Part = [&](const TCHAR* Name, const TCHAR* Path) {
        auto* Component = CreateDefaultSubobject<UProceduralMeshComponent>(Name);
        Component->SetupAttachment(RootComponent);
        ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(Path);
        Component->SetMaterial(0,Material.Object);
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        return Component;
    };
    Body = Part(TEXT("House"),TEXT("/Game/Lot17/Surfaces/M_Workshop"));
    Body->SetCollisionProfileName(TEXT("BlockAll"));
    Workpiece = Part(TEXT("Assembly"),TEXT("/Game/Lot17/Surfaces/M_Workshop"));
    Glazing = Part(TEXT("Glazing"),TEXT("/Game/Lot17/Materials/M_CottageGlass"));
    Glazing->SetCollisionProfileName(TEXT("BlockAll"));
    Glazing->SetCollisionResponseToChannel(ECC_Visibility,ECR_Ignore);
    Glazing->SetCastShadow(false);
    Board = Part(TEXT("Listing"),TEXT("/Game/Lot17/Signs/M_ForSale"));
    Rider = Part(TEXT("Sold"),TEXT("/Game/Lot17/Signs/M_Sold"));
    Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Living room"));
    Light->SetupAttachment(RootComponent);
    Light->SetRelativeLocation({-40,-210,206});
    Light->SetLightColor(FLinearColor(1,.74,.48));
    Light->SetIntensity(229.f);
    Light->SetSourceRadius(20.f);
    Light->SetAttenuationRadius(416);
    Light->SetCastShadows(false);
    TableLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("Table pendant"));
    TableLight->SetupAttachment(RootComponent);
    TableLight->SetRelativeLocation({226,-210,206});
    TableLight->SetLightColor(FLinearColor(1,.79,.56));
    TableLight->SetIntensity(150.f);
    TableLight->SetSourceRadius(20.f);
    TableLight->SetAttenuationRadius(305);
    TableLight->SetCastShadows(false);
}

void ACottageSite::BeginPlay()
{
    Super::BeginPlay();
    for (TActorIterator<ACameraActor> It(GetWorld()); It; ++It)
        if (It->ActorHasTag(TEXT("Corner"))) Corner = It->GetActorTransform();
    Reset();
}

void ACottageSite::Reset()
{
    Plan = {};
    Run = FGuid::NewGuid();
    Mode = EHouseMode::Drive;
    Camera = Selected = 0;
    Bids = {};
    Album = Held = false;
    Progress = 0;
    Error.Reset();
    Rebuild();
}

void ACottageSite::PhotographLot()
{
    if (Before.IsEmpty() && Driving()) ALakeviewSale::Photo(this,Corner,Before,-.62f);
}

void ACottageSite::Survey(Ranch::Loader& Rig)
{
    if (!Driving()) return;
    if (Rig.Bucket<Plan.Threshold)
    {
        Error = TEXT("Take 80 L from the mound first");
        return;
    }
    Rig.Speed = Rig.Spin = 0;
    Mode = EHouseMode::Build;
    Error.Reset();
    Rebuild();
}

void ACottageSite::Choose(int Slot)
{
    if (Mode==EHouseMode::Offers && Slot<2) Selected = Slot;
    if (Mode!=EHouseMode::Build || Held) return;
    Plan.Choose(Slot);
    Rebuild();
}

void ACottageSite::Press(ALanaiSite& Audio)
{
    if (Mode!=EHouseMode::Build || Plan.Done() || Held) return;
    Held = true;
    Error.Reset();
    using Ranch::Job;
    const Task N = Plan.Next;
    const Job Tool = N==Task::Grade ? Job::Grade : N==Task::Slab || N==Task::Drive ? Job::Pour :
        N==Task::Deck ? Job::Saw : Plan.Standing() ? Job::Post : Job::Nail;
    Audio.Sound(Tool,int(N));
}

void ACottageSite::Release()
{
    if (!Held) return;
    Progress = 0;
    Held = false;
    Animate();
}

bool ACottageSite::Work(float Seconds,Ranch::Loader& Rig)
{
    if (!Held) return false;
    const Task N = Plan.Next;
    const float Duration = Plan.Standing() ? 1.55f : N==Task::Trusses ? 2.6f :
        N==Task::Slab || N==Task::Drive || N==Task::Grade || N==Task::Kitchen || N==Task::Bedroom ? 1.7f : .9f;
    Progress += FMath::Min(.1f,Seconds)/Duration;
    if (Progress<1)
    {
        Animate();
        return false;
    }
    Held = false;
    Progress = 0;
    if (N==Task::Grade) Plan.Grade(Rig);
    Plan.Advance();
    if (!Camera && (Plan.Next==Task::Rear || Plan.Next==Task::Siding ||
        (Plan.Next>=Task::Floor && Plan.Next<=Task::Porch)))
        GetWorld()->GetFirstPlayerController()->PlayerCameraManager->SetGameCameraCutThisFrame();
    Rebuild();
    return N==Task::Grade;
}

FString ACottageSite::Prompt() const
{
    static const TCHAR* Jobs[] = {
        TEXT("Stake the 9 × 8 m footprint"), TEXT("Spread and compact the fill"), TEXT("Form the perimeter footing"),
        TEXT("Pour and screed 8,640 L"), TEXT("Stand the view wall"), TEXT("Raise the entry wall"),
        TEXT("Tip up the kitchen wall"), TEXT("Stand the bedroom wall"), TEXT("Frame the bedroom and bath"),
        TEXT("Fly in 16 timber trusses"), TEXT("Sheathe the roof"), TEXT("Dry in with standing seam"),
        TEXT("Hang board and batten"), TEXT("Set windows and entry door"), TEXT("Lay oak flooring"),
        TEXT("Fit the kitchen and bath"), TEXT("Furnish the cottage"), TEXT("Build the entry porch"),
        TEXT("Pour the drive and walk"), TEXT("Sod and plant the borders"), TEXT("Ready to show")
    };
    static_assert(UE_ARRAY_COUNT(Jobs)==int(Task::Finished)+1);
    return Jobs[int(Plan.Next)];
}

void ACottageSite::SwitchView()
{
    Camera = (Camera+1)%(Plan.Done() ? 5 : 3);
}

void ACottageSite::View(FMinimalViewInfo& Out,bool Inside) const
{
    const auto& Local = GetActorTransform();
    auto Aim = [&](FVector P,FVector Target,float Fov) {
        Out.Location = Local.TransformPosition(P);
        Out.Rotation = (Local.TransformPosition(Target)-Out.Location).Rotation();
        Out.FOV = Fov;
    };
    if (Inside) Aim({60,-145,189},{1100,-145,115},86);
    else if (Camera==1) Aim({936,-458,328},{0,0,155},79);
    else if (Camera==2 || Plan.Next==Task::Floor) Aim({-274,6,189},{217,-204,113},95);
    else if (Plan.Next<=Task::Slab) Aim({-940,Plan.Garden ? 845. : -845.,1065},{0,0,12},63);
    else if (Plan.Next<=Task::Metal) Aim({-1110,Plan.Garden ? 961. : -961.,828},{0,0,137},63);
    else if (Camera==3 || Plan.Next==Task::Kitchen) Aim({47,-75,187},{-230,-334,125},86);
    else if (Camera==4 || Plan.Next==Task::Bedroom) Aim({26,155,181},{286,273,115},92);
    else Aim({-1210,-920,386},{-40,-27,180},64);
}

int ACottageSite::ClearRays() const
{
    const auto& Local = GetActorTransform();
    const FVector Eye = Local.TransformPosition({60,-145,189});
    int Count = 0;
    for (double Spread : {-382.,0.,382.})
        Count += !GetWorld()->LineTraceTestByChannel(Eye,Local.TransformPosition({1500,-145+Spread,189}),ECC_Visibility);
    return Count;
}

void ACottageSite::List()
{
    if (!Plan.Done() || Mode==EHouseMode::Sold) return;
    Error.Reset();
    GetWorld()->GetFirstPlayerController()->PlayerCameraManager->SetGameCameraCutThisFrame();
    Camera = 0;
    Mode = Mode==EHouseMode::Build ? EHouseMode::Offers : EHouseMode::Build;
    Bids = Plan.Appraise(ClearRays());
    Selected = Bids.Best();
    Rebuild();
}

FString ACottageSite::RootPath()
{
    return FPaths::ProjectSavedDir()/(FParse::Param(FCommandLine::Get(),TEXT("Lot17HouseTest"))
        ? TEXT("CypressTest") : TEXT("CypressPoint"));
}

void ACottageSite::ShowPhotos()
{
    FString Dir = RootPath()/Run.ToString();
    BeforeImage = FImageUtils::ImportFileAsTexture2D(Dir/TEXT("Before.png"));
    AfterImage = FImageUtils::ImportFileAsTexture2D(Dir/TEXT("After.png"));
}

void ACottageSite::Sell()
{
    if (Mode!=EHouseMode::Offers || !Bids.Ready() || Album) return;
    auto& Files = IFileManager::Get();
    FString Dir = RootPath()/Run.ToString(), Receipt = Dir/TEXT("Closing.txt"), Temp = Dir/TEXT("Closing.tmp");
    TArray64<uint8> After;
    const FString Summary = FString::Printf(TEXT("Cypress Point   |   Sold $%d   Costs $%d   Net $%d\n")
        TEXT("Garden=%d Wide=%d Paint=%d Yard=%d Stage=%d Buyer=%d Rays=%d First=%d Second=%d Spent=%d\n"),
        Bids.Offers[Selected]/100,Bids.Cost/100,Bids.Net(Selected)/100,Plan.Garden,Plan.Wide,Plan.Finish.Paint,
        Plan.Finish.Yard,Plan.Finish.Furniture,Selected,Bids.Rays,Bids.Offers[0],Bids.Offers[1],Bids.Cost);
    if (Files.FileExists(*Receipt) || Before.IsEmpty() || !ALakeviewSale::Photo(this,Corner,After,-.62f) ||
        !Files.MakeDirectory(*Dir,true) || !FFileHelper::SaveArrayToFile(Before,*(Dir/TEXT("Before.png"))) ||
        !FFileHelper::SaveArrayToFile(After,*(Dir/TEXT("After.png"))) ||
        !FFileHelper::SaveStringToFile(Summary,*Temp) || !Files.Move(*Receipt,*Temp,false))
    {
        Error = TEXT("Could not save the sale. Check the album.");
        return;
    }
    Error.Reset();
    Mode = EHouseMode::Sold;
    ShowPhotos();
    Rebuild();
}

namespace
{
FString Checkpoint() { return ACottageSite::RootPath()/TEXT("Site.bin"); }

bool ReadSite(const FString& Path,Ranch::Loader& Rig,Ranch::Cottage& Plan,FGuid& Id,bool& Driving)
{
    TArray<uint8> Bytes;
    const int Size = Rig.Encode().size();
    const int Expected = Size+sizeof(FGuid)+8*sizeof(int32);
    if (IFileManager::Get().FileSize(*Path)!=Expected || !FFileHelper::LoadFileToArray(Bytes,*Path) ||
        Bytes.Num()!=Expected) return false;
    FMemoryReader In(Bytes);
    In.Seek(Size);
    int32 Tag, Step, Drive;
    In << Tag << Id << Step << Plan.Garden << Plan.Wide << Plan.Finish.Paint << Plan.Finish.Yard << Plan.Finish.Furniture << Drive;
    Plan.Next = Task(Step);
    Driving = Drive==1;
    return !In.IsError() && In.AtEnd() && Tag==0x43595001 && Id.IsValid() && Plan.Valid() &&
        (Drive==0 || (Driving && Step==0)) && Rig.Decode({Bytes.GetData(),Bytes.GetData()+Size});
}
}

bool ACottageSite::Save(const Ranch::Loader& Rig) const
{
    const FString File = Checkpoint(), Temp = File+TEXT(".tmp");
    auto& Files = IFileManager::Get();
    Ranch::Loader Check;
    Ranch::Cottage State;
    FGuid Id;
    bool InCab;
    if (Files.FileExists(*File) && !ReadSite(File,Check,State,Id,InCab)) return false;
    if (!Files.MakeDirectory(*RootPath(),true)) return false;
    TArray<uint8> Bytes;
    const auto Base = Rig.Encode();
    Bytes.Append(Base.data(),Base.size());
    FMemoryWriter Out(Bytes,false,true);
    int32 Tag = 0x43595001, Step = int(Plan.Next), Drive = Driving();
    State = Plan;
    Id = Run;
    Out << Tag << Id << Step << State.Garden << State.Wide << State.Finish.Paint << State.Finish.Yard << State.Finish.Furniture << Drive;
    return FFileHelper::SaveArrayToFile(Bytes,*Temp) && ReadSite(Temp,Check,State,Id,InCab) &&
        Files.Move(*File,*Temp,true);
}

bool ACottageSite::Load(Ranch::Loader& Rig)
{
    Ranch::Loader Restored;
    Ranch::Cottage Saved;
    FGuid Id;
    bool InCab;
    if (!ReadSite(Checkpoint(),Restored,Saved,Id,InCab)) return false;
    FString Text;
    const FString Receipt = RootPath()/Id.ToString()/TEXT("Closing.txt");
    const bool Closed = IFileManager::Get().FileExists(*Receipt);
    Ranch::Listing Record;
    int Buyer = 0;
    if (Closed)
    {
        Saved.Next = Task::Finished;
        if (!FFileHelper::LoadFileToString(Text,*Receipt) ||
            !FParse::Value(*Text,TEXT("Garden="),Saved.Garden) || !FParse::Value(*Text,TEXT("Wide="),Saved.Wide) ||
            !FParse::Value(*Text,TEXT("Paint="),Saved.Finish.Paint) || !FParse::Value(*Text,TEXT("Yard="),Saved.Finish.Yard) ||
            !FParse::Value(*Text,TEXT("Stage="),Saved.Finish.Furniture) || !Saved.Valid() ||
            !FParse::Value(*Text,TEXT("Buyer="),Buyer) || Buyer<0 || Buyer>1 ||
            !FParse::Value(*Text,TEXT("First="),Record.Offers[0]) || !FParse::Value(*Text,TEXT("Second="),Record.Offers[1]) ||
            !FParse::Value(*Text,TEXT("Spent="),Record.Cost) || !Record.Ready() || Record.Cost<=0 ||
            !FParse::Value(*Text,TEXT("Rays="),Record.Rays) || Record.Rays<0 || Record.Rays>3) return false;
        Saved.Grade(Restored);
    }
    Plan = Saved;
    Run = Id;
    Rig = MoveTemp(Restored);
    Bids = Record;
    Selected = Buyer;
    Mode = Closed ? EHouseMode::Sold : InCab ? EHouseMode::Drive : EHouseMode::Build;
    Camera = 0;
    Album = Held = false;
    Error.Reset();
    Progress = 0;
    if (Closed) ShowPhotos();
    Rebuild();
    return true;
}
