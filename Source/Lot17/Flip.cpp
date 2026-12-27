#include "Flip.h"

namespace Ranch
{
bool Finishes::Valid() const
{
    return Paint>=0 && Paint<=2 && Yard>=0 && Yard<=2 && Furniture>=0 && Furniture<=2;
}

bool Finishes::Ready() const
{
    return Valid() && Paint && Yard && Furniture;
}

Listing Appraise(const Lanai& Plan, const Finishes& Choices, int ClearRays)
{
    Listing L;
    if (!Plan.Valid() || !Choices.Valid() || ClearRays<0 || ClearRays>3)
        return L;
    L.Cost = L.Purchase + L.Equipment + Plan.Cents() + Choices.Cents();
    if (Plan.Next()!=Job::Enjoy) return L;
    const int Beds = Choices.Yard==2 ? 2*L.BedWidth*L.BedLength : 0;
    L.Shade = Plan.Width*Plan.Depth/10000;
    L.Lawn = (Plan.Width*(L.GardenLength-Plan.Depth)-Beds)/10000;
    L.Rays = ClearRays;
    if (!Choices.Ready()) return L;

    // Game prices in cents. Each household values the same yard differently.
    L.Offers[0] = 20900000 + 50000*L.Lawn + 100000*L.Rays + (Choices.Furniture==1 ? 300000 : 0);
    L.Offers[1] = 21600000 + 100000*L.Shade + 300000*L.Rays
        + (Choices.Furniture==2 ? 400000 : 0) + (Choices.Yard==2 ? 200000 : 0);
    return L;
}
}
