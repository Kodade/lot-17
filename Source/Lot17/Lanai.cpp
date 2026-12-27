#include "Lanai.h"
#include <algorithm>
#include <cmath>

namespace Ranch
{
bool Lanai::Valid() const
{
    return (Depth==Compact || Depth==Deep) && Step>=0 && Step<=Complete;
}

Job Lanai::Next() const
{
    if (Step<5) return static_cast<Job>(Step);
    if (Posts()<4) return Job::Post;
    if (Beams()<2) return Job::Beam;
    if (Step<FirstPanel) return static_cast<Job>(int(Job::Mark)+(Step-FirstRafter)%4);
    return Step<Complete ? Job::Roof : Job::Enjoy;
}

int Lanai::Posts() const { return std::clamp(Step-5,0,4); }
int Lanai::Beams() const { return std::clamp(Step-9,0,2); }
int Lanai::Fastened() const { return std::clamp((Step-FirstRafter)/4,0,Rafters); }
int Lanai::Panels() const { return std::max(Step-FirstPanel,0); }
int Lanai::Liters() const { return Step>=4 ? Width*Depth*10/1000 : 0; }
int Lanai::CutLength() const { return int(std::lround(std::hypot(Tail()-10,24.))); }

bool Lanai::CanRepeat() const
{
    return Fastened()>0 && (Next()==Job::Mark || Next()==Job::Roof);
}

bool Lanai::Advance()
{
    if (!Valid() || Step==Complete)
        return false;
    ++Step;
    return true;
}

int Lanai::Cents() const
{
    // Fictional installed prices per square metre, shared by both work methods.
    const int Area = Width*Depth/10000;
    const int Site = (Step>=1)*2500 + (Step>=2)*7500 + (Step>=3)*5000;
    const int Slab = (Step>=4)*12500 + (Step>=5)*2500;
    const int Frame = Posts()*2500 + Beams()*7500 + Fastened()*2200;
    return Area*(Site + Slab + Frame + Panels()*2080);
}
}
