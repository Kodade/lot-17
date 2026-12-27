#include "Flip.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

int main()
{
    using namespace Ranch;
    const Lanai Short{300,Lanai::Complete}, Long{450,Lanai::Complete};
    const Finishes Dogs{1,1,1}, Dinner{2,2,2};
    auto A = Appraise(Short,Dogs,3), B = Appraise(Long,Dinner,3);
    assert(A.Shade==18 && A.Lawn==72 && A.Cost==22500000 && A.Best()==0);
    assert(A.Offers[0]==25100000 && A.Net(0)==2600000 && A.Offers[1]==24300000);
    assert(B.Shade==27 && B.Lawn==57 && B.Cost==23400000 && B.Best()==1);
    assert(B.Offers[1]==25800000 && B.Net(1)==2400000 && B.Offers[0]==24050000);
    assert(B.Offers[1]>A.Offers[0] && B.Net(1)<A.Net(0));
    assert(!Appraise({300,64},Dogs,3).Ready());
    assert(!Appraise({301,65},Dinner,3).Ready());
    for (int I : {-1,0,3})
        assert(!Appraise(Short,{I,1,1},3).Ready() && !Appraise(Long,{1,I,1},3).Ready() &&
               !Appraise(Long,{1,1,I},3).Ready());
    for (int I : {-1,4}) assert(!Appraise(Short,Dogs,I).Ready());
    for (auto P : {Short,Long})
        for (int Paint : {1,2})
            for (int Yard : {1,2})
                for (int Stage : {1,2})
                {
                    Finishes F{Paint,Yard,Stage};
                    auto Clear = Appraise(P,F,3);
                    assert(Clear.Ready() && F.Cents()==2500000);
                    for (int I=0; I<3; ++I)
                    {
                        auto Blocked = Appraise(P,F,I);
                        assert(Clear.Net(0)-Blocked.Net(0)==(3-I)*100000);
                        assert(Clear.Net(1)-Blocked.Net(1)==(3-I)*300000);
                    }
                }
    std::printf("Flip passed. Compact $%d net $%d. Deep $%d net $%d.\n",
        A.Offers[0]/100,A.Net(0)/100,B.Offers[1]/100,B.Net(1)/100);
}
