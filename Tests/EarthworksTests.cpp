#include "Earthworks.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>

int main()
{
    using namespace Ranch;
    Loader Rig;
    const int Initial = Rig.Total();
    auto Run = [&](Input In, int Count) {
        while (Count--)
        {
            Rig.Tick(In);
            assert(Rig.Bucket >= 0 && Rig.Bucket <= Loader::Capacity);
            assert(Rig.Total() == Initial);
        }
    };
    Run({1}, 110);
    Run({0,0,1,1}, 45);
    const int Carried = Rig.Bucket;
    assert(Carried > 350000 && Carried < Loader::Capacity);
    assert(Rig.Height(870,800) < Loader().Height(870,800));
    Run({1},185);
    Run({},30);
    assert(Rig.Bucket == Carried);
    auto Save = Rig.Encode();
    Loader Restored;
    assert(Restored.Decode(Save) && Restored.Encode() == Save);
    auto Bad = Save;
    Bad[0] ^= 1;
    assert(!Restored.Decode(Bad));
    Bad = Save;
    Bad[36] ^= 1;
    assert(!Restored.Decode(Bad));
    Bad.pop_back();
    assert(!Restored.Decode(Bad) && Restored.Encode() == Save);
    Rig = Restored;
    Run({0,0,0,-1},65);
    assert(Rig.Bucket > 0 && Rig.Bucket < Carried);
    Run({0,0,0,-1},65);
    assert(!Rig.Bucket && Rig.Height(1340,800)>10);
    Loader Drag = Rig;
    Run({0,0,1,1},45);
    Run({1},70);
    assert(Rig.Z>5 && Rig.Pitch>2);
    Rig = Drag;
    const float BeforeDrag = Rig.Height(1340,800);
    Run({-1,0,-1},60);
    assert(Rig.Height(1340,800)<BeforeDrag && Rig.Bucket == 0);

    // Cut, reverse and dump into the same yard repeatedly, reloading mid-cycle.
    Rig = Loader();
    for (int Pass=0; Pass<4; ++Pass)
    {
        Rig.X=430;
        Rig.Lift=Rig.Curl=Rig.Speed=0;
        Rig.Pose();
        Run({1},155);
        assert(Rig.Bucket>0);
        Run({0,0,1,1},70);
        assert(Restored.Decode(Rig.Encode()));
        Rig=Restored;
        Run({-1},68);
        Run({},32);
        Run({0,0,0,-1},160);
        assert(Rig.Bucket==0);
    }

    Rig = Loader();
    Run({1},135);
    assert(Rig.Bucket == Loader::Capacity);
    Run({},60);
    const float Heading = Rig.Yaw;
    Run({0,1},60);
    assert(Rig.Yaw - Heading > 60);
    Run({1},390);
    assert(Rig.Blocked && Rig.Speed == 0);
    std::mt19937 Random(17);
    auto Axis = [&]() { return float(int(Random()%3) - 1); };
    for (int I=0; I<180; ++I)
    {
        Run({Axis(),Axis(),Axis(),Axis()},45);
        assert(Restored.Decode(Rig.Encode()));
        for (const Cell& C : Rig.Cells)
            assert(C.Soil >= 0);
    }
    std::printf("Earthworks passed. %d cm3 conserved. Carried %d cm3.\n", Initial, Carried);
}
