#include "LakeviewSale.h"
#include "Camera/CameraTypes.h"
#include "Components/BoxComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "ImageUtils.h"
#include "LoaderMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/ConstructorHelpers.h"

ALakeviewSale::ALakeviewSale()
{
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Property"));
    auto Mesh = [&](const TCHAR* Name, const TCHAR* Material) {
        auto* M = CreateDefaultSubobject<UProceduralMeshComponent>(Name);
        M->SetupAttachment(RootComponent);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        ConstructorHelpers::FObjectFinder<UMaterialInterface> Finish(Material);
        M->SetMaterial(0,Finish.Object);
        return M;
    };
    Yard = Mesh(TEXT("Landscape"),TEXT("/Game/Lot17/Materials/M_Machine"));
    Sign = Mesh(TEXT("For sale"),TEXT("/Game/Lot17/Signs/M_ForSale"));
    Rider = Mesh(TEXT("Sold"),TEXT("/Game/Lot17/Signs/M_Sold"));
    auto Hull = [&](const TCHAR* Name) {
        auto* Box = CreateDefaultSubobject<UBoxComponent>(Name);
        Box->SetupAttachment(RootComponent);
        Box->SetCollisionProfileName(TEXT("BlockAll"));
        Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        return Box;
    };
    Table = Hull(TEXT("Table"));
    Seat = Hull(TEXT("Seat"));
}

void ALakeviewSale::BeginPlay()
{
    Super::BeginPlay();
    Run = FGuid::NewGuid();
    for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
    {
        auto* Part = It->GetStaticMeshComponent();
        const FVector P = It->GetActorLocation();
        if (P.X<=0 && Part->GetMaterial(0) && Part->GetMaterial(0)->GetFName()==TEXT("MI_Stucco"))
            Walls.Add(Part,Part->GetMaterial(0));
        const UStaticMesh* Mesh = Part->GetStaticMesh();
        if (Mesh && P.X>=470 && P.X<=1590 && FMath::Abs(P.Y)<405 &&
            (Mesh->GetFName()==TEXT("SM_Palmettos") || Mesh->GetFName()==TEXT("SM_WildGrass")))
            OldYard.Add(*It);
    }
    if (Walls.Num())
    {
        for (auto Tint : {FLinearColor(.85f,.77f,.56f),FLinearColor(.15f,.43f,.37f)})
        {
            auto* Material = UMaterialInstanceDynamic::Create(Walls.CreateConstIterator().Value(),this);
            Material->SetVectorParameterValue(TEXT("Color"),Tint);
            Colors.Add(Material);
        }
    }
    TArray<FString> Folders;
    auto& Files = IFileManager::Get();
    Files.FindFiles(Folders,*(AlbumRoot()/TEXT("*")),false,true);
    FDateTime Newest = FDateTime::MinValue();
    for (const auto& Name : Folders)
    {
        FGuid Id;
        FClosing Record;
        const FDateTime When = Files.GetTimeStamp(*(AlbumRoot()/Name/TEXT("Closing.txt")));
        if (When>Newest && FGuid::ParseExact(Name,EGuidFormats::Digits,Id) && ReadClosing(Id,Record))
        {
            Latest = Record;
            Newest = When;
        }
    }
    if (Latest.Id.IsValid()) ShowRecord(Latest);
}

void ALakeviewSale::Start(const FTransform& Camera)
{
    Door = Camera;
    if (Before.IsEmpty()) Photo(this,Door,Before);
}

void ALakeviewSale::Open(const Ranch::Lanai& Plan)
{
    if (Plan.Next()!=Ranch::Job::Enjoy || Sold()) return;
    Built = Plan;
    CloseView = false;
    Mode = EMarket::Finish;
    Refresh();
}

void ALakeviewSale::Refresh()
{
    Error.Reset();
    DressYard();
    Price = Ranch::Appraise(Built,Picks,ClearRays());
    Selected = Price.Best();
}

void ALakeviewSale::Choose(int Slot)
{
    if (Mode==EMarket::Offers && Slot<2)
    {
        Selected = Slot;
        return;
    }
    if (Mode!=EMarket::Finish) return;
    int32& Choice = Slot==0 ? Picks.Paint : Slot==1 ? Picks.Yard : Picks.Furniture;
    Choice = Choice==1 ? 2 : 1;
    Refresh();
}

void ALakeviewSale::List()
{
    if (Mode!=EMarket::Finish) return;
    if (!Picks.Ready())
    {
        Error = TEXT("Choose paint, a yard and furniture first");
        return;
    }
    Mode = EMarket::Offers;
    Refresh();
}

void ALakeviewSale::View(FMinimalViewInfo& Out) const
{
    if (CloseView)
    {
        Out.Location = {Built.Depth+189.,-251,176};
        Out.Rotation = (FVector(101,15,117)-Out.Location).Rotation();
        Out.FOV = 74;
    }
    else
    {
        Out.Location = {Built.Depth+598.,-592,337};
        Out.Rotation = (FVector(Built.Depth*.57,-60,132)-Out.Location).Rotation();
        Out.FOV = 67;
    }
}

int ALakeviewSale::ClearRays() const
{
    int Count = 0;
    const FVector Eye = Door.GetLocation();
    for (double Side : {-285.,0.,285.})
    {
        const FVector Target = Eye+Door.GetRotation().RotateVector({1900,Side,0});
        Count += !GetWorld()->LineTraceTestByChannel(Eye,Target,ECC_Visibility);
    }
    return Count;
}

void ALakeviewSale::Reset()
{
    Mode = EMarket::Closed;
    Picks = {};
    Built = {};
    Album = CloseView = false;
    Run = FGuid::NewGuid();
    Error.Reset();
    DressYard();
}

void ALakeviewSale::Restore(const FGuid& Id, Ranch::Finishes Choices, Ranch::Lanai& Plan)
{
    Reset();
    Run = Id;
    FClosing Record;
    // Loading an earlier checkpoint of a sold run must not mint another sale.
    if (ReadClosing(Id,Record))
    {
        Plan = {Record.Depth,Ranch::Lanai::Complete};
        Built = Plan;
        Picks = Record.Choices;
        Mode = EMarket::Sold;
        Price = Record.Price;
        Selected = Record.Buyer;
        ShowRecord(Record);
        DressYard();
    }
    else if (Choices.Cents())
    {
        Picks = Choices;
        Open(Plan);
    }
}

// Capture the same lens without the HUD, independent of the player's monitor.
bool ALakeviewSale::Photo(AActor* Owner, const FTransform& Camera, TArray64<uint8>& Bytes, float Exposure)
{
    auto* Target = NewObject<UTextureRenderTarget2D>(Owner);
    Target->InitCustomFormat(1280,720,PF_B8G8R8A8,false);
    Target->UpdateResourceImmediate(true);
    auto* Capture = NewObject<USceneCaptureComponent2D>(Owner);
    Capture->bCaptureEveryFrame = false;
    Capture->bCaptureOnMovement = false;
    Capture->TextureTarget = Target;
    Capture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
    Capture->FOVAngle = 85;
    // Use the same indirect lighting as the walk camera, including the shaded porch.
    Capture->bAlwaysPersistRenderingState = true;
    auto& Post = Capture->PostProcessSettings;
    Post.bOverride_DynamicGlobalIlluminationMethod = true;
    Post.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::Lumen;
    Post.bOverride_AutoExposureBias = true;
    Post.AutoExposureBias = Exposure;
    Capture->SetWorldTransform(Camera);
    Capture->RegisterComponent();
    Capture->CaptureScene(); // Warm the indirect light history before reading the frame.
    Capture->CaptureScene();
    TArray<FColor> Pixels;
    const bool Read = Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels);
    Capture->DestroyComponent();
    if (!Read || Pixels.Num()!=1280*720) return false;
    for (auto& P : Pixels) P.A = 255;
    FImageUtils::PNGCompressImageArray(1280,720,Pixels,Bytes);
    return !Bytes.IsEmpty();
}

FString ALakeviewSale::AlbumRoot()
{
    return FPaths::ProjectSavedDir() / (FParse::Param(FCommandLine::Get(),TEXT("Lot17SaleTest"))
        ? TEXT("SaleTestAlbum") : TEXT("LakeviewAlbum"));
}

FString ALakeviewSale::Folder() const
{
    return AlbumRoot()/Run.ToString();
}

bool ALakeviewSale::ReadClosing(const FGuid& Id, FClosing& Record)
{
    FString Receipt;
    const FString Path = AlbumRoot()/Id.ToString()/TEXT("Closing.txt");
    if (!FFileHelper::LoadFileToString(Receipt,*Path)) return false;
    Record.Id = Id;
    auto& PicksRead = Record.Choices;
    if (!FParse::Value(*Receipt,TEXT("Depth="),Record.Depth) ||
        !FParse::Value(*Receipt,TEXT("Paint="),PicksRead.Paint) ||
        !FParse::Value(*Receipt,TEXT("Yard="),PicksRead.Yard) ||
        !FParse::Value(*Receipt,TEXT("Stage="),PicksRead.Furniture) ||
        !FParse::Value(*Receipt,TEXT("Buyer="),Record.Buyer) ||
        !FParse::Value(*Receipt,TEXT("Rays="),Record.Rays) || Record.Buyer<0 || Record.Buyer>1) return false;
    Record.Price = Ranch::Appraise({Record.Depth,Ranch::Lanai::Complete},PicksRead,Record.Rays);
    if (!Record.Price.Ready()) return false;
    // A balance change in a future build must not rewrite the player's proceeds.
    auto& Snapshot = Record.Price;
    return FParse::Value(*Receipt,TEXT("First="),Snapshot.Offers[0]) &&
        FParse::Value(*Receipt,TEXT("Second="),Snapshot.Offers[1]) &&
        FParse::Value(*Receipt,TEXT("Spent="),Snapshot.Cost) && Snapshot.Cost>0 && Snapshot.Ready();
}

void ALakeviewSale::ShowRecord(const FClosing& Record)
{
    Latest = Record;
    const FString Path = AlbumRoot()/Record.Id.ToString();
    BeforeImage = FImageUtils::ImportFileAsTexture2D(Path/TEXT("Before.png"));
    AfterImage = FImageUtils::ImportFileAsTexture2D(Path/TEXT("After.png"));
}

void ALakeviewSale::Accept()
{
    if (Mode!=EMarket::Offers || !Price.Ready()) return;
    auto& Files = IFileManager::Get();
    const FString Dir = Folder(), Receipt = Dir/TEXT("Closing.txt"), Temp = Dir/TEXT("Closing.tmp");
    const FString Summary = FString::Printf(TEXT("Lakeview Ranch   |   Lot 17\nSold $%d   Costs $%d   Net $%d\n")
        TEXT("Depth=%d Paint=%d Yard=%d Stage=%d Buyer=%d Rays=%d\nFirst=%d Second=%d Spent=%d\n"),
        Price.Offers[Selected]/100,Price.Cost/100,Price.Net(Selected)/100,
        Built.Depth,Picks.Paint,Picks.Yard,Picks.Furniture,Selected,Price.Rays,Price.Offers[0],Price.Offers[1],Price.Cost);
    TArray64<uint8> After;
    // Only the final receipt commits the sale. Interrupted photo writes can be retried.
    if (Files.FileExists(*Receipt) || Before.IsEmpty() || !Photo(this,Door,After) ||
        !Files.MakeDirectory(*Dir,true) || !FFileHelper::SaveArrayToFile(Before,*(Dir/TEXT("Before.png"))) ||
        !FFileHelper::SaveArrayToFile(After,*(Dir/TEXT("After.png"))) ||
        !FFileHelper::SaveStringToFile(Summary,*Temp) || !Files.Move(*Receipt,*Temp,false))
    {
        Error = TEXT("Could not save this sale. Check the album folder.");
        return;
    }
    Mode = EMarket::Sold;
    Error.Reset();
    ShowRecord({Run,Picks,Built.Depth,Selected,Price.Rays,Price});
    DressYard();
}
