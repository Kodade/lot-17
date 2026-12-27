#include "ShedDemolition.h"
#include "Camera/CameraActor.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "EngineUtils.h"
#include "LoaderMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AShedDemolition::AShedDemolition()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("ShedOrigin"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Paint(TEXT("/Game/Lot17/Materials/M_Machine.M_Machine"));
    Finish = Paint.Object;
    Fragments = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Splinters"));
    Fragments->SetupAttachment(RootComponent);
    Fragments->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Fragments->SetMaterial(0,Finish);
}

void AShedDemolition::BeginPlay()
{
    Super::BeginPlay();
    for (TActorIterator<AActor> It(GetWorld()); It; ++It)
    {
        if (It->ActorHasTag(TEXT("Shed")))
            Original.Add(*It);
        if (It->IsA<ACameraActor>() && It->ActorHasTag(TEXT("Doorway")))
        {
            Doorway = It->GetActorTransform();
            HasDoorway = true;
        }
    }
    BuildSections();
    SetActorTickEnabled(false);
}

void AShedDemolition::BuildSections()
{
    // One simple box per rigid body. Battens, fasteners and seams move with the sheet.
    auto Add = [&](const Ranch::Mesh& Mesh, FVector Size, FVector Center, FRotator Rotation, float Mass) {
        auto* Body = NewObject<UBoxComponent>(this);
        const FTransform Home(Rotation,Center);
        Body->InitBoxExtent(Size*.5);
        Body->SetWorldTransform(Home);
        Body->SetCollisionProfileName(TEXT("PhysicsActor"));
        Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetLinearDamping(.86f);
        Body->SetAngularDamping(1.4f);
        Body->SetMassOverrideInKg(NAME_None,Mass);
        Body->RegisterComponent();
        auto* Panel = NewObject<UProceduralMeshComponent>(this);
        Panel->SetupAttachment(Body);
        Panel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Panel->SetMaterial(0,Finish);
        Panel->RegisterComponent();
        Mesh.Send(Panel);
        Body->SetVisibility(false,true);
        Pieces.Add(FSection{Body,Home});
    };
    const FColor Tin(77,100,82,161), Rust(97,26,9,197), Wood(74,35,15,219),
        Roof(24,30,28,128), Trim(170,161,133,179), Dark(31,24,19,158);
    for (double S : {-1.,1.})
    {
        for (int I=0; I<4; ++I)
        {
            const bool Door = I==1 || I==2;
            Ranch::Mesh Wall;
            Wall.Box({0,0,0},{7,122,214},Door ? Trim : Tin);
            for (int N=-4; N<=4; ++N)
                Wall.Box({4,N*12.5,0},{3,3,212},Door ? Tin : Trim);
            for (double Z : {-98.,98.})
                Wall.Box({-5,0,Z},{5,121,10},Wood);
            if (Door)
            {
                const double D = I==1 ? 1 : -1;
                Wall.Beam({8,-D*54,91},{8,D*54,-91},9,8,Wood);
                for (double Z : {-94.,94.})
                    Wall.Box({8,0,Z},{8,121,9},Wood);
                Wall.Box({10,51*D,0},{6,11,26},Dark);
            }
            else
                Wall.Box({5,0,101},{6,122,10},Rust);
            Add(Wall,{15,118,211},{715+S*187,(I-1.5)*123,129},FRotator(0,S<0?180:0,0),Door?46:32);
        }
        for (int I=-1; I<=1; ++I)
        {
            Ranch::Mesh Side;
            Side.Box({0,0,0},{7,115,214},Tin);
            for (int N=-3; N<=3; ++N)
                Side.Box({4,N*16.,0},{3,3,211},Trim);
            for (double Z : {-100.,100.})
                Side.Box({2,0,Z},{10,115,9},Rust);
            Side.Box({-6,0,0},{7,8,213},Wood);
            Add(Side,{12,111,210},{715.+I*116,S*250,129},FRotator(0,S*90,0),32);

            Ranch::Mesh Sheet;
            Sheet.Box({0,0,0},{214,181,6},Roof);
            for (int K=-4; K<=4; ++K)
                Sheet.Box({0,K*19.,3},{212,3,4},Rust);
            for (double Y : {-71.,71.})
                Sheet.Box({0,Y,-5},{214,6,7},Wood);
            Add(Sheet,{208,176,9},{715+S*104,182.*I,265},FRotator(-12*S,0,0),38);
        }
        for (double T : {-1.,1.})
        {
            Ranch::Mesh Post;
            Post.Box({0,0,0},{11,11,219},Wood);
            Post.Box({S*6,0,0},{2,13,215},Trim);
            Add(Post,{11,11,217},{715+173*S,230*T,130},FRotator::ZeroRotator,21);
        }
    }
    for (int I=0; I<5; ++I)
    {
        Ranch::Mesh Skid;
        for (int N=-2; N<=2; ++N)
            Skid.Box({0,N*20.,3},{378,19.6,5},Wood);
        for (double X : {-152.,152.})
            Skid.Box({X,0,-3},{11,98,11},Dark);
        Add(Skid,{373,96,13},{715,(I-2)*101.,10},FRotator::ZeroRotator,54);
    }
}

void AShedDemolition::SetBroken(bool Value)
{
    Broken = Value;
    for (auto& Actor : Original)
    {
        if (!Actor.IsValid())
            continue;
        Actor->SetActorEnableCollision(!Value);
        Actor->SetActorHiddenInGame(Value);
    }
    SetActorTickEnabled(Value);
}

bool AShedDemolition::Strike(UBoxComponent* Tool, FVector Velocity)
{
    if (Broken || Velocity.SizeSquared() < 1)
        return false;
    // Query the actual solid walls. Neither proximity nor a timer counts as contact.
    TArray<FOverlapResult> Hits;
    const FVector P = Tool->GetComponentLocation();
    GetWorld()->OverlapMultiByObjectType(Hits,P,Tool->GetComponentQuat(),
        FCollisionObjectQueryParams::AllObjects,FCollisionShape::MakeBox(Tool->GetScaledBoxExtent()),
        FCollisionQueryParams(SCENE_QUERY_STAT(LoaderStrike),false,Tool->GetOwner()));
    for (const auto& Hit : Hits)
    {
        if (!Hit.GetActor() || !Hit.GetActor()->ActorHasTag(TEXT("Shed")))
            continue;
        if (Hit.GetComponent()->GetClosestPointOnCollision(P,Impact)<0)
            Impact = P;
        Direction = Velocity.GetSafeNormal();
        Force = FMath::Clamp(Velocity.Size(),95.,265.);
        Age = 0;
        SetBroken(true);
        for (auto& Section : Pieces)
        {
            const FVector Center = Section.Home.GetLocation();
            Section.Delay = FVector::Distance(Center,Impact)/1250.f;
            Section.Body->SetVisibility(true,true);
        }
        UE_LOG(LogTemp,Display,TEXT("Lot17 impact %s direction %s speed %.1f"),*Impact.ToString(),*Direction.ToString(),Force);
        return true;
    }
    return false;
}

void AShedDemolition::Release(FSection& Section, int Index)
{
    // Support fails outwards from the strike. Chaos handles the flight and contacts.
    UBoxComponent* Body = Section.Body;
    const FVector Offset = Section.Home.GetLocation()-Impact;
    const double Transfer = FMath::Clamp(1.-Offset.Size()/785.,.18,1.);
    const FVector Away = Offset.GetSafeNormal2D();
    const FVector Push = Direction*Force*1.75 + Away*175;
    const FVector Fall = (Away + Direction*.9).GetSafeNormal2D();
    const double Level = Section.Home.GetLocation().Z;
    const double Spin = Level<30 ? 40. : (Level>235 ? 108. : 227.);
    Body->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Body->SetSimulatePhysics(true);
    Body->SetPhysicsLinearVelocity(Push*Transfer + FVector(0,0,(Level>235 ? 38. : 133.)*Transfer));
    Body->SetPhysicsAngularVelocityInDegrees(FVector::CrossProduct(FVector::UpVector,Fall)*Spin
        + FVector(0,0,((Index*47)%113-56)*Transfer));
    Section.Released = true;
}

void AShedDemolition::Scatter()
{
    Ranch::Mesh Dust;
    FRandomStream Rng(714);
    for (int I=0; I<126; ++I)
    {
        const float T = FMath::Max(0.f,Age - Rng.FRandRange(0,.34f));
        const FVector Start = Impact+FVector(Rng.FRandRange(-64,64),Rng.FRandRange(-64,64),Rng.FRandRange(20,103));
        const FVector V = Direction*Force + FVector(Rng.FRandRange(-285,285),Rng.FRandRange(-285,285),Rng.FRandRange(80,360));
        const FVector P = Start + V*T - FVector(0,0,490*T*T);
        const double Length = Rng.FRandRange(3,23);
        Dust.Box(P,{Length,2.,2.},I%3 ? FColor(89,43,14,230) : FColor(149,144,126,195),
            FRotator(T*450,I*33,T*120));
    }
    Dust.Send(Fragments);
    Fragments->SetVisibility(true);
}

void AShedDemolition::Tick(float Seconds)
{
    Super::Tick(Seconds);
    Age += Seconds;
    for (int I=0; I<Pieces.Num(); ++I)
    {
        FSection& Section = Pieces[I];
        if (!Section.Released && Age >= Section.Delay)
            Release(Section,I);
    }
    if (Age<1.5f)
        Scatter();
    else
    {
        Fragments->SetVisibility(false);
        SetActorTickEnabled(false);
    }
}

bool AShedDemolition::CanSave() const
{
    if (!Broken)
        return true;
    for (const auto& S : Pieces)
        if (!S.Released || S.Body->GetPhysicsLinearVelocity().SizeSquared()>100 ||
            S.Body->GetPhysicsAngularVelocityInDegrees().SizeSquared()>100)
            return false;
    return true;
}

void AShedDemolition::Snapshot(TArray<FTransform>& Poses) const
{
    Poses.Reset();
    if (Broken)
        for (const auto& S : Pieces)
            Poses.Add(S.Body->GetComponentTransform());
}

void AShedDemolition::HaulAway()
{
    SetBroken(true);
    SetActorTickEnabled(false);
    Fragments->SetVisibility(false);
    for (auto& Section : Pieces)
    {
        Section.Body->SetSimulatePhysics(false);
        Section.Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Section.Body->SetVisibility(false,true);
        Section.Released = true;
    }
}

void AShedDemolition::Restore(const TArray<FTransform>& Poses)
{
    const bool Down = !Poses.IsEmpty();
    SetBroken(Down);
    Age = 2;
    Fragments->SetVisibility(false);
    for (int I=0; I<Pieces.Num(); ++I)
    {
        auto& Section = Pieces[I];
        UBoxComponent* Body = Section.Body;
        Body->SetSimulatePhysics(false);
        Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetWorldTransform(Down ? Poses[I] : Section.Home,false,nullptr,ETeleportType::TeleportPhysics);
        Body->SetVisibility(Down,true);
        Section.Released = Down;
        if (Down)
        {
            Body->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
            Body->SetSimulatePhysics(true);
            Body->PutRigidBodyToSleep();
        }
    }
}
