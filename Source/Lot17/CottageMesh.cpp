#include "CottageSite.h"
#include "LoaderMesh.h"
#include "Components/PointLightComponent.h"

namespace CypressGeometry
{
using Ranch::Task;
using Ranch::Mesh;
using Ranch::Cottage;

using Ranch::Surface;
using Ranch::Coating;
const Coating Pine({180,98,37,210},Surface::Timber), Heart({90,39,13,209},Surface::Timber),
    Teak({119,56,22,190},Surface::Timber), Cement({148,145,128,216},Surface::Concrete),
    Oak({103,54,24,174},Surface::Oak), Lit({255,192,116,124},Surface::Lit);
const FColor
    Cream(231,212,164,210), White(241,235,208,196), Ink(12,19,22,110), Steel(39,61,65,91),
    Turquoise(8,80,77,178), Sky(38,104,121,195), Ochre(235,91,9,171), Sand(151,88,42,230),
    Palm(36,92,35,225);

struct Opening
{
    double Center, Width, Sill;
};

// Each panel uses local Y along its bottom plate and +X toward the exterior.
// Pitch around that plate, including all studs, trimmers, headers and sills.
void Wall(Mesh& M, Mesh& Glass, const Cottage& H, int Index, double Lift)
{
    static const FVector Sills[] = {{450,0,22},{-450,0,22},{0,-400,22},{0,400,22}};
    static const double Yaw[] = {0,180,-90,90};
    const FRotator R(90*(1-Lift),Yaw[Index],0);
    const double Edge = Index<2 ? 392 : 458;
    auto Box = [&](double X,double Y,double Z,double D,double W,double Height,Coating C) {
        M.Box(Sills[Index]+R.RotateVector({X,Y,Z}),{D,W,Height},C,R);
    };
    const bool Skin = H.Next>Task::Siding, Glazed = H.Next>Task::Openings;
    const Coating Paint(H.Finish.Paint==1 ? FColor(39,114,108,205) : FColor(212,180,124,215),Surface::Timber);
    auto Panel = [&](double L,double B,double End,double Top) {
        if (End<=L || Top<=B) return;
        const double Mid = (L+End)/2, Width = End-L;
        if (!Skin)
        {
            for (double Y=L+2; Y<End-2; Y+=41)
                Box(0,Y,(B+Top)/2,13,4,Top-B,Pine);
            Box(0,End-2,(B+Top)/2,13,4,Top-B,Pine);
            for (double Z : {B+2,Top-2}) Box(0,Mid,Z,14,Width,4,Heart);
            return;
        }
        Box(0,Mid,(B+Top)/2,15,Width,Top-B,Cream);
        Box(8,Mid,(B+Top)/2,2,Width,Top-B,Paint);
        for (double Y=L+9; Y<End-2; Y+=23)
            Box(10,Y,(B+Top)/2,3,3,Top-B,Paint);
        if (B==0) Box(-8,Mid,6,3,Width,12,White);
    };
    double At = -Edge;
    auto Cut = [&](Opening O) {
        const double W = O.Width, Y = O.Center, L = Y-W/2, End = Y+W/2;
        Panel(At,0,L,270);
        Panel(L,0,End,O.Sill);
        Panel(L,222,End,270);
        At = End;
        if (!Skin)
        {
            Box(0,Y,232,15,W+16,20,Teak);
            for (double S : {-1.,1.}) Box(0,Y+S*(W/2+4),111,14,8,222,Pine);
        }
        if (!Glazed) return;
        for (double S : {-1.,1.}) Box(0,Y+S*(W/2+1),111,26,9,222,White);
        Box(0,Y,224,28,W+16,12,White);
        if (O.Sill==0)
        {
            // Open leaf along the inside of the vestibule.
            Box(-61,L+5,108,118,5,216,Heart);
            for (int J=0; J<8; ++J) Box(-10-J*14,L+8,108,13,2,206,Teak);
            Box(-105,L+14,104,5,10,24,Ink);
            return;
        }
        const double Height = 222-O.Sill;
        Box(0,Y,O.Sill,29,W+17,9,White);
        for (double S : {-1.,1.})
        {
            Box(0,Y+S*(W/2-6),222-Height/2,9,5,Height,Ink);
            Box(0,Y,222-Height/2+S*(Height/2-5),9,W-8,5,Ink);
            Box(0,Y+S*W*.28,222-Height/2,6,3,Height,Ink);
        }
        Box(0,Y,184,6,W,3,Ink);
        Glass.Box(Sills[Index]+R.RotateVector({0,Y,222-Height/2}),{.6,W-9,Height-10},FColor::White,R);
    };
    if (Index==0) { Cut({-145,double(H.Window()),61}); Cut({254,144,87}); }
    if (Index==1) { Cut({-252,98,146}); Cut({110,124,0}); Cut({297,100,91}); }
    if (Index==2) { Cut({-196,142,117}); Cut({161,204,78}); }
    if (Index==3) { Cut({-231,156,85}); Cut({246,118,140}); }
    Panel(At,0,Edge,270);
    Box(0,0,268,17,Edge*2,6,Skin ? White : Heart);
    if (Skin)
        for (double S : {-1.,1.}) Box(8,S*(Edge-5),135,12,11,270,White);
}

void Partition(Mesh& M)
{
    auto Panel = [&](double Left,double Right) {
        M.Box({(Left+Right)/2,92,157},{Right-Left,12,270},Cream);
        M.Box({(Left+Right)/2,92,29},{Right-Left,16,14},White);
    };
    Panel(-445,-289);
    Panel(-171,1);
    Panel(119,445);
    M.Box({-41,244,157},{12,300,270},Cream);
    for (double Door : {-230.,60.})
    {
        M.Box({Door,92,269},{118,12,46},Cream);
        M.Box({Door,92,249},{132,20,10},White);
        for (double S : {-1.,1.}) M.Box({Door+S*59,92,134},{9,18,224},White);
    }
}

void Truss(Mesh& M,double X,double Z)
{
    M.Box({X,0,Z},{6,802,13},Teak);
    M.Box({X,0,Z+89},{7,9,178},Pine);
    for (double S : {-1.,1.})
    {
        M.Beam({X,0,Z+182},{X,S*453,Z-18},9,13,Pine);
        M.Beam({X,0,Z+6},{X,S*199,Z+90},6,10,Teak);
        M.Beam({X,S*200,Z+90},{X,S*200,Z},6,10,Teak);
        M.Box({X,S*390,Z+5},{9,19,21},Steel);
    }
}

void Roof(Mesh& M, bool Metal, double Length)
{
    const double X = -510+Length/2;
    for (double S : {-1.,1.})
    {
        const FRotator Tilt(0,0,S*23.82);
        M.Box({X,S*227,394},{Length,503,10},Metal ? Steel : Teak,Tilt);
        if (Metal)
        {
            for (double P=-502; P<Length-510; P+=34)
                M.Box({P,S*230,400},{3,504,5},Ink,Tilt);
            M.Box({X,S*456,292},{Length,12,24},White);
            for (double End : {-1.,1.})
                M.Box({End*510,S*226,386},{14,510,22},White,Tilt);
        }
    }
    if (Metal) M.Box({X,0,500},{Length,24,10},Ink);
}

// Counter and shaker doors, with a real opening over the sink.
void Kitchen(Mesh& M)
{
    const FColor Brass(169,100,33,70), Porcelain(200,216,206,89), Jade(10,66,61,157);
    for (int I=0; I<6; ++I)
    {
        const double X = -363.+I*62;
        M.Box({X,-362,29},{62,54,10},Ink);
        M.Box({X,-358,73},{61.5,62,78},Turquoise);
        M.Box({X,-326,62},{58,3,54},Jade);
        for (double S : {-1.,1.})
        {
            M.Box({X+25*S,-324,62},{7,3,54},Turquoise);
            M.Box({X,-324,62+23*S},{45,3,8},Turquoise);
            M.Tube({X+9*S,-324,101},{X+9*S,-320,101},.8,Brass);
        }
        M.Box({X,-325,101},{59,4,21},Jade);
        M.Tube({X-12,-320,101},{X+12,-320,101},1.1,Brass);
        if (I==0 || I>=4)
        {
            M.Box({X,-374,222},{61,36,87},White);
            for (double S : {-1.,1.})
            {
                M.Box({X+15*S,-355,222},{29,3,86},Cream);
                M.Tube({X+5*S,-352,188},{X+5*S,-352,206},.9,Brass);
            }
            M.Box({X,-368,177},{61,26,2},White);
        }
    }
    M.Box({-209,-391,124},{372,2,24},Porcelain);
    for (int Row=0; Row<6; ++Row)
        for (int J=0; J<18; ++J)
        {
            const double X = -384+J*20+(Row%2)*10;
            if (Row>=2 && X>-278 && X<-112) continue;
            M.Box({X,-389,119.+Row*10},{19.55,2,9.6},(J+Row)%4 ? Porcelain : White);
        }
    M.Box({-208,-356,114},{378,71,5},White);
    M.Box({-171,-357,117},{79,44,2},Steel);
    M.Box({-171,-357,118},{72,38,1},Ink);
    M.Box({-208,-327,117},{378,13,5},White);
    M.Box({-208,-384,117},{378,15,5},White);
    M.Box({-302,-355,117},{190,44,5},White);
    M.Box({-77,-355,117},{116,44,5},White);
    M.Tube({-170,-383,119},{-170,-383,154},1.9,Ink);
    M.Tube({-170,-383,154},{-170,-357,154},1.9,Ink);
    M.Tube({-170,-357,154},{-170,-357,147},2.3,Ink);
    M.Tube({-150,-381,120},{-150,-381,127},3,Brass);
    M.Box({-324,-355,120},{63,50,2},Ink);
    for (int I=0; I<4; ++I)
    {
        M.Tube({-338.+(I%2)*28,-366.+(I/2)*22,121},{-338.+(I%2)*28,-366.+(I/2)*22,123},9,Steel);
        M.Tube({-342.+I*12,-327,119},{-342.+I*12,-327,122},2.4,Ink);
    }
    M.Box({-258,-380,138},{34,3,38},Pine,FRotator(0,0,8));
    M.Box({-258,-383,159},{8,3,11},Pine);
    for (int I=0; I<2; ++I)
    {
        const double X = -241+I*15;
        M.Tube({X,-362,119},{X,-362,140.-I*5},6,Porcelain,20);
        M.Tube({X,-362,140.-I*5},{X,-362,142.-I*5},6.3,Teak,20);
    }
    Staging::Pot(M,{-68,-361,120},12);
    // Utility wall, vanity, basin, toilet and tiled shower in the bathroom.
    M.Box({-395,260,69},{80,114,90},Teak);
    M.Box({-395,260,116},{84,119,7},White);
    M.Tube({-385,260,119},{-385,260,131},23,Cream,20);
    M.Box({-117,336,43},{72,99,38},White);
    M.Box({-117,374,78},{69,23,71},White);
    M.Box({-99,164,29},{96,116,9},Cement);
    M.Tube({-50,163,184},{-80,163,184},2,Steel);
    M.Tube({-80,163,184},{-80,163,180},11,Ink);
}

// Rounded, slightly puckered fabric with a seam at the broadest ring.
void Cushion(Mesh& M,FVector Center,FVector Radius,FColor Cloth)
{
    auto Point = [&](int I,int J) {
        const double A = I*UE_DOUBLE_PI/12, B = J*UE_DOUBLE_PI/8;
        auto Curve = [](double N) { return FMath::Sign(N)*FMath::Pow(FMath::Abs(N),.46); };
        const double R = FMath::Abs(J)==4 ? 0. : Curve(FMath::Cos(B));
        return Center+Radius*FVector(Curve(FMath::Cos(A))*R,Curve(FMath::Sin(A))*R,Curve(FMath::Sin(B)));
    };
    for (int I=0; I<24; ++I)
        for (int J=-4; J<4; ++J)
        {
            // Start at the upper ring on the bottom cap to keep the first triangle valid.
            if (J==-4) M.Face(Point(I+1,J+1),Point(I,J+1),Point(I,J),Point(I+1,J),Cloth);
            else M.Face(Point(I,J),Point(I+1,J),Point(I+1,J+1),Point(I,J+1),Cloth);
            for (int K=M.Points.Num()-4; K<M.Points.Num(); ++K)
            {
                const FVector P = (M.Points[K]-Center)/Radius;
                M.Normals[K] = (P*P*P/Radius).GetSafeNormal();
            }
        }
}

void Bedroom(Mesh& M)
{
    const FColor Linen(200,185,144,215), Stripe(26,59,57,208);
    M.Box({264,234,24.8},{289,294,1.6},Linen);
    for (double S : {-1.,1.})
        for (double D : {131.,135.})
            M.Box({264+S*D,234,25.8},{1.5,290,.4},Stripe);
    M.Box({263,255,46},{201,226,36},Teak);
    Cushion(M,{263,251,74},{101,112,15},White);
    M.Box({263,370,88},{211,11,118},Heart);
    for (int I=-10; I<=10; ++I)
        M.Box({263.+I*10,363,111},{8,5,71},Teak);
    Cushion(M,{263,210,85},{107,81,11},Sky);
    // A folded cotton throw bends down either side of the bed.
    for (int I=-38; I<38; ++I)
    {
        auto Fold = [](int N,double Y) {
            const double X = FMath::Clamp(N*3.,-106.,106.);
            const double Drape = FMath::Max(0.,FMath::Abs(N*3.)-93.);
            return FVector(263+X,Y,98.5-.074*Drape*Drape+1.17*FMath::Sin(N*.88+Y*.027));
        };
        for (double Y : {151.,158.,161.,190.,193.})
        {
            const double To = Y+(Y==161 ? 29 : Y==158 || Y==190 ? 3 : 7);
            M.Face(Fold(I,Y),Fold(I+1,Y),Fold(I+1,To),Fold(I,To),To-Y==3 ? Stripe : Linen);
        }
    }
    for (double S : {-1.,1.})
    {
        Cushion(M,{263+S*46,327,101},{44,28,16},White);
        Cushion(M,{263+S*40,302,111},{31,17,18},Linen);
        const double Table = 263+S*136;
        M.Box({Table,348,58},{46,54,65},Teak);
        for (double Z : {46.,73.})
        {
            M.Box({Table,320,Z},{43,3,25},Pine);
            M.Tube({Table,318,Z},{Table,315,Z},2,Ink);
        }
        M.Tube({Table,348,90},{Table,348,93},10,Ink);
        M.Tube({Table,348,90},{Table,348,117},2,Ink);
        M.Tube({Table,348,111},{Table,348,131},14,Lit,24);
    }
    M.Tube({422,144,266},{422,366,266},1.7,Ink);
    for (double Y : {156.,352.})
        for (int I=0; I<9; ++I)
            M.Tube({414.+(I%2)*5,Y+I*4,27},{422,Y+I*4,265},4.6,I%2 ? Linen : Cream);
}

void Inside(Mesh& M,bool Dining)
{
    Bedroom(M);
    Staging::Furniture(M,{227,-227,24},Dining);
    Staging::Pot(M,{387,22,24},24);
    M.Box({-84,62,67},{137,32,84},Teak);
    M.Box({-84,43,182},{123,5,87},Heart);
    M.Box({-84,40,182},{114,2,78},Sky);
    M.Box({-84,38,158},{114,2,28},Turquoise);
    M.Tube({-107,36,197},{-107,38,197},14,Ochre,20);
    for (double X : {-40.,226.})
    {
        M.Tube({X,-210,287},{X,-210,290},8,Ink);
        M.Tube({X,-210,290},{X,-210,235},1,Ink);
        M.Tube({X,-210,222},{X,-210,235},24,Teak,24);
        M.Tube({X,-210,219},{X,-210,222},22,Lit,24);
    }
}

void Porch(Mesh& M)
{
    // Bronze carriage lights and a post-mounted house number facing the street.
    for (double Y : {-201.,-23.})
    {
        M.Box({-463,Y,192},{5,12,36},Ink);
        M.Box({-477,Y,204},{27,5,5},Ink);
        M.Box({-483,Y,198},{20,20,6},Ink);
        M.Box({-483,Y,182},{14,14,26},Lit);
        M.Box({-483,Y,168},{18,18,4},Ink);
        for (double Side : {-7.,7.}) M.Box({-490,Y+Side,182},{2,2,26},Ink);
    }
    M.Box({-620,-308,153},{4,20,47},Ink);
    M.Box({-623,-308,163},{2,2,13},White);
    M.Box({-623,-308,150},{2,11,2},White);
    M.Beam({-623,-304,150},{-623,-311,136},2,2,White);
    M.Box({-548,-110,10},{182,450,20},Cement);
    for (double Y : {-308.,88.})
    {
        M.Box({-610,Y,132},{16,16,232},Teak);
        M.Box({-610,Y,45},{29,29,53},White);
        M.Beam({-610,Y,177},{-539,Y,244},12,12,Teak);
        M.Beam({-610,Y,184},{-610,Y+(Y>0 ? -63 : 63),244},12,12,Teak);
    }
    M.Box({-612,-110,246},{18,436,17},Teak);
    M.Box({-555,-110,269},{214,485,12},Steel,FRotator(12,0,0));
    for (int I=0; I<15; ++I)
        M.Box({-555,-341.+I*33,276},{214,3,4},Ink,FRotator(12,0,0));
    M.Box({-657,-110,246},{12,494,18},White);
    for (double Y : {-251.,46.})
        Staging::Pot(M,{-580,Y,21},22);
}

void FinishYard(Mesh& M,bool Flowers)
{
    for (int I=0; I<18; ++I)
    {
        const double Y = -515+I*60;
        M.Box({0,Y,2},{1570,60,4},{I%2 ? FColor(59,103,19,225) : FColor(53,95,19,225),Surface::Sod});
    }
    for (int Side : {-1,1})
    {
        const double X = Side*525.;
        for (int J=0; J<5; ++J)
        {
            if (Side<0 && J<3) continue;
            const double Y = -335+J*166.;
            Staging::Pot(M,{X,Y,4},19);
        }
    }
    for (double Y : {-438.,438.})
    {
        M.Box({0,Y,6},{937,70,10},FColor(32,15,6,225));
        for (int I=-15; I<=15; ++I)
            M.Box({I*30.4,Y+(Y>0 ? 35 : -35),9},{30,10,10},Cement);
        for (int I=0; I<27; ++I)
        {
            const FVector Base(-446+I*34,Y,11);
            for (int J=0; J<8; ++J)
            {
                const FVector N = FRotator(0,J*45.+I*23.,0).Vector();
                const FVector W(-8*N.Y,8*N.X,0);
                FVector P = Base + N*20 + FVector(0,0,18+(I+J)%4*7);
                M.Face(Base,P-W,P+N*17+FVector(0,0,15),P+W,J%2 ? Palm : FColor(62,121,16,189));
            }
            if (Flowers)
                for (int J=0; J<3; ++J)
                {
                    const FVector Bud = Base+FVector(10*J-10,8*(J%2),44+((I+J)%5)*4);
                    M.Tube(Base,Bud,1,Palm,4);
                    M.Tube(Bud,Bud+FVector(0,0,6),7,I%2 ? Ochre : FColor(206,22,42,200),7);
                }
        }
    }
}

void Driveway(Mesh& M,bool Garden,double Progress)
{
    // The two street edges sit at different setbacks from the rotated plan.
    const double Edge = Garden ? 974 : 819;
    const double Walk = (Edge-638)/5, Drive = (Edge-485)/6;
    for (int I=0; I<5; ++I)
    {
        const double Run = Walk*FMath::Clamp(Progress*5-I,0.,1.);
        if (Run>0) M.Box({-638-I*Walk-Run/2,-109,6},{FMath::Max(.01,Run-.2),315,12},Cement);
    }
    for (int I=0; I<6; ++I)
    {
        const double Run = Drive*FMath::Clamp(Progress*6-I,0.,1.);
        if (Run>0) M.Box({-Edge+Run/2+Drive*I,214.1,6},{FMath::Max(.01,Run-.2),331,12},Cement);
    }
}
}

void ACottageSite::Rebuild()
{
    using namespace CypressGeometry;
    SetActorLocationAndRotation({960,980,0},FRotator(0,Plan.Garden*90,0));
    Mesh M, Glass;
    const Task N = Plan.Next;
    if (N>Task::Grade)
        M.Box({0,0,3},{973,870,6},Sand);
    if (N>Task::Footing)
        for (double S : {-1.,1.})
        {
            M.Box({S*444,0,6},{34,820,18},Cement);
            M.Box({0,S*394,6},{863,34,18},Cement);
        }
    if (N>Task::Slab) M.Box({0,0,16},{920,820,12},Cement);
    for (int I=0; I<4; ++I)
        if (int(N)>int(Task::Rear)+I) Wall(M,Glass,Plan,I,1);
    if (N>Task::Partitions) Partition(M);
    if (N>Task::Trusses)
        for (int I=0; I<=15; ++I) Truss(M,-450+I*60,303);
    if (N>Task::Deck) Roof(M,N>Task::Metal,1020);
    if (N>Task::Siding)
    {
        M.Box({0,0,294},{918,820,7},Cream);
        for (double S : {-1.,1.})
        {
            for (int I=-24; I<=24; ++I)
            {
                const double Height = 191-FMath::Abs(I)*7.4;
                M.Box({S*458,I*16.6,291+Height/2},{10,16.5,Height},I%2 ? Teak : Heart);
            }
            for (double D : {-1.,1.})
                M.Beam({S*469,0,476},{S*469,D*396,302},12,12,White);
            // Louvered attic vent and a narrow soffit return.
            M.Box({S*469,0,382},{11,79,82},White);
            M.Box({S*475,0,382},{3,65,68},Ink);
            for (int I=-4; I<=4; ++I)
                M.Box({S*478,0,382.+I*7},{6,64,4},White,FRotator(-18*S,0,0));
            M.Box({0,S*421,290},{924,68,5},Cream);
            M.Box({0,S*464,286},{1031,14,15},White);
            M.Box({0,S*471,292},{1034,4,5},White);
            M.Tube({416,S*418,13},{416,S*418,260},5.8,White);
            M.Tube({416,S*418,260},{416,S*464,285},5.8,White);
            M.Tube({416,S*418,13},{416,S*456,9},5.8,White);
            M.Box({S*439,0,286},{7,787,10},White);
            M.Box({0,S*389,286},{878,7,10},White);
            M.Box({S*469,0,294},{12,840,19},White);
        }
    }
    if (N>Task::Floor)
        for (int I=0; I<40; ++I)
            M.Box({0,I*19.6-382,23},{884,19.5,2},Oak);
    if (N>Task::Kitchen) Kitchen(M);
    if (N>Task::Bedroom) Inside(M,Plan.Finish.Furniture==2);
    if (N>Task::Porch) Porch(M);
    if (N>Task::Drive) Driveway(M,Plan.Garden,1);
    if (N>Task::Plant) FinishYard(M,Plan.Finish.Yard==2);
    const bool Listed = Mode==EHouseMode::Sold || Mode==EHouseMode::Offers;
    if (Listed)
    {
        const FVector Center(-720,-403,129), Right(-.55,.835,0), Up(0,0,1);
        const FVector Post = Center+Right*78;
        M.Box({Post.X,Post.Y,95},{10,10,190},White);
        M.Beam(Post+Up*50,Center-Right*83+Up*50,9,10,White);
        for (double S : {-1.,1.})
            M.Tube(Center+Right*S*50+Up*34,Center+Right*S*50+Up*46,1,Ink);
        auto Print = [&](UProceduralMeshComponent* Part,FVector P,double W,double H) {
            Mesh Sign;
            Sign.Print(P-Right*W-Up*H,P+Right*W-Up*H,P+Right*W+Up*H,P-Right*W+Up*H);
            Sign.Send(Part);
        };
        Print(Board,Center,71,35.5);
        Print(Rider,Center-Up*56,68,17);
    }
    Board->SetVisibility(Listed);
    Rider->SetVisibility(Mode==EHouseMode::Sold);
    Light->SetVisibility(N>Task::Siding);
    TableLight->SetVisibility(N>Task::Bedroom);
    if (M.Points.IsEmpty()) Body->ClearAllMeshSections();
    else M.Send(Body,true);
    if (Glass.Points.IsEmpty()) Glazing->ClearAllMeshSections();
    else Glass.Send(Glazing,true);
    Animate();
}

void ACottageSite::Animate()
{
    using namespace CypressGeometry;
    Mesh M, Empty;
    const double T = FMath::SmoothStep(0.,1.,double(Progress));
    const Task N = Plan.Next;
    if (Mode==EHouseMode::Build && N<=Task::Slab)
    {
        for (double S : {-1.,1.})
        {
            for (double D : {-1.,1.})
            {
                M.Box({S*465,D*416,37},{6,6,74},Pine);
                M.Box({S*465,D*416,67},{7,7,13},Ochre);
            }
            M.Box({S*465,0,37},{2,832,2},Ochre);
            M.Box({0,S*416,37},{930,2,2},Ochre);
            if (N>=Task::Footing)
            {
                M.Box({S*463,0,14},{5,825,22},Teak);
                M.Box({0,S*412,14},{927,5,22},Teak);
            }
        }
        // Show the selected rough opening on the line facing the view.
        M.Box({451,-145,42},{12,double(Plan.Window()),9},Turquoise);
        if (N==Task::Grade && Held)
        {
            M.Box({-475+475*T,0,4},{950*T,860,7},Sand);
            M.Box({-475+950*T,0,19},{13,858,33},Steel);
        }
        if (N==Task::Footing && Held)
            for (double S : {-1.,1.})
                M.Box({-447+447*T,S*394,10},{894*T,33,15},Cement);
        if (N==Task::Slab && Held)
        {
            M.Box({-460+460*T,0,16},{920*T,820,12},Cement);
            M.Box({-460+920*T,0,26},{10,850,10},Pine);
        }
    }
    if (Plan.Standing()) Wall(M,Empty,Plan,int(N)-int(Task::Rear),T);
    if (Held && N==Task::Trusses)
        for (int I=0; I<=15; ++I)
        {
            const double P = FMath::Clamp(T*19-I,0.,4.);
            if (P>0) Truss(M,-450+I*60,303+(4-P)*46);
        }
    if (Held && (N==Task::Deck || N==Task::Metal) && T>0)
        Roof(M,N==Task::Metal,1020*T);
    if (Held && N==Task::Floor)
        for (int I=0; I<int(40*T); ++I)
            M.Box({0,I*19.6-382,23},{884,19.5,2},Oak);
    if (Held && (N==Task::Bedroom || N==Task::Kitchen))
    {
        if (N==Task::Kitchen) Kitchen(M);
        else Inside(M,Plan.Finish.Furniture==2);
        for (auto& Point : M.Points) Point.Z += 38*(1-T);
    }
    if (Held && N==Task::Drive) Driveway(M,Plan.Garden,T);
    if (M.Points.IsEmpty()) Workpiece->ClearAllMeshSections();
    else M.Send(Workpiece);
}
