#pragma once

#include <cstdint>

namespace Ranch
{
// The step names the NEXT operation. A save needs only the depth and completed
// operation count. Geometry, quantities and the ledger all derive from those.
enum class Job { Stake, Grade, Form, Pour, Screed, Post, Beam, Mark, Saw, Set, Nail, Roof, Enjoy };

struct Lanai
{
    static constexpr int Width = 600, Compact = 300, Deep = 450, Spacing = 60;
    static constexpr int Rafters = Width/Spacing + 1;
    static constexpr int FirstRafter = 5 + 4 + 2;
    static constexpr int FirstPanel = FirstRafter + 4*Rafters;
    static constexpr int Complete = FirstPanel + Rafters-1;
    int32_t Depth = Compact, Step = 0;

    bool Valid() const;
    Job Next() const;
    bool CanRepeat() const;
    bool Advance();
    int Posts() const;
    int Beams() const;
    int Fastened() const;
    int Panels() const;
    int Liters() const;
    int Cents() const;
    int RafterY(int Index) const { return Index*Spacing - Width/2; }
    int Tail() const { return Depth + 35; }
    int CutLength() const;
};
}
