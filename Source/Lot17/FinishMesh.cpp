#include "LakeviewSale.h"
#include "LoaderMesh.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"

namespace Staging
{
using Ranch::Mesh;
const FColor Teak(115,51,17,180), Cane(174,105,47,173), Ocean(5,73,69,192), Canvas(227,210,159,205),
    Charcoal(8,12,12,98), Clay(182,42,12,182), Leaf(20,74,10,200);

void Pot(Mesh& M, FVector P, double R)
{
    M.Tube(P,P+FVector(0,0,R*1.35),R,Clay,16);
    M.Tube(P+FVector(0,0,R*1.15),P+FVector(0,0,R*1.4),R*1.08,Cane,16);
    P.Z+=R*1.4;
    M.Tube(P,P+FVector(0,0,.5),R*.90,Charcoal);
    for (int I=0; I<19; ++I)
    {
        const FVector D = FRotator(0,137.5*I,0).Vector();
        const FVector B = P+D*R*.75+FVector(0,0,R*1.6);
        const FVector Side(-D.Y*R*.32,D.X*R*.32,0);
        const FVector Tip = B+D*R*(1.1+.3*(I%3))+FVector(0,0,R*((I%5)*.48-.75));
        M.Face(P,B-Side,Tip,B+Side,I%2 ? Leaf : FColor(49,104,19,216));
    }
}

void Chair(Mesh& M, FVector P, double Yaw, bool Dining)
{
    const FRotator R(0,Yaw,0);
    auto Box = [&](FVector Offset,FVector Dimensions,FColor Color) {
        M.Box(P+R.RotateVector(Offset),Dimensions,Color,R);
    };
    const double W = Dining ? 24 : 36;
    for (double S : {-1.,1.})
    {
        for (double D : {-1.,1.}) Box({D*22,S*W,21},{4,4,42},Teak);
        Box({-25,S*W,63},{5,5,55},Teak);
        Box({0,S*W,60},{56,4,4},Cane);
        Box({23,S*W,51},{4,4,19},Teak);
    }
    Box({0,0,39},{54,W*2+3,5},Teak);
    Box({0,0,46},{51,W*2-2,10},Canvas);
    for (int I=0; I<6; ++I)
        Box({-25,0,53.+I*7},{4,W*2,5},Cane);
    if (!Dining)
    {
        Box({-18,0,69},{12,W*2-4,39},Ocean);
        Box({-8,16,64},{12,25,25},Clay);
    }
}

void Furniture(Mesh& M, const FVector& P, bool Dining)
{
    const double H = Dining ? 75 : 45;
    M.Box(P+FVector(0,0,.5),{226,217,1},Ocean);
    for (int I=-13; I<=13; ++I)
        M.Box(P+FVector(I*8.,0,1),{2,213,.25},I%4 ? FColor(11,87,82,183) : Canvas);
    for (double X : {-1.,1.})
    {
        for (double Y : {-1.,1.})
            M.Box(P+FVector(X*39,Y*28,H*.5),{5,5,H},Teak);
        Chair(M,P+FVector(83*X,0,1),X>0 ? 180 : 0,Dining);
        if (Dining) Chair(M,P+FVector(0,78*X,1),X>0 ? -90 : 90,true);
    }
    for (int I=-4; I<=4; ++I)
        M.Box(P+FVector(11.*I,0,H),{10.6,79,5},I%3 ? Cane : Teak);
    Pot(M,P+FVector(0,0,H+2.5),7);
    for (double X : {-1.,1.})
    {
        if (Dining) M.Tube(P+FVector(X*32,0,H+2.5),P+FVector(X*32,0,H+4),12,Canvas,20);
        M.Tube(P+FVector(X*33,23,H+2.5),P+FVector(X*33,23,H+15),4,Ocean);
    }
}

// Two 0.6 x 5 m border beds take exactly six square metres from the dog run.
void Border(Mesh& M,double X,double Side)
{
    const double W = Ranch::Listing::BedWidth, L = Ranch::Listing::BedLength;
    const double Y = Side*(300-W/2);
    M.Box({X+L/2,Y,6},{L,W,10},FColor(38,19,8,221));
    for (double S : {-1.,1.})
        M.Box({X+L/2,Y+S*W*.5,7},{L,4,14},Teak);
    for (int I=0; I<30; ++I)
    {
        FVector P(X+10+I*16,Y+15*FMath::Sin(I*2.4),11);
        for (int J=0; J<7; ++J)
        {
            const FVector D = FRotator(0,51.*J+I*10.,0).Vector();
            const FVector B = P+D*9+FVector(0,0,22);
            const FVector S(-D.Y*6,D.X*6,0);
            M.Face(P,B-S,B+D*16+FVector(0,0,(I+J)%4*6.),B+S,J%2 ? Leaf : FColor(62,111,15,216));
        }
        for (int J=0; J<3; ++J)
        {
            const FVector Bud = P+FVector(8.*J-8,J%2 ? -6. : 6.,38.+(I+J)%5*3.);
            M.Tube(P,Bud,.6,Leaf,4);
            M.Tube(Bud,Bud+FVector(0,0,5),5,I%3 ? FColor(245,37,5,172) : FColor(255,168,9,172),6);
        }
    }
}
}

void ALakeviewSale::DressYard()
{
    using namespace Staging;
    for (const auto& Wall : Walls)
        Wall.Key->SetMaterial(0,Picks.Paint ? Colors[Picks.Paint-1] : Wall.Value);
    for (auto& Plant : OldYard)
        if (Plant.IsValid()) Plant->SetActorHiddenInGame(Picks.Yard!=0);
    Mesh M;
    const double D = Built.Depth;
    if (Picks.Yard)
    {
        // Cover the practice track and replace the old stepping stones with sod.
        FRandomStream Grass(1704);
        const double RunLength = Ranch::Listing::GardenLength-D;
        for (int I=0; I<12; ++I)
        {
            const double X = D+10+RunLength*(I+.5)/12;
            M.Box({X,0,1},{RunLength/12+.02,600,3},I%2 ? FColor(53,96,17,242) : FColor(58,102,19,242));
        }
        for (int I=0; I<2200; ++I)
        {
            const FVector P(Grass.FRandRange(D+11,1509.),Grass.FRandRange(-299.,299.),2.5);
            M.Face(P,P+FVector(1.2,0,0),P+FVector(0,1,Grass.FRandRange(2.f,5.f)),P,
                I%3 ? FColor(80,128,32,234) : Leaf);
        }
        if (Picks.Yard==2)
            for (double S : {-1.,1.}) Border(M,D+24,S);
        for (double S : {-1.,1.}) Pot(M,{D+36,S*337,0},24);
    }

    const FVector Center(D*.5+12,135,18);
    if (Picks.Furniture)
    {
        Furniture(M,Center,Picks.Furniture==2);
        Chair(M,{Center.X,-191,19},39,false);
        Pot(M,{Center.X-72,-224,18},17);
    }
    Table->SetRelativeLocation(Center+FVector(0,0,49));
    Table->SetBoxExtent({109,Picks.Furniture==2 ? 105. : 45.,49});
    Seat->SetRelativeLocation({Center.X,-191,64});
    Seat->SetBoxExtent({41,41,45});
    for (auto* Box : {Table,Seat})
        Box->SetCollisionEnabled(Picks.Furniture ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);

    const bool Listed = Mode==EMarket::Offers || Sold();
    if (Listed)
    {
        const FVector CenterSign(D+190,353,113);
        const FVector Right(-.912,-.410,0), Up(0,0,1);
        const FVector Pole = CenterSign-Right*74;
        M.Box({Pole.X,Pole.Y,89},{9,9,178},Canvas);
        M.Beam(Pole-Right*14+Up*49,CenterSign+Right*77+Up*49,9,9,Canvas);
        for (double S : {-1.,1.})
            M.Tube(CenterSign+Right*43*S+Up*31,CenterSign+Right*43*S+Up*48,1,Charcoal);
        auto Print = [&](UProceduralMeshComponent* Panel,FVector P,double W,double H) {
            Mesh PrintMesh;
            PrintMesh.Face(P-Right*W-Up*H,P+Right*W-Up*H,P+Right*W+Up*H,P-Right*W+Up*H,FColor::White);
            PrintMesh.UV.Append({{0,1},{1,1},{1,0},{0,0}});
            PrintMesh.Send(Panel);
        };
        Print(Sign,CenterSign,61,30.5);
        if (Sold()) Print(Rider,CenterSign-Up*49,57,14.25);
    }
    Sign->SetVisibility(Listed);
    Rider->SetVisibility(Sold());
    if (M.Points.IsEmpty()) Yard->ClearAllMeshSections();
    else M.Send(Yard);
}
