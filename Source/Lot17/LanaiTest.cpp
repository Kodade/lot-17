#include "TrackLoader.h"
#include "LanaiSite.h"
#include "ShedDemolition.h"
#include "Containers/Ticker.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
namespace
{
struct FLanaiRoute
{
    TWeakObjectPtr<ATrackLoader> Machine;
    TArray<FVector> Hand;
    int Stage = 0, Last = -1, Depth = 300;
    double At = FPlatformTime::Seconds(), Since = At, Start = At, Worst = 0;
    int Frames = 0;
    bool Selling = false;
    bool Loaded = false, Mouse = false, Short = false;
    FKey Slide;
    double ShotAt = -1;

    bool Finish(bool Pass, const TCHAR* Reason)
    {
        UE_LOG(LogTemp,Display,TEXT("LanaiRoute %s stage=%d step=%d %s"),Pass ? TEXT("PASS") : TEXT("FAIL"),Stage,Last,Reason);
        FPlatformMisc::RequestExitWithStatus(false,Pass ? 0 : 1);
        return false;
    }

    bool Tick(float Dt)
    {
        const double Now = FPlatformTime::Seconds(), Age = Now-At;
        if (!Machine.IsValid() || Age>125 || Now-Start>300) return Finish(false,TEXT("Timeout"));
        auto* PC = Machine->GetWorld()->GetFirstPlayerController();
        if (!PC || !PC->GetPawn()) return true;
        auto& Site = *Machine->Site;
        const auto& Plan = Site.Plan;
        auto Key = [&](FKey K,bool Down) {
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
        };
        auto Tap = [&](FKey K) { Key(K,true); Key(K,false); };
        auto Shot = [&](const TCHAR* Name) {
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Lanai%d%s.png"),Depth,Name),false,false);
        };
        auto Capture = [&](const TCHAR* Name) {
            if (ShotAt<0) { Shot(Name); ShotAt=Now; }
            if (Now-ShotAt<.28) return false;
            ShotAt = -1;
            return true;
        };
        auto Next = [&] {
            UE_LOG(LogTemp,Display,TEXT("LanaiRoute depth=%d stage=%d step=%d %s"),Depth,Stage,Plan.Step,*Machine->Message);
            ++Stage;
            At = Now;
        };
        switch (Stage)
        {
        case 0:
            if (Age>1.6) { Tap(EKeys::E); Next(); }
            break;
        case 1:
            if (PC->GetPawn()==Machine.Get() && Age>.4) { Tap(EKeys::B); Next(); }
            break;
        case 2:
            if (Age>.45)
            {
                if (Site.Building) return Finish(false,TEXT("Started on intact lot"));
                if (!Capture(TEXT("Cab"))) break;
                Tap(EKeys::One);
                Next();
            }
            break;
        case 3:
            if (Age>.4) { Key(EKeys::W,true); Next(); }
            break;
        case 4:
            if (Machine->Shed->IsDown()) { Key(EKeys::W,false); Next(); }
            break;
        case 5:
            if (Age>3 && Machine->Shed->CanSave()) { Tap(EKeys::B); Next(); }
            break;
        case 6:
            if (Age>.35)
            {
                if (!Site.Building) return Finish(false,TEXT("No survey"));
                Tap(Depth==300 ? EKeys::One : EKeys::Two);
                Tap(EKeys::R);
                Next();
            }
            break;
        case 7:
            if (Age>.65)
            {
                if (Site.Crew || Plan.Depth!=Depth) return Finish(false,TEXT("Depth or early crew"));
                Shot(TEXT("Survey"));
                Last = -1;
                Loaded = false;
                Next();
            }
            break;
        case 8:
            if (Plan.Step!=Last)
            {
                if (Mouse) Key(EKeys::LeftMouseButton,false);
                Mouse = false;
                Last = Plan.Step;
                Since = Now;
                if (Selling && Last==15) Tap(EKeys::R);
                if (Last==31 && !Loaded && !Selling)
                {
                    Tap(EKeys::K);
                    Next();
                }
                else if (Last==Plan.Complete)
                {
                    Hand = Site.Vertices();
                    Stage = 14;
                    At = Now;
                }
                return true;
            }
            if (Now-Since>5) return Finish(false,TEXT("Stalled hand operation"));
            if (Now-Since<.14 || Mouse || Site.Crew) break;
            if (Plan.Next()==Ranch::Job::Mark)
            {
                if (!Site.OnLine())
                {
                    FKey Required = Site.Pencil<0 ? EKeys::D : EKeys::A;
                    if (Required!=Slide)
                    {
                        if (Slide.IsValid()) Key(Slide,false);
                        Key(Required,true);
                        Slide = Required;
                    }
                    break;
                }
                if (Slide.IsValid()) { Key(Slide,false); Slide = FKey(); break; }
            }
            if (Last==4) Shot(TEXT("Wet"));
            if (Last==11) Shot(TEXT("Mark"));
            if (Last==12) Shot(TEXT("Saw"));
            if (Last==14) Shot(TEXT("Nail"));
            if (Last==21) Shot(TEXT("Frame"));
            if (Last==58) Shot(TEXT("Roof"));
            Mouse = true;
            Key(EKeys::LeftMouseButton,true);
            break;
        case 9:
            if (Age>.5)
            {
                if (Machine->Message!=TEXT("Yard saved")) return Finish(false,TEXT("Save"));
                Tap(EKeys::H); Next();
            }
            break;
        case 10:
            if (Age>.2) { Tap(EKeys::H); Next(); }
            break;
        case 11:
            if (Age>.4)
            {
                if (Plan.Step || Machine->Shed->IsDown()) return Finish(false,TEXT("Reset"));
                Tap(EKeys::L); Next();
            }
            break;
        case 12:
            if (Age>.45)
            {
                if (Plan.Step!=31 || Plan.Depth!=Depth || !Site.Building || Plan.Fastened()!=5)
                    return Finish(false,TEXT("Restore framing"));
                Loaded = true;
                if (Short) Tap(EKeys::R);
                Stage = 8;
                Since = At = Now;
            }
            break;
        case 14:
            if (Age>1.3)
            {
                FVector Eye;
                FRotator Look;
                PC->GetPlayerViewPoint(Eye,Look);
                FHitResult Hit;
                if (Hand.IsEmpty() || Plan.Cents()!=Depth*6000 || Plan.Panels()!=10 || Plan.Liters()!=Depth*6 ||
                    !Eye.Equals(FVector(44,0,180),1) || Machine->GetWorld()->LineTraceSingleByChannel(
                        Hit,Eye,Eye+Look.Vector()*1900,ECC_Visibility))
                    return Finish(false,TEXT("Quantities or lake view"));
                if (Selling)
                {
                    StartSaleTest(Machine.Get());
                    return false;
                }
                if (!Capture(TEXT("Lake"))) break;
                Tap(EKeys::C); Next();
            }
            break;
        case 15:
            if (Age>1.3) { if (!Capture(TEXT("Exterior"))) break; Key(EKeys::V,true); Next(); }
            break;
        case 16:
            if (Age>1.1) { if (!Capture(TEXT("Door"))) break; Key(EKeys::V,false); Tap(EKeys::L); Next(); }
            break;
        case 17:
            if (Age>.5)
            {
                if (Plan.Step!=31 || !Plan.CanRepeat()) return Finish(false,TEXT("Repeat from save"));
                Tap(EKeys::R);
                Frames = 0;
                Worst = 0;
                Next();
            }
            break;
        case 18:
            ++Frames;
            Worst = FMath::Max(Worst,double(Dt));
            if (Age>1 && !Site.Crew)
            {
                if (Plan.Step!=Plan.Complete || Plan.Depth!=Depth || Site.Vertices()!=Hand ||
                    Plan.Cents()!=Depth*6000 || Plan.Liters()!=Depth*6 || Plan.Fastened()!=11)
                    return Finish(false,TEXT("Crew differs"));
                UE_LOG(LogTemp,Display,TEXT("LanaiRoute match depth=%d vertices=%d cents=%d liters=%d crew mean=%.2fms worst=%.2fms"),
                    Depth,Hand.Num(),Plan.Cents(),Plan.Liters(),1000*Age/Frames,1000*Worst);
                Tap(EKeys::H); Next();
            }
            break;
        case 19:
            if (Age>.3) { Tap(EKeys::H); Next(); }
            break;
        case 20:
            if (Age>.55)
            {
                if (Plan.Step || Site.Building || Machine->Shed->IsDown() || !Site.Vertices().IsEmpty())
                    return Finish(false,TEXT("Final reset"));
                if (Depth==450 || Short) return Finish(true,Short ? TEXT("Smoke") : TEXT("Both sizes, hand and crew, reload and reset"));
                Depth = 450;
                Stage = 1;
                At = Now;
            }
            break;
        }
        return true;
    }
};
}

void StartLanaiTest(ATrackLoader* Machine, bool DeepRun)
{
    FLanaiRoute Route;
    Route.Machine = Machine;
    Route.Selling = FParse::Param(FCommandLine::Get(),TEXT("Lot17SaleTest"));
    if (DeepRun) { Route.Depth=450; Route.Stage=1; }
    Route.Short = FParse::Param(FCommandLine::Get(),TEXT("Lot17Quick"));
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
        [Route=MoveTemp(Route)](float Dt) mutable { return Route.Tick(Dt); }));
}
#endif
