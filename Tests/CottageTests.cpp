#include "Cottage.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace Ranch;
    for (int Garden=0; Garden<2; ++Garden)
        for (int Wide=0; Wide<2; ++Wide)
        {
            Cottage House{Task::Stake,Garden,Wide};
            Loader Rig;
            const int Volume = Rig.Total();
            for (int I=0; I<180 && Rig.Bucket<Cottage::Threshold; ++I) Rig.Tick({1});
            assert(Rig.Bucket>=Cottage::Threshold);
            int Walls = 0;
            while (!House.Done())
            {
                assert(!House.Appraise(3).Ready());
                if (House.Next==Task::Grade)
                {
                    House.Grade(Rig);
                    assert(Rig.Total()==Volume && !Rig.Bucket && Rig.Height(930,800)<2);
                    Loader Saved;
                    assert(Saved.Decode(Rig.Encode()) && Saved.Total()==Volume);
                }
                if (House.Standing())
                {
                    ++Walls;
                    House.Choose(0);
                    House.Choose(1);
                    assert(House.Garden==Garden && House.Wide==Wide);
                }
                int Cost = House.Cost();
                assert(House.Advance() && House.Cost()>Cost);
            }
            assert(Walls==4 && House.Liters()==8640 && !House.Advance());
            assert(!House.Appraise(-1).Ready() && !House.Appraise(4).Ready());
            const int Cost = House.Cost();
            for (int I=0; I<3; ++I) House.Choose(I);
            auto Bid = House.Appraise(Garden ? 0 : Wide ? 3 : 1);
            assert(Bid.Ready() && Bid.Cost==Cost && Bid.Best()==Garden && Bid.Net(Bid.Best())>0);
            assert(House.Appraise(3).Offers[0]-House.Appraise(0).Offers[0]==1800000);
            std::printf("Garden %d wide %d cost %d offer %d net %d\n",Garden,Wide,Cost/100,Bid.Offers[Garden]/100,Bid.Net(Garden)/100);
        }
    Cottage Bad;
    Bad.Next = Task(99);
    assert(!Bad.Advance() && !Bad.Appraise(3).Ready());
}
