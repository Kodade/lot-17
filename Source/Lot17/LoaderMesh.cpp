#include "LoaderMesh.h"

namespace Ranch
{
static const FColor Gold(238, 105, 4, 86), Honey(158, 55, 2, 118), Rubber(5, 6, 7, 220),
    Iron(14, 18, 21, 105), Steel(45, 52, 55, 85), Chrome(139, 153, 160, 45),
    Tread(10, 11, 11, 208), Ivory(227, 229, 211, 55), Red(197, 7, 2, 65);

void Mesh::Face(FVector A, FVector B, FVector C, FVector D, Coating Color)
{
    const int32 I = Points.Num();
    const FVector Normal = FVector::CrossProduct(B-A, C-A).GetSafeNormal();
    // Keep the long grain parallel to the board even while it tips up.
    const bool Rotate = (D-A).SizeSquared() > (B-A).SizeSquared();
    const FVector U = (Rotate ? D-A : B-A).GetSafeNormal();
    const FVector V = FVector::CrossProduct(Normal,U);
    const FVector Center = (A+C)*.5;
    const FVector2D Half(FMath::Abs((C-A).Dot(U))*.5,FMath::Abs((C-A).Dot(V))*.5);
    const double Offset = (I/4 * 73) % 131;
    Points.Append({A,B,C,D});
    for (int K=0; K<4; ++K)
    {
        Normals.Add(Normal);
        Colors.Add(Color.Tint);
        const FVector P = Points[I+K]-Center;
        UV.Add({P.Dot(U),P.Dot(V)});
        HalfSize.Add(Half);
        Finish.Add({double(Color.Kind),Offset});
        Tangents.Emplace(U,false);
    }
    Triangles.Append({I,I+2,I+1});
    // Tube caps, cushion poles and blades use a repeated fourth corner.
    // Keep the four vertex attributes but never cook a zero-area collision face.
    if (D!=A && D!=C)
        Triangles.Append({I,I+3,I+2});
}

void Mesh::Print(FVector A, FVector B, FVector C, FVector D)
{
    Face(A,B,C,D,FColor::White);
    UV.SetNum(UV.Num()-4,EAllowShrinking::No);
    UV.Append({{0,1},{1,1},{1,0},{0,0}});
}

void Mesh::Box(FVector Center, FVector Size, Coating Color, FRotator Rotation)
{
    const FRotationMatrix R(Rotation);
    const FVector X = R.GetUnitAxis(EAxis::X) * Size.X*.5;
    const FVector Y = R.GetUnitAxis(EAxis::Y) * Size.Y*.5;
    const FVector Z = R.GetUnitAxis(EAxis::Z) * Size.Z*.5;
    auto Side = [&](FVector N, FVector A, FVector B) {
        const FVector O = Center + N;
        Face(O-A-B,O+A-B,O+A+B,O-A+B,Color);
    };
    Side(X,Y,Z); Side(-X,Z,Y);
    Side(Y,Z,X); Side(-Y,X,Z);
    Side(Z,X,Y); Side(-Z,Y,X);
}

void Mesh::Beam(FVector A, FVector B, double Width, double Depth, Coating Color)
{
    Box((A+B)*.5, {FVector::Dist(A,B),Width,Depth}, Color, (B-A).Rotation());
}

void Mesh::Tube(FVector A, FVector B, double Radius, Coating Color, int Sides)
{
    FVector U, V;
    const FVector Axis = (B-A).GetSafeNormal();
    Axis.FindBestAxisVectors(U,V);
    V = FVector::CrossProduct(Axis,U);
    auto Offset = [&](int I) {
        const double Angle = 2*UE_DOUBLE_PI*I/Sides;
        return (U*FMath::Cos(Angle) + V*FMath::Sin(Angle))*Radius;
    };
    for (int I=0; I<Sides; ++I)
    {
        const FVector P = Offset(I), Q = Offset(I+1);
        Face(A+P,A+Q,B+Q,B+P,Color);
        Face(A,A+Q,A+P,A,Color);
        Face(B,B+P,B+Q,B,Color);
    }
}

void Mesh::Send(UProceduralMeshComponent* Target, bool Collision) const
{
    const FProcMeshSection* Section = Target->GetProcMeshSection(0);
    if (Section && !Collision && !Section->bEnableCollision && Section->ProcVertexBuffer.Num()==Points.Num() &&
        Section->ProcIndexBuffer.Num()==Triangles.Num())
        Target->UpdateMeshSection(0,Points,Normals,UV,HalfSize,Finish,{},Colors,Tangents);
    else
        Target->CreateMeshSection(0,Points,Triangles,Normals,UV,HalfSize,Finish,{},Colors,Tangents,Collision);
}

void Chassis(Mesh& M)
{
    M.Box({-10,0,53},{217,108,53},Iron);
    M.Box({-11,0,74},{219,126,15},Honey);
    M.Box({-79,0,104},{94,113,56},Gold);
    M.Box({-123,0,79},{15,158,32},Iron);
    M.Box({-127,0,111},{5,102,46},Rubber);
    for (int I=0; I<10; ++I)
        M.Box({-130,0,92+I*4.3},{3,91,1.6},Steel,FRotator(15,0,0));
    for (int I=0; I<11; ++I)
        M.Box({-118+I*6.,0,133},{3.4,61,3},Rubber);
    M.Tube({-97,41,126},{-97,41,169},5.4,Iron);
    M.Tube({-97,41,167},{-105,41,175},4.1,Steel);
    M.Box({-18,0,141},{14,103,129},Iron);
    // Recessed rear glass, rubber seal and steel mesh protecting the operator.
    M.Box({-26,0,165},{3,93,62},Rubber);
    M.Box({-28,0,165},{2,87,55},FColor(8,19,23,40));
    for (int N=-5; N<=5; ++N) M.Box({-30,N*8.,165},{2,1.3,56},Steel);
    for (int N=-3; N<=3; ++N) M.Box({-30,0,165.+N*8},{2,87,1.3},Steel);
    M.Box({-9,0,158},{4,92,71},FColor(6,18,23,35));
    M.Box({38,0,205},{126,121,10},Iron);
    M.Box({33,0,211},{108,114,4},Gold);
    M.Box({32,0,96},{104,101,24},Iron);
    M.Box({21,0,114},{53,55,13},Rubber);
    M.Box({1,0,137},{11,55,53},Rubber,FRotator(8,0,0));
    M.Box({0,0,169},{13,36,17},Tread);
    M.Box({82,0,88},{37,95,15},Rubber);
    for (int I=0; I<7; ++I)
        M.Box({72+I*4.,0,96},{1.6,89,2},Steel);
    for (double S : {-1.,1.})
    {
        M.Box({-91,60*S,114},{43,12,87},Honey,FRotator(7,0,0));
        M.Box({-116,67*S,137},{15,17,14},Iron);
        M.Box({-125,67*S,137},{3,14,9},Red);
        M.Box({-115,71*S,84},{23,10,5},Gold);
        M.Box({-5,53*S,150},{14,7,113},Iron);
        M.Beam({94,53*S,96},{77,53*S,201},8,8,Iron);
        M.Beam({80,57*S,152},{75,57*S,194},3.5,3.5,Gold);
        M.Box({40,53*S,111},{99,6,29},Iron);
        // Expanded steel guards leave the front of the cab open.
        for (int I=0; I<11; ++I)
            M.Box({4+I*7.,53*S,163},{1.1,1.3,76},Iron);
        for (int I=0; I<7; ++I)
            M.Box({40,53*S,126+I*11.},{84,1.3,1.2},Iron);
        M.Box({-12,58*S,199},{18,6,9},Iron);
        M.Box({-14,62*S,200},{11,2,4},Red);
        M.Tube({68,48*S,121},{64,48*S,170},1.8,Chrome);
        M.Tube({64,48*S,170},{77,48*S,188},1.8,Chrome);
        M.Box({91,42*S,203},{20,26,13},Rubber);
        M.Box({101.5,42*S,202},{2,21,9},Ivory);
        for (int I=-2; I<=2; ++I)
            M.Box({102.7,42*S+I*4.,202},{1,1,9},Chrome);
        M.Box({26,39*S,123},{49,19,19},Tread);
        M.Tube({40,39*S,128},{47,37*S,148},2,Steel);
        M.Tube({47,37*S,142},{48,37*S,152},4,Rubber);
        M.Box({50,36*S,151},{3,4,3},Red);
        M.Box({64,45*S,130},{16,16,14},Iron);
        M.Box({60,45*S,138},{11,12,1},FColor(20,108,115,68),FRotator(25,0,0));
        // Undercarriage, rollers, hubs and bolt circles.
        M.Box({0,67*S,33},{161,29,47},Rubber);
        M.Box({-1,83*S,35},{148,4,25},Steel);
        for (int I=-2; I<=2; ++I)
        {
            const double X = 39*I, Z = I == 0 ? 39 : 31;
            const double Radius = I == 0 ? 24 : (FMath::Abs(I)==2 ? 25 : 17);
            auto Disc = [&](double Start, double End, double R, FColor Paint) {
                M.Tube({X,Start*S,Z},{X,End*S,Z},R,Paint,20);
            };
            Disc(52,85,Radius,Rubber);
            Disc(84,86,Radius*.78,Iron);
            Disc(86,88,Radius*.55, I==0 ? Gold : Steel);
            Disc(88,90,Radius*.29,Iron);
            for (int K=0; K<6; ++K)
            {
                const double A = K*UE_DOUBLE_PI/3;
                const FVector P(X+Radius*.42*FMath::Cos(A),88*S,Z+Radius*.42*FMath::Sin(A));
                M.Tube(P,P+FVector(0,1.5*S,0),1.35,Chrome,6);
            }
        }
    }
    M.Tube({-6,-39,212},{-6,-39,218},9,Iron);
    M.Tube({-6,-39,218},{-6,-39,229},7,FColor(255,63,2,55));
}

void Tracks(Mesh& M, double LeftTravel, double RightTravel)
{
    // Each shoe follows two straights and two semicircles around the idlers.
    constexpr double Run = 156, Radius = 29, Arc = UE_DOUBLE_PI*Radius;
    constexpr double Length = 2*(Run+Arc);
    for (double S : {-1.,1.})
    {
        for (int I=0; I<44; ++I)
        {
            const double T = FMath::Fmod(Length*(1+I/44.)+(S<0 ? LeftTravel : RightTravel),Length);
            const bool Top = T >= Run+Arc;
            const double D = Top ? T-Run-Arc : T;
            const double A = FMath::Max(0.,D-Run)/Radius;
            const double X = (Top ? 1 : -1)*(FMath::Min(D,Run)-78 + Radius*FMath::Sin(A));
            const double Z = 33+(Top ? 1 : -1)*Radius*FMath::Cos(A);
            const FRotator R(-FMath::RadiansToDegrees(A),0,0);
            const FVector P(X,S*67,Z);
            M.Box(P,{12,37,6},Rubber,R);
            M.Box(P+R.RotateVector({0,0,Top ? 3.8 : -3.8}),{6,38,2.8},Tread,R);
        }
    }
}

void Boom(Mesh& M)
{
    for (double S : {-1.,1.})
    {
        const double Y = 70*S;
        M.Beam({-99,Y,149},{71,Y,112},18,23,Gold);
        M.Beam({61,Y,118},{115,Y,24},18,21,Gold);
        M.Beam({-85,Y+9*S,150},{46,Y+9*S,121},2,10,Iron);
        M.Beam({-82,Y+10.3*S,150},{-48,Y+10.3*S,142},1,3,Ivory);
        M.Beam({55,Y+10*S,122},{66,Y+10*S,120},1,9,Red);
        for (auto P : {FVector(-94,Y,151),FVector(64,Y,112),FVector(112,Y,24)})
        {
            M.Tube(P-FVector(0,11*S,0),P+FVector(0,11*S,0),11,Gold,18);
            M.Tube(P+FVector(0,11*S,0),P+FVector(0,13*S,0),6.4,Iron);
            M.Tube(P+FVector(0,13*S,0),P+FVector(0,15*S,0),3.7,Chrome,6);
        }
    }
    // External hydraulic pair and clamped ferrules along the boom.
    for (double S : {-1.,1.})
        for (double H : {0.,3.5})
        {
            const FVector A(-87,80*S,158+H), B(-36,80*S,151+H), C(58,80*S,130+H);
            M.Tube(A,B,1.4,Rubber,8);
            M.Tube(B,C,1.4,Rubber,8);
            M.Tube(B,B+(C-B)*.08,1.9,Chrome,8);
            M.Tube(C,{97,80*S,66+H},1.4,Rubber,8);
        }
    M.Tube({112,-70,24},{112,70,24},9,Iron);
}

void Rams(Mesh& M, const Loader& State)
{
    auto Ram = [&](FVector A, FVector B) {
        const FVector Mid = A + (B-A)*.54;
        M.Tube(A,Mid,5.5,Iron);
        M.Tube(Mid,Mid+(B-A).GetSafeNormal()*3,6,Steel);
        M.Tube(Mid,B,3.1,Chrome);
    };
    const FVector Pivot(-94,0,151);
    for (double S : {-1.,1.})
    {
        auto Lifted = [&](double X, double Y, double Z) {
            return Pivot + FRotator(State.Lift,0,0).RotateVector(FVector(X,Y*S,Z)-Pivot);
        };
        Ram({-94,83*S,81},Lifted(28,83,118));
        Ram(Lifted(49,60,117), FVector(State.HingeX,60*S,State.HingeZ)
            + FRotator(State.Curl,0,0).RotateVector({0,0,36}));
    }
}

void Scoop(Mesh& M)
{
    M.Box({45,0,-18},{87,188,6},Iron);
    M.Box({4,0,12},{7,190,66},Steel,FRotator(10,0,0));
    M.Box({-1,0,44},{11,192,6},Iron);
    M.Box({86,0,-18},{15,193,5},Chrome,FRotator(-6,0,0));
    for (int I=-4; I<=4; ++I)
    {
        M.Box({79,20.*I,-15},{19,3,2},Steel);
        M.Tube({84,20.*I,-16},{84,20.*I,-14},2,Iron,6);
    }
    for (double S : {-1.,1.})
    {
        const double Y = 94*S;
        M.Face({0,Y,45},{36,Y,33},{92,Y,-18},{5,Y,-19},Iron);
        M.Beam({0,Y,45},{36,Y,33},5,5,Steel);
        M.Beam({36,Y,33},{92,Y,-18},5,5,Steel);
        M.Beam({2,Y,44},{9,Y,-18},5,6,Iron);
        M.Box({0,60*S,19},{12,7,47},Iron);
        M.Tube({0,55*S,36},{0,65*S,36},5,Chrome);
        for (int I=0; I<4; ++I)
            M.Box({-6,(22+I*8.)*S,44},{1,5,5},I%2 ? Gold : Rubber,FRotator(0,0,25));
    }
}

void Payload(Mesh& M)
{
    for (int I=0; I<8; ++I)
        for (int J=0; J<18; ++J)
        {
            auto Point = [](int U,int V) {
                const double F = FMath::Sin(U*UE_DOUBLE_PI/8)*FMath::Sin(V*UE_DOUBLE_PI/18);
                return FVector(8+U*9.,V*10.-90, (1.0-U/8.)*(V==0 || V==18 ? 26 : 39)
                    + 30*F + 2*FMath::Sin(U*9.+V*5.));
            };
            M.Face(Point(I,J),Point(I+1,J),Point(I+1,J+1),Point(I,J+1),FColor(90+J%5*4,41,14,235));
        }
}

// Visualize material already transferred by the grid. These clods own no extra volume.
void FallingSoil(Mesh& M, const Loader& State, double Time)
{
    const double Rate = FMath::Clamp((-State.Curl-State.Pitch-12)/42.,0.,1.);
    const FRotator Slope(State.Pitch,0,State.Roll);
    const FVector Down = Slope.UnrotateVector(FVector::DownVector);
    const double Drop = FMath::Max(0.,State.Z + Slope.RotateVector({State.EdgeX,0,State.EdgeZ}).Z);
    const double Duration = FMath::Sqrt(2*Drop/980.)+.01;
    FRandomStream Random(17);
    for (int I=0; I<210; ++I)
    {
        const double T = FMath::Fmod(Time/Duration+Random.FRand(),1.);
        const double Radius = (1.5 + Random.FRand()*6)*Rate;
        const FVector P = FVector(State.EdgeX+Random.FRandRange(-6,6),Random.FRandRange(-86,86),State.EdgeZ)
            + Down*(T*T*Drop);
        M.Box(P,{Radius,Radius*1.3,Radius*1.9},FColor(84+I%7*6,47,17,240),FRotator(T*240,I*17,0));
    }
}

void Yard(Mesh& M, const Loader& State)
{
    constexpr int W = Loader::Width, H = Loader::Rows, Count = W*H;
    if (M.Points.IsEmpty())
    {
        M.Points.SetNumUninitialized(Count);
        M.Normals.SetNumUninitialized(Count);
        M.Colors.SetNumUninitialized(Count);
        M.UV.Reserve(Count);
        for (int N=0; N<Count; ++N)
            M.UV.Add({(N % W)*.05,(N / W)*.05});
        for (int J=0; J<H-1; ++J)
            for (int I=0; I<W-1; ++I)
            {
                const int N = J*W+I;
                M.Triangles.Append({N,N+W,N+1,N+1,N+W,N+W+1});
            }
    }
    for (int J=0; J<H; ++J)
        for (int I=0; I<W; ++I)
        {
            const int N = J*W+I;
            const Cell& T = State.Cells[N];
            const float Noise = ((N*7919u ^ (N*1637u >> 3)) % 100)*.01f;
            const bool Rim = J==0 || I==0 || J==H-1 || I==W-1;
            M.Points[N] = {double(Loader::Left + I*Loader::Step),double(Loader::Top + J*Loader::Step),
                Rim ? -.4 : 1.0 + T.Soil*.01 + Noise*.6 - T.Mark*.38};
            const float F = (.83f + Noise*.32f) * (T.Mark ? (T.Mark==1 ? .43f : .62f) : 1.f);
            M.Colors[N] = T.Soil>80 ? FColor(114*F,51*F,18*F,231) : FColor(134*F,82*F,40*F,218);
        }
    for (int N=0; N<Count; ++N)
    {
        const FVector& A = M.Points[N % W == 0 ? N : N-1];
        const FVector& B = M.Points[N % W == W-1 ? N : N+1];
        const FVector& C = M.Points[N < W ? N : N-W];
        const FVector& D = M.Points[N >= Count-W ? N : N+W];
        M.Normals[N] = FVector::CrossProduct(B-A,D-C).GetSafeNormal();
    }
}
}
