#include "Cottage.h"
#include <algorithm>

namespace Ranch
{
bool Cottage::Valid() const
{
    return Next>=Task::Stake && Next<=Task::Finished && (Garden==0 || Garden==1) &&
        (Wide==0 || Wide==1) && Finish.Ready();
}

bool Cottage::Advance()
{
    if (!Valid() || Done()) return false;
    Next = Task(int(Next)+1);
    return true;
}

void Cottage::Choose(int Slot)
{
    if (Next==Task::Stake)
    {
        if (Slot==0) Garden = 1-Garden;
        if (Slot==1) Wide = 1-Wide;
    }
    else if (Next>=Task::Siding)
    {
        if (Slot==0) Finish.Paint = 3-Finish.Paint;
        if (Slot==1) Finish.Yard = 3-Finish.Yard;
        if (Slot==2) Finish.Furniture = 3-Finish.Furniture;
    }
}

// Fictional installed prices in cents. Progress and the closing use the same ledger.
int Cottage::SiteCost() const
{
    return 6200000 + (Next>Task::Stake)*200000 + (Next>Task::Grade)*350000 +
        (Next>Task::Footing)*850000 + (Next>Task::Slab)*1200000 + (Next>Task::Drive)*550000;
}

int Cottage::ShellCost() const
{
    return std::clamp(int(Next)-int(Task::Rear),0,4)*450000 + (Next>Task::Partitions)*500000 +
        (Next>Task::Trusses)*850000 + (Next>Task::Deck)*600000 + (Next>Task::Metal)*950000 +
        (Next>Task::Siding)*Finish.PaintCents() + (Next>Task::Openings)*(750000+Wide*380000) +
        (Next>Task::Porch)*650000;
}

int Cottage::InteriorCost() const
{
    return (Next>Task::Floor)*550000 + (Next>Task::Kitchen)*1650000 +
        (Next>Task::Bedroom)*(650000+Finish.StageCents());
}

int Cottage::Cost() const
{
    return SiteCost()+ShellCost()+InteriorCost()+(Next>Task::Plant)*Finish.YardCents();
}

Listing Cottage::Appraise(int Views) const
{
    Listing Result;
    if (!Valid() || !Done() || Views<0 || Views>3) return Result;
    Result.Cost = Cost();
    Result.Rays = Views;
    Result.Offers[0] = 22200000 + Views*600000 + (Finish.Furniture==2)*350000 + Wide*200000;
    Result.Offers[1] = 21800000 + Garden*1400000 + (Finish.Yard==2)*400000 + (!Wide)*350000;
    return Result;
}

// Spread the stockpile and bucket over the foundation bed without discarding a cm³.
void Cottage::Grade(Loader& Rig) const
{
    const int Total = Rig.Total(), Count = Length*Width/(Loader::Step*Loader::Step);
    Rig = Loader{};
    int Index = 0;
    for (int Y=0; Y<Loader::Rows; ++Y)
        for (int X=0; X<Loader::Width; ++X)
        {
            const int A = Loader::Left+X*Loader::Step-960, B = Loader::Top+Y*Loader::Step-980;
            Cell& C = Rig.Cells[Y*Loader::Width+X];
            C = {};
            const int W = Garden ? Width : Length, H = Garden ? Length : Width;
            if (A>=-W/2 && A<W/2 && B>=-H/2 && B<H/2)
            {
                C.Soil = Total/Count + (Index<Total%Count);
                ++Index;
            }
        }
    Rig.Pose();
}
}
