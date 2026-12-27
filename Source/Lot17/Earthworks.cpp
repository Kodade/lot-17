#include "Earthworks.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace Ranch
{
constexpr float Rad = 0.01745329252f;

Loader::Loader() : Cells(Width * Rows)
{
    for (int J = 0; J < Rows; ++J)
        for (int I = 0; I < Width; ++I)
        {
            const float D = std::hypot((Left + Step * I - 930) * .91f, float(Top + Step * J - 800));
            Cells[J * Width + I].Soil = int(100 * std::max(0.f, 69.f - .53f * D));
        }
    Pose();
}

int Loader::Index(float WorldX, float WorldY) const
{
    return std::clamp(int(std::round((WorldY - Top) / Step)), 1, Rows - 2) * Width
         + std::clamp(int(std::round((WorldX - Left) / Step)), 1, Width - 2);
}

float Loader::Height(float WorldX, float WorldY) const
{
    const float U = std::clamp((WorldX - Left) / Step, 0.f, Width - 1.001f);
    const float V = std::clamp((WorldY - Top) / Step, 0.f, Rows - 1.001f);
    const int I = int(U) + int(V) * Width;
    auto Row = [&](int N) { return Cells[N].Soil + (U - int(U)) * (Cells[N+1].Soil - Cells[N].Soil); };
    return (Row(I) + (V - int(V)) * (Row(I + Width) - Row(I))) / 100;
}

int Loader::Total() const
{
    int Sum = Bucket;
    for (const Cell& C : Cells)
        Sum += C.Soil;
    return Sum;
}

// Keep the swept footprint off the house, trees and lake. The shed lies inside.
bool Loader::Fits(float Px, float Py, float Angle) const
{
    const float C = std::cos(Angle * Rad), S = std::sin(Angle * Rad);
    // Conservative bounds include the cutting edge even when steering in place.
    if (LanaiDepth && Px + std::min(-131*C,254*C) - 100*std::abs(S) < LanaiDepth+55 &&
        Py + std::min(-131*S,254*S) - 100*std::abs(C) < 330 &&
        Py + std::max(-131*S,254*S) + 100*std::abs(C) > -330)
        return false;
    for (int D : {-131, 254})
        for (int L : {-100, 100})
        {
            const float A = Px + D*C - L*S, B = Py + D*S + L*C;
            if (A < 62 || A > 1735 || B < -610 || B > 1510)
                return false;
        }
    return true;
}

void Loader::Pose()
{
    const float C = std::cos(Yaw * Rad), S = std::sin(Yaw * Rad);
    float Front = 0, Back = 0, Bank = 0;
    for (int Side : {-67, 67})
    {
        auto Track = [&](int D) { return Height(X + C*D - S*Side, Y + S*D + C*Side); };
        const float Mid = Track(0);
        const float A = .7f * Track(65) + .3f * Mid, B = .7f * Track(-65) + .3f * Mid;
        Front += A * .5f;
        Back += B * .5f;
        Bank += (Side < 0 ? .5f : -.5f) * (A+B);
    }
    Z = (Front + Back) * .5f;
    Pitch = std::atan((Front - Back) / 130) / Rad;
    Roll = std::atan(Bank / 134) / Rad;
    // Rotate both lift arms around the rear pins. Self-level the attachment.
    auto Link = [&] {
        const float A = Lift * Rad;
        HingeX = -94 + 206*std::cos(A) + 127*std::sin(A);
        HingeZ = 151 + 206*std::sin(A) - 127*std::cos(A);
        EdgeX = HingeX + 94*std::cos(Curl*Rad) + 21*std::sin(Curl*Rad);
        EdgeZ = HingeZ + 94*std::sin(Curl*Rad) - 21*std::cos(Curl*Rad);
    };
    Link();
    // Float up when the edge would penetrate the firm base under the loose soil.
    while (Lift < 58 && Z + EdgeZ * std::cos(Pitch*Rad) + EdgeX * std::sin(Pitch*Rad) < 2)
    {
        Lift = std::min(58.f, Lift + .25f);
        Link();
    }
}

void Loader::Settle(int Center)
{
    // Move excess to adjacent cells until the slope is below the angle of repose.
    const int Col = Center % Width, Row = Center / Width;
    for (int J = std::max(1, Row-17); J <= std::min(Rows-2, Row+17); ++J)
        for (int I = std::max(1, Col-17); I <= std::min(Width-2, Col+17); ++I)
        {
            const int N = J*Width + I;
            for (int To : {N+1, N+Width})
            {
                if (To % Width == Width-1 || To / Width == Rows-1)
                    continue;
                const int Diff = Cells[N].Soil - Cells[To].Soil;
                if (std::abs(Diff) <= 650)
                    continue;
                const int Move = (Diff - (Diff > 0 ? 650 : -650)) / 2;
                Cells[N].Soil -= Move;
                Cells[To].Soil += Move;
                Dirty = true;
            }
        }
}

int Loader::Work(float C, float S)
{
    Discharging = false;
    const float Edge = Z + EdgeZ * std::cos(Pitch*Rad) + EdgeX * std::sin(Pitch*Rad);
    const float Px = X + EdgeX*C, Py = Y + EdgeX*S;
    // Never clamp an off-pad bucket onto the nearest row of soil.
    const float HalfX = 85*std::abs(S)+6, HalfY = 85*std::abs(C)+6;
    if (Px-HalfX < Left || Px+HalfX > Left+(Width-1)*Step ||
        Py-HalfY < Top || Py+HalfY > Top+(Rows-1)*Step)
    {
        if (Rest > 0)
        {
            --Rest;
            Settle(Focus);
        }
        return 0;
    }
    int Moved = 0;
    const float Tip = Curl + Pitch;
    const bool Dump = Tip < -12 && Bucket > 0;
    // A shallow tip spills slowly. Full tip empties the bucket in about a second.
    int Out = Dump ? std::min(Bucket, int((-12 - Tip) * 245)) : 0;
    for (int L = -85, Lane = 18; L <= 85; L += 10, --Lane)
    {
        const int N = Index(Px - S*L, Py + C*L);
        Cell& Ground = Cells[N];
        const int Above = std::max(0, Ground.Soil - int(100 * std::max(0.f, Edge - L*std::sin(Roll*Rad))));
        int Amount = 0;
        if (Dump)
        {
            Amount = Out / Lane;
            Out -= Amount;
            Ground.Soil += Amount;
            Bucket -= Amount;
        }
        else if (Speed > 1 && Tip > -12 && Tip < 18)
        {
            Amount = std::min(Above, Capacity - Bucket);
            Ground.Soil -= Amount;
            Bucket += Amount;
        }
        else if (Speed < -1 && Tip <= -5 && Bucket == 0)
        {
            Cell& Behind = Cells[Index(Px - S*L - C*21, Py + C*L - S*21)];
            Amount = std::min(Above, std::max(0, (Ground.Soil - Behind.Soil)/2));
            Ground.Soil -= Amount;
            Behind.Soil += Amount;
        }
        if (Amount)
        {
            Ground.Mark = 0;
            Moved += Amount;
        }
    }
    if (Moved)
    {
        Discharging = Dump;
        Rest = 24;
        Focus = Index(Px, Py);
        Dirty = true;
    }
    if (Rest > 0)
    {
        --Rest;
        Settle(Focus);
    }
    return Moved;
}

void Loader::Tick(Input Controls)
{
    auto Approach = [](float Value, float Target, float Rate) {
        return Value + std::clamp(Target - Value, -Rate*Dt, Rate*Dt);
    };
    const float Weight = float(Bucket) / Capacity;
    Speed = Approach(Speed, Controls.Drive * (230 - 50*Weight - 75*Load), Controls.Drive ? 215 : 420);
    Spin = Approach(Spin, Controls.Turn * (91 - .15f * std::abs(Speed)), 310);
    const float Next = std::remainder(Yaw + Spin*Dt, 360.f);
    Blocked = !Fits(X, Y, Next);
    if (!Blocked)
        Yaw = Next;
    else
        Spin = 0;
    const float C = std::cos(Yaw*Rad), S = std::sin(Yaw*Rad);
    const float Px = X + Speed*Dt*C, Py = Y + Speed*Dt*S;
    if (Fits(Px, Py, Yaw))
    {
        X = Px;
        Y = Py;
    }
    else
    {
        Speed = 0;
        Blocked = true;
    }
    Lift = std::clamp(Lift + Controls.Raise * Dt * (31 - 9*Weight), 0.f, 58.f);
    Curl = std::clamp(Curl + Controls.Curl * Dt * 65, -54.f, 34.f);
    Pose();
    const int Moved = Work(C, S);
    const float Demand = .22f*std::abs(Controls.Drive) + .19f*std::abs(Controls.Turn)
        + .24f*std::abs(Controls.Raise) + .12f*std::abs(Controls.Curl)
        + .24f*Weight + std::min(.56f, Moved / 22000.f) + std::max(0.f, Pitch*Controls.Drive*.02f);
    Load = Approach(Load, std::min(1.f, Demand), 3.f);
    if (std::abs(Speed) + std::abs(Spin) < 1)
        return;
    for (int Side : {-67, 67})
        for (int D = -72; D <= 72; D += 9)
            for (int L = Side-15; L <= Side+15; L += 10)
            {
                const float A = X+C*D-S*L, B = Y+S*D+C*L;
                if (A < Left || B < Top || A > Left+(Width-1)*Step || B > Top+(Rows-1)*Step)
                    continue;
                Cell& T = Cells[Index(A,B)];
                if (T.Mark == 0)
                {
                    T.Mark = 1 + ((D/9) & 1);
                    Dirty = true;
                }
            }
}

// Fixed schema for local Lakeview Ranch saves. Persist even a partial scoop.
std::vector<uint8_t> Loader::Encode() const
{
    std::vector<uint8_t> Out;
    auto Put = [&](const auto& Value) {
        const auto* P = reinterpret_cast<const uint8_t*>(&Value);
        Out.insert(Out.end(), P, P + sizeof(Value));
    };
    Put(uint32_t(0x4c313701));
    Put(X); Put(Y); Put(Yaw); Put(Lift); Put(Curl); Put(Bucket);
    Put(Rest); Put(Focus);
    for (const auto& T : Cells)
    {
        Put(T.Soil);
        Put(T.Mark);
    }
    return Out;
}

bool Loader::Decode(const std::vector<uint8_t>& Bytes)
{
    if (Bytes.size() != 36 + 8 * Cells.size())
        return false;
    size_t Offset = 0;
    auto Read = [&](auto& Value) {
        std::memcpy(&Value, Bytes.data()+Offset, sizeof(Value));
        Offset += sizeof(Value);
    };
    Loader New;
    uint32_t Version;
    Read(Version);
    if (Version != 0x4c313701)
        return false;
    Read(New.X); Read(New.Y); Read(New.Yaw); Read(New.Lift); Read(New.Curl); Read(New.Bucket);
    Read(New.Rest); Read(New.Focus);
    for (float A : {New.X,New.Y,New.Yaw,New.Lift,New.Curl})
        if (!std::isfinite(A))
            return false;
    if (std::abs(New.Yaw)>180 || !New.Fits(New.X,New.Y,New.Yaw) || New.Lift<0 || New.Lift>58 ||
        New.Curl < -54 || New.Curl > 34 || New.Bucket<0 || New.Bucket>Capacity ||
        New.Rest<0 || New.Rest>24 || New.Focus<0 || New.Focus>=Width*Rows)
        return false;
    int64_t Volume = New.Bucket;
    for (Cell& T : New.Cells)
    {
        Read(T.Soil);
        Read(T.Mark);
        if (T.Soil < 0 || T.Mark < 0 || T.Mark > 2)
            return false;
        Volume += T.Soil;
    }
    if (Volume != Loader().Total())
        return false;
    New.Pose();
    *this = std::move(New);
    return true;
}
}
