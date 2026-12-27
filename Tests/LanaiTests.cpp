#include "Lanai.h"
#include <cassert>
#include <iostream>

using namespace Ranch;

int main()
{
    for (int Depth : {300,450})
    {
        Lanai Plan{Depth};
        assert(Plan.Valid() && !Plan.CanRepeat() && Plan.Next()==Job::Stake);
        for (int I=0; I<Lanai::Complete; ++I)
        {
            const int Cost = Plan.Cents();
            assert(Plan.Fastened() || !Plan.CanRepeat());
            assert(Plan.Advance() && Plan.Cents()>=Cost);
            if (I==3) assert(Plan.Liters()==Depth*6);
            if (I==10) assert(Plan.Next()==Job::Mark && Plan.Posts()==4 && Plan.Beams()==2);
            if (I==13) assert(Plan.Next()==Job::Nail && !Plan.CanRepeat());
            if (I==14) assert(Plan.CanRepeat() && Plan.Fastened()==1);
            Lanai Resume{Plan.Depth,Plan.Step};
            assert(Resume.Valid() && Resume.Next()==Plan.Next() && Resume.Cents()==Plan.Cents());
        }
        assert(!Plan.Advance() && Plan.Next()==Job::Enjoy && !Plan.CanRepeat());
        assert(Plan.RafterY(0)==-300 && Plan.RafterY(10)==300);
        assert(Plan.Fastened()==11 && Plan.Panels()==10 && Plan.Cents()==Depth*6000);
        assert(Plan.CutLength()==Depth+26);
        std::cout << Depth << " cm, " << Plan.Liters() << " L, $" << Plan.Cents()/100 << '\n';
    }
    for (Lanai Invalid : {Lanai{0}, Lanai{301}, Lanai{450,-1}, Lanai{300,66}})
        assert(!Invalid.Valid() && !Invalid.Advance());
}
