#pragma once

#include <cstdint>
#include <vector>

// Centimeters, degrees and integer cubic centimeters. No engine dependencies.
namespace Ranch
{
struct Input
{
    float Drive = 0, Turn = 0, Raise = 0, Curl = 0;
};

struct Cell
{
    int32_t Soil = 0;
    int32_t Mark = 0;
};

struct Loader
{
    static constexpr int Left = 180, Top = 440, Step = 10, Width = 163, Rows = 109;
    static constexpr int Capacity = 520000;
    static constexpr float Dt = 1.f / 60;
    std::vector<Cell> Cells;
    float X = 430, Y = 800, Yaw = 0, Lift = 0, Curl = 0;
    float Z = 0, Pitch = 0, Roll = 0, Speed = 0, Spin = 0, Load = 0;
    float HingeX = 0, HingeZ = 0, EdgeX = 0, EdgeZ = 0;
    int Bucket = 0;
    int LanaiDepth = 0; // Derived from the construction save, outside the M1 soil format.
    bool Dirty = true, Blocked = false, Discharging = false;

    Loader();
    float Height(float WorldX, float WorldY) const;
    int Total() const;
    void Pose();
    void Tick(Input Controls);
    std::vector<uint8_t> Encode() const;
    bool Decode(const std::vector<uint8_t>& Bytes);

private:
    int Index(float WorldX, float WorldY) const;
    bool Fits(float Px, float Py, float Angle) const;
    void Settle(int Center);
    int Work(float Forward, float Side);
    int Rest = 0, Focus = 0;
};
}
