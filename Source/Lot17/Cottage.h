#pragma once

#include "Earthworks.h"
#include "Flip.h"

namespace Ranch
{
// Each checkpoint names the next operation. A wall pivots on its sill until committed.
enum class Task : int32_t
{
    Stake, Grade, Footing, Slab, Rear, Front, Left, Right, Partitions, Trusses,
    Deck, Metal, Siding, Openings, Floor, Kitchen, Bedroom, Porch, Drive, Plant, Finished
};

struct Cottage
{
    static constexpr int Length = 900, Width = 800, Threshold = 80000;
    Task Next = Task::Stake;
    int32_t Garden = 0, Wide = 1;
    Finishes Finish{1,1,1};

    bool Valid() const;
    bool Done() const { return Next==Task::Finished; }
    bool Standing() const { return Next>=Task::Rear && Next<=Task::Right; }
    bool Advance();
    void Choose(int Slot);
    int SiteCost() const;
    int ShellCost() const;
    int InteriorCost() const;
    int Cost() const;
    int Liters() const { return Next>Task::Slab ? Length*Width*12/1000 : 0; }
    int Window() const { return Wide ? 288 : 128; }
    Listing Appraise(int Views) const;
    void Grade(Loader& Rig) const;
};
}
