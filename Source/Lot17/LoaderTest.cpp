#include "TrackLoader.h"
#include "RanchWalker.h"
#include "Containers/Ticker.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
namespace
{
// Exercise the real input bindings and player possession in both Mac targets.
struct FLoaderRoute
{
    TWeakObjectPtr<ATrackLoader> Machine;
    double Began = FPlatformTime::Seconds(), At = Began, Last = 0, Worst = 0, Sum = 0;
    int Step = 0, Count = 0, SavedBucket = 0;
    float SavedX = 0, MaxRise = 0, MaxLoad = 0, DumpX = 0;
    bool Captured = false;

    bool Finish(bool Pass, const TCHAR* Reason)
    {
        UE_LOG(LogTemp, Display, TEXT("LoaderRoute %s %s"),Pass ? TEXT("PASS") : TEXT("FAIL"),Reason);
        FPlatformMisc::RequestExitWithStatus(false,Pass ? 0 : 1);
        return false;
    }

    bool Tick(float)
    {
        const double Now = FPlatformTime::Seconds(), Age = Now-At;
        if (!Machine.IsValid() || Now-Began > 105 || Age > 17)
            return Finish(false,TEXT("Timeout or lost loader"));
        auto* PC = Machine->GetWorld()->GetFirstPlayerController();
        if (!PC || !PC->GetPawn())
            return true;
        auto Key = [&](FKey K,bool Down) {
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
        };
        auto Tap = [&](FKey K) { Key(K,true); Key(K,false); };
        auto Shot = [](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(FString(Name)+TEXT(".png"),false,false); };
        const auto& L = Machine->Rig;
        auto Next = [&] {
            UE_LOG(LogTemp,Display,TEXT("LoaderRoute %d x=%.1f z=%.1f lift=%.1f curl=%.1f cc=%d message=%s"),
                Step,L.X,L.Z,L.Lift,L.Curl,L.Bucket,*Machine->Message);
            ++Step;
            Captured = false;
            At = Now;
        };
        if (L.Total()!=1345480)
            return Finish(false,TEXT("Soil balance"));
        if (Step>=2 && Step<=12 && PC->GetPawn()!=Machine.Get())
            return Finish(false,TEXT("Lost driver"));
        if ((Step==2 && Age>1) || Step==3 || Step==7 || Step==8)
        {
            if (Last)
            {
                Sum += Now-Last;
                Worst = FMath::Max(Worst,Now-Last);
                ++Count;
            }
            Last = Now;
            MaxLoad = FMath::Max(MaxLoad,L.Load);
        }
        else
            Last = 0;
        switch (Step)
        {
        case 0:
            if (Age>3) { Tap(EKeys::E); Next(); }
            break;
        case 1:
            if (PC->GetPawn()==Machine.Get()) Next();
            break;
        case 2:
            if (Age>.6 && !Captured) { Shot(TEXT("Cockpit")); Captured=true; }
            if (Age>4) { Key(EKeys::W,true); Next(); }
            break;
        case 3:
            if (L.Bucket>335000)
            {
                Key(EKeys::W,false); Key(EKeys::Up,true); Key(EKeys::Left,true);
                Tap(EKeys::C); Next();
            }
            break;
        case 4:
            if (L.Lift>=29)
            {
                Key(EKeys::Up,false); Key(EKeys::Left,false);
                if (!Machine->Follow || L.Curl<25) return Finish(false,TEXT("Lift, tilt or follow"));
                Next();
            }
            break;
        case 5:
            if (Age>.8 && !Captured) { Shot(TEXT("Loaded")); Captured=true; }
            if (Age>2)
            {
                SavedBucket=L.Bucket; SavedX=L.X; Tap(EKeys::K); Next();
            }
            break;
        case 6:
            if (Age>.6)
            {
                if (Machine->Message!=TEXT("Yard saved")) return Finish(false,TEXT("Save"));
                Tap(EKeys::C); Key(EKeys::W,true); Next();
            }
            break;
        case 7:
            if (L.X>1120)
            {
                if (L.Bucket!=SavedBucket || Machine->Follow) return Finish(false,TEXT("Carry"));
                Key(EKeys::W,false); Next();
            }
            break;
        case 8:
            if (Age>1) { Tap(EKeys::C); Key(EKeys::Right,true); Next(); }
            break;
        case 9:
            if (L.Bucket>0 && L.Bucket<SavedBucket/2) { Shot(TEXT("Tip")); Next(); }
            break;
        case 10:
            if (L.Bucket==0)
            {
                Key(EKeys::Right,false); Key(EKeys::Left,true); Key(EKeys::W,true);
                DumpX=L.X+L.EdgeX;
                if (L.Height(DumpX,L.Y)<5) return Finish(false,TEXT("No deposited mound"));
                Next();
            }
            break;
        case 11:
            if (L.Curl>=0) Key(EKeys::Left,false);
            MaxRise=FMath::Max(MaxRise,L.Z);
            if (L.X>DumpX+20)
            {
                Key(EKeys::W,false);
                if (MaxRise<5) return Finish(false,TEXT("Tracks missed new ground"));
                Next();
            }
            break;
        case 12:
            if (Age>.6 && !Captured) { Shot(TEXT("Crossing")); Captured=true; }
            if (Age>1.2) { Tap(EKeys::E); Next(); }
            break;
        case 13:
            if (Age>.6 && !Captured) { Shot(TEXT("Dismount")); Captured=true; }
            if (Age>1 && Cast<ARanchWalker>(PC->GetPawn()))
            {
                Tap(EKeys::E); Next();
            }
            break;
        case 14:
            if (PC->GetPawn()==Machine.Get()) { Tap(EKeys::L); Next(); }
            break;
        case 15:
            if (Age>.5)
            {
                if (L.X!=SavedX || SavedBucket!=L.Bucket || Machine->Message!=TEXT("Yard restored"))
                    return Finish(false,TEXT("Reload"));
                Key(EKeys::SpaceBar,true); Key(EKeys::D,true); Key(EKeys::S,true); Next();
            }
            break;
        case 16:
            if (Age>1.25)
            {
                Key(EKeys::SpaceBar,false); Key(EKeys::D,false); Key(EKeys::S,false);
                if (L.Lift>.1f || FMath::Abs(L.Curl)>.1f) return Finish(false,TEXT("Dig position"));
                if (L.X>=SavedX-10 || L.Yaw<15) return Finish(false,TEXT("Reverse or steering"));
                const auto Size = PC->GetWorld()->GetGameViewport()->Viewport->GetSizeXY();
                UE_LOG(LogTemp,Display,TEXT("LoaderRoute cab %dx%d frames=%d mean=%.2fms worst=%.2fms rise=%.1fcm maxLoad=%.2f"),
                    Size.X,Size.Y,Count,1000*Sum/Count,Worst*1000,MaxRise,MaxLoad);
                return Finish(true,TEXT("Drive, carry, tip, cross, exit and restore"));
            }
            break;
        }
        return true;
    }
};
}

void StartLoaderTest(UWorld*, ATrackLoader* Machine)
{
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
        [Route=FLoaderRoute{Machine}](float Dt) mutable { return Route.Tick(Dt); }));
}
#endif
