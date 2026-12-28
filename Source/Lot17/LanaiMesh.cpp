#include "LanaiSite.h"
#include "Components/BoxComponent.h"
#include "LoaderMesh.h"

namespace
{
using Ranch::Job;
using Ranch::Mesh;
using Ranch::Lanai;
using Ranch::Coating;
const Coating Cedar({142,68,23,198},Ranch::Surface::Timber), Heart({92,37,12,206},Ranch::Surface::Timber),
    Pine({189,109,43,201},Ranch::Surface::Timber), Slab({132,131,112,218},Ranch::Surface::Concrete);
const FColor
    Strap(18,26,27,97), Bolt(112,118,111,64), Orange(255,31,3,155),
    Sand(153,93,45,240), Wet(75,82,78,86), Jade(7,45,38,123);

FVector PostBase(const Lanai& Plan, int Index)
{
    return {Index<2 ? 64. : Plan.Depth-14., Index%2 ? 268. : -268.,18};
}

double Height(const Lanai& Plan, double X)
{
    return 272.-24*(X-10)/(Plan.Tail()-10);
}

void Post(Mesh& M, const Lanai& Plan, int Index, double Lift)
{
    const FVector P = PostBase(Plan,Index)+FVector(0,0,Lift);
    const double H = Height(Plan,P.X)-18-8-21;
    M.Box(P+FVector(0,0,H*.5),{18,18,H},Cedar);
    for (int S : {-1,1})
    {
        for (int I=0; I<5; ++I)
        {
            const double Offset = I*3.5-7;
            const double Start = 20+(I*71)%86;
            const FColor Grain = I%2 ? FColor(117,56,19,210) : FColor(161,83,31,210);
            M.Beam(P+FVector(9.*S,Offset,Start),P+FVector(9.*S,Offset+.6,H-13),.26,.16,Grain);
            M.Beam(P+FVector(Offset,9.*S,Start),P+FVector(Offset-.6,9.*S,H-25),.23,.15,Grain);
        }
        M.Box(P+FVector(0,0,S==1 ? H-6 : 6),{19,19,12},Strap);
        for (double Z : {6.,H-6})
            M.Tube(P+FVector(9.*S,0,Z),P+FVector(10.*S,0,Z),1.5,Bolt,6);
    }
}

void Header(Mesh& M, const Lanai& Plan, int Index, double Lift)
{
    const double X = PostBase(Plan,Index*2).X, Z = Height(Plan,X)-18.5+Lift;
    M.Box({X,0,Z},{20,636,21},Cedar);
    for (int I=-4; I<5; ++I)
        M.Beam({X+10,-312.,Z+I*2},{X+10,266.,Z+I*2+.6},.12,.27,I%2 ? Heart : Pine);
    for (double S : {-1.,1.})
    {
        M.Beam({X,268*S,Z-79},{X,199*S,Z-10},13,14,Heart);
        M.Box({X,268*S,Z},{21,19,22},Strap);
        M.Tube({X+10,268*S,Z},{X+11.5,268*S,Z},2,Bolt,6);
    }
}

void Rafter(Mesh& M, const Lanai& Plan, int Index, double Lift, bool Fixed)
{
    const double Y = Plan.RafterY(Index), End = Plan.Tail();
    M.Beam({10,Y,272+Lift},{End,Y,248+Lift},8,16,Index%3 ? Cedar : Pine);
    M.Box({End,Y,248+Lift},{2,8.4,16.2},Heart);
    for (double X : {64.,Plan.Depth-14.})
    {
        const double Z = Height(Plan,X);
        if (!Fixed) continue;
        M.Box({X,Y,Z-6},{12,9,7},Strap);
        M.Tube({X,Y-5,Z-5},{X,Y+5,Z-5},1,Bolt,6);
    }
}

void Panel(Mesh& M, const Lanai& Plan, int Index, double Lift)
{
    const double X = Plan.Tail(), Y = Plan.RafterY(Index)+30;
    for (int I=0; I<5; ++I)
    {
        const double V = Y-24+12*I;
        M.Beam({10,V,281+Lift},{X,V,257+Lift},11.86,2,(I+Index)%3 ? Pine : Cedar);
    }
    M.Beam({9,Y,283+Lift},{X+4,Y,259+Lift},60,2,Jade);
    for (double V : {Y-30,Y})
        M.Beam({9,V,285+Lift},{X+4,V,261+Lift},2,3,Strap);
    M.Box({X+2,Y,252+Lift},{3,60,17},Jade);
}

void Stakes(Mesh& M, Mesh& Faces, double End, bool Chosen)
{
    const FColor Tape = Chosen ? Orange : FColor(72,122,115,201);
    for (double Y : {-305.,305.})
    {
        M.Box({End,Y,36},{5,10,72},Pine);
        M.Box({End,Y,59},{6,11,7},Tape);
        M.Beam({End,Y,60},{End+8,Y-23,55},5,1,Tape);
        M.Beam({12,Y,22},{End,Y,22},.8,.8,Tape);
        if (Chosen)
        {
            Faces.Print({End+2.6,Y-4,7},{End+2.6,Y+4,7},{End+2.6,Y+4,71},{End+2.6,Y-4,71});
        }
    }
    M.Beam({End,-305,22},{End,305,22},.8,.8,Tape);
}

void Forms(Mesh& M, double D, double Lift)
{
    for (double S : {-1.,1.})
    {
        M.Box({10+D*.5,302*S,11+Lift},{D,4,16},Cedar);
        M.Box({10+D*.5*(1+S),0,11+Lift},{4,608,16},Pine);
        for (int I=0; I<6; ++I)
            M.Box({13+(D-6)*I/5,307*S,13+Lift},{5,5,26},Heart);
    }
}

void Surface(Mesh& M, double Length, double Top, Coating Color)
{
    if (Length>0)
        M.Box({10+Length*.5,0,Top-5},{Length,600,10},Color);
}

void Publish(const Mesh& M, UProceduralMeshComponent* Component)
{
    if (M.Points.IsEmpty()) Component->ClearAllMeshSections();
    else M.Send(Component);
}
}

TArray<FVector> ALanaiSite::Vertices() const
{
    TArray<FVector> Result;
    if (auto* Section = Structure->GetProcMeshSection(0))
        for (const auto& V : Section->ProcVertexBuffer)
            Result.Add(V.Position);
    return Result;
}

void ALanaiSite::Rebuild()
{
    for (auto& Bush : Plantings)
        if (Bush.IsValid())
            Bush->SetActorHiddenInGame(Plan.Step>0 && Bush->GetActorLocation().X<Plan.Depth+172);
    Mesh M, Faces;
    const double D = Plan.Depth;
    if (Plan.Step==0 && Building)
    {
        Stakes(M,Faces,310,D==300);
        Stakes(M,Faces,460,D==450);
    }
    if (Plan.Step==1 || Plan.Step==2) Stakes(M,Faces,D+10,true);
    if (Plan.Step>=2 && Plan.Step<4) Surface(M,D,13,Sand);
    if (Plan.Step==3 || Plan.Step==4) Forms(M,D,0);
    if (Plan.Step==4) Surface(M,D,17,Wet);
    if (Plan.Step>=5)
    {
        Surface(M,D,18,Slab);
        for (double Y : {-100.,100.})
            M.Box({10+D*.5,Y,18},{D,.6,.17},FColor(67,68,59,201));
        M.Box({10+D*.5,0,18},{.6,600,.17},FColor(67,68,59,201));
    }
    Floor->SetBoxExtent({D*.5,300,9});
    Floor->SetRelativeLocation({D*.5+10,0,9});
    Floor->SetCollisionEnabled(Plan.Step>=4 ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
    for (int I=0; I<4; ++I)
    {
        const FVector Base = PostBase(Plan,I);
        Columns[I]->SetRelativeLocation(Base+FVector(0,0,102));
        Columns[I]->SetBoxExtent({9,9,102});
        Columns[I]->SetCollisionEnabled(I<Plan.Posts() ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
        if (I<Plan.Posts()) Post(M,Plan,I,0);
    }
    for (int I=0; I<Plan.Beams(); ++I) Header(M,Plan,I,0);
    for (int I=0; I<Plan.Fastened(); ++I) Rafter(M,Plan,I,0,true);
    if (Plan.Next()==Job::Nail) Rafter(M,Plan,Plan.Fastened(),0,false);
    for (int I=0; I<Plan.Panels(); ++I) Panel(M,Plan,I,0);
    Publish(M,Structure);
    Publish(Faces,Labels);
    Animate();
}

void ALanaiSite::Animate()
{
    Mesh M;
    if (Building)
    {
        const double D = Plan.Depth, T = Progress, Lift = (1-T)*96, X = 10+D*T;
        const int Index = Plan.Fastened();
        switch (Plan.Next())
        {
        case Job::Grade:
            Surface(M,D*T,13,Sand);
            M.Box({X,0,25},{12,600,24},Bolt);
            for (int I=-24; I<=24; ++I)
                M.Box({X+5,I*12.,15},{7,4,13},Strap);
            break;
        case Job::Form: Forms(M,D,Lift*.55); break;
        case Job::Pour:
            Surface(M,D*T,17,Wet);
            M.Tube({X,-50,125},{X,-50,16},9,Wet);
            M.Beam({X,-310,218},{X,-50,126},33,12,Strap);
            for (int I=0; I<11; ++I)
                M.Box({X-6,I*50.-250,17},{14,46,3+2*FMath::Sin(T*60+I)},Wet);
            break;
        case Job::Screed:
            Surface(M,D*T,18,Slab);
            M.Box({X,0,24},{8,622,12},Bolt);
            for (double S : {-1.,1.}) M.Beam({X,S*220,30},{X+42,S*220,76},5,5,Strap);
            break;
        case Job::Post: Post(M,Plan,Plan.Posts(),Lift); break;
        case Job::Beam: Header(M,Plan,Plan.Beams(),Lift); break;
        case Job::Mark:
        case Job::Saw:
        {
            const bool Mark = Plan.Next()==Job::Mark;
            const double CX = D+85, End = 170, Start = End-Plan.CutLength();
            for (double Y : {Start+42,End-31})
            {
                M.Box({CX,Y,101},{63,8,8},Heart);
                for (double S : {-1.,1.}) M.Beam({CX+S*15,Y,100},{CX+S*37,Y,1},6,6,Cedar);
            }
            // The saw clears the far edge before the offcut drops.
            const double Fall = Mark ? 0. : FMath::Max(0.,(T-.8)*5);
            M.Box({CX,(Start+End)*.5,109},{16,End-Start,8},Pine);
            M.Box({CX,End+16+Fall*8,109-45*Fall*Fall},{16,32,8},Pine,FRotator(0,0,Fall*60));
            for (int I=0; I<14; ++I)
            {
                const double A = CX-7+I*1.05;
                for (int J=0; J<8; ++J)
                {
                    auto Grain = [&](int K) {
                        return FVector(A+.24*FMath::Sin(K*.86+I*.19),End-64+K*8.,113.03);
                    };
                    M.Beam(Grain(J),Grain(J+1),.08+.04*(I%3),.04,FColor(139,73,31,213));
                }
            }
            if (Mark)
            {
                M.Box({CX-5,End-15,113.2},{3.8,82,.25},FColor(251,159,10));
                for (int I=-55; I<25; ++I)
                    M.Box({CX-6.,End+I,113.5},{I%5 ? 1.1 : 2.8,.19,.12},Strap);
            }
            M.Box({CX,End,113.6},{16,.6,.2},Mark ? Orange : Strap);
            if (Mark)
            {
                const double Y = End+(Crew ? 0 : Pencil);
                M.Tube({CX+7-14*T,Y,114},{CX+22-14*T,Y+3,137},.65,Orange,6);
                M.Box({CX,Y,113.9},{16,.32,.14},Strap);
            }
            else
            {
                const double A = CX-14+28*T;
                M.Tube({A,End-.3,120},{A,End+.3,120},9,Bolt,24);
                M.Box({A,End+2,114},{18,14,.6},Bolt);
                M.Box({A,End+5,122},{12,9,10},Jade);
                M.Tube({A,End+3,121},{A,End+12,121},5.3,Jade,16);
                for (int I=0; I<6; ++I)
                    M.Box({A-4+I*1.6,End+7,127.1},{.6,4,.3},Strap);
                M.Box({A,End+3,132},{14,4,4},Strap);
                for (double S : {-1.,1.}) M.Box({A+S*5,End+3,128},{3,4,8},Jade);
                for (int I=0; I<38 && T>.18 && T<.86; ++I)
                    M.Box({A-16*FMath::Frac(T*4+I*.41),End+FMath::Sin(I*7.)*4,114+FMath::Frac(T*3+I*.83)*11},
                        {.45,.45,.45},Pine);
            }
            break;
        }
        case Job::Set: Rafter(M,Plan,Index,Lift,false); break;
        case Job::Nail:
        {
            const FVector P(D-14,Plan.RafterY(Index),Height(Plan,D-14)+8+7*(1-T));
            M.Box(P+FVector(0,0,15),{10,9,21},Jade);
            M.Box(P+FVector(12,0,8),{26,4,6},Strap);
            M.Box(P+FVector(9,0,20),{22,6,5},Strap);
            M.Tube(P,P+FVector(0,0,6),1.5,Bolt);
            break;
        }
        case Job::Roof: Panel(M,Plan,Plan.Panels(),Lift); break;
        default: break;
        }
    }
    Publish(M,Tools);
}
