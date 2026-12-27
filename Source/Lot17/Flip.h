#pragma once

#include "Lanai.h"

namespace Ranch
{
// The three finish selections are quotes until closing. Swapping a choice
// replaces that line item. Zero means the work hasn't been selected yet.
struct Finishes
{
    int32_t Paint = 0, Yard = 0, Furniture = 0;

    bool Valid() const;
    bool Ready() const;
    int PaintCents() const { return Paint ? 1200000 : 0; }
    int YardCents() const { return Yard ? 850000 : 0; }
    int StageCents() const { return Furniture ? 450000 : 0; }
    int Cents() const { return PaintCents()+YardCents()+StageCents(); }
};

struct Listing
{
    static constexpr int Purchase = 18000000, Equipment = 200000;
    static constexpr int GardenLength = 1500, BedLength = 500, BedWidth = 60;
    int Lawn = 0, Shade = 0, Rays = 0, Cost = 0;
    int Offers[2] = {};

    bool Ready() const { return Offers[0]>0 && Offers[1]>0; }
    int Best() const { return Offers[1]>Offers[0] ? 1 : 0; }
    int Net(int Buyer) const { return Offers[Buyer]-Cost; }
};

Listing Appraise(const Lanai& Plan, const Finishes& Choices, int ClearRays);
}
