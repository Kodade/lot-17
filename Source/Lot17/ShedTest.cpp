#include "TrackLoader.h"
#include "ShedDemolition.h"
#include "Containers/Ticker.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
namespace
{
struct FShedRoute
{
    TWeakObjectPtr<ATrackLoader> Machine;
    double At = FPlatformTime::Seconds();
    double ImpactStart = 0, LastFrame = 0, Worst = 0;
    int ImpactFrames = 0;
    int Stage = 0;
    bool Side = false;
    bool Record = false;
    double FilmTime = At;
    int Frame = 0;
    TArray<FTransform> FirstFall, BeforePush, Saved;
    FVector Camera;

    bool Finish(bool Pass, const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("ShedRoute %s %s"),Pass ? TEXT("PASS") : TEXT("FAIL"),Why);
        FPlatformMisc::RequestExitWithStatus(false,Pass ? 0 : 1);
        return false;
    }

    bool View(bool Intact)
    {
        auto* PC = Machine->GetWorld()->GetFirstPlayerController();
        FVector Eye;
        FRotator Look;
        PC->GetPlayerViewPoint(Eye,Look);
        if (!Machine->Preview || !Eye.Equals(Camera,.5))
            return false;
        FHitResult Hit;
        const bool Blocked = Machine->GetWorld()->LineTraceSingleByChannel(
            Hit,Eye,Eye+Look.Vector()*1900,ECC_Visibility);
        if (Intact)
            return Blocked && Hit.GetActor() && Hit.GetActor()->ActorHasTag(TEXT("Shed"));
        if (Blocked)
            UE_LOG(LogTemp,Display,TEXT("ShedRoute blocked by %s at %s"),*GetNameSafe(Hit.GetActor()),*Hit.Location.ToString());
        return !Blocked;
    }

    bool Tick(float Dt)
    {
        FilmTime += Dt;
        const double Now = Record ? FilmTime : FPlatformTime::Seconds(), Age = Now-At;
        if (!Machine.IsValid() || Age>16)
            return Finish(false,TEXT("Lost loader or stage timed out"));
        auto* PC = Machine->GetWorld()->GetFirstPlayerController();
        if (!PC || !PC->GetPawn())
            return true;
        AShedDemolition* Shed = Machine->Shed;
        const auto& Rig = Machine->Rig;
        auto Key = [&](FKey K,bool Hold) {
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Hold ? IE_Pressed : IE_Released,Hold ? 1.f : 0.f));
        };
        auto Tap = [&](FKey K) { Key(K,true); Key(K,false); };
        auto Shot = [&](const TCHAR* Label) {
            if (Record && Stage>=4 && Stage<=9)
                return;
            FScreenshotRequest::RequestScreenshot(FString(Label)+TEXT(".png"),false,false);
        };
        if (Record && Stage>=4 && Stage<=9)
        {
            const FString Name = FString::Printf(TEXT("Demolition_%s_%04d.png"),Side ? TEXT("Side") : TEXT("Front"),Frame++);
            FScreenshotRequest::RequestScreenshot(Name,false,false);
        }
        auto Next = [&] {
            UE_LOG(LogTemp,Display,TEXT("ShedRoute %s stage=%d x=%.1f y=%.1f down=%d %s"),
                Side ? TEXT("Side") : TEXT("Front"),Stage,Rig.X,Rig.Y,Shed->IsDown(),*Machine->Message);
            ++Stage;
            At = Now;
        };
        // Sample the strike and first half-second of collapse before screenshot I/O.
        if (!Record && (Stage==5 || Stage==6))
        {
            if (!ImpactFrames) ImpactStart = Now;
            else Worst = FMath::Max(Worst,Now-LastFrame);
            ++ImpactFrames;
            LastFrame = Now;
        }
        switch (Stage)
        {
        case 0:
            if (Age>2) { Tap(EKeys::E); Next(); }
            break;
        case 1:
            if (PC->GetPawn()==Machine.Get())
            {
                if (!Shed->HasDoorway) return Finish(false,TEXT("Missing doorway camera"));
                Camera = Shed->Doorway.GetLocation();
                Key(EKeys::V,true); Next();
            }
            break;
        case 2:
            if (Age>1.4)
            {
                if (!View(true)) return Finish(false,TEXT("Initial sight line"));
                if (!Side) Shot(TEXT("Before"));
                Next();
            }
            break;
        case 3:
            if (Age>.45)
            {
                Key(EKeys::V,false);
                Tap(Side ? EKeys::Two : EKeys::One);
                Next();
            }
            break;
        case 4:
            if (Age>1)
            {
                if (Shed->IsDown()) return Finish(false,TEXT("Broke without driving"));
                Key(EKeys::W,true);
                Next();
            }
            break;
        case 5:
            if (Shed->IsDown())
            {
                if ((Side && Shed->Impact.Y<220) || (!Side && Shed->Impact.X>550))
                    return Finish(false,TEXT("Wrong wall"));
                Key(EKeys::W,false);
                Next();
            }
            break;
        case 6:
            if (Age>.51)
            {
                if (!Record)
                {
                    if (ImpactFrames<2) return Finish(false,TEXT("No impact sample"));
                    UE_LOG(LogTemp,Display,TEXT("ShedRoute impact %s frames=%d mean=%.2fms worst=%.2fms"),
                        Side ? TEXT("Side") : TEXT("Front"),ImpactFrames-1,
                        1000*(Now-ImpactStart)/(ImpactFrames-1),1000*Worst);
                    ImpactFrames = 0;
                    Worst = 0;
                }
                Shot(Side ? TEXT("SideBreak") : TEXT("DoorBreak"));
                Next();
            }
            break;
        case 7:
            if (Age>3.4 && Shed->CanSave())
            {
                Shed->Snapshot(BeforePush);
                if (!Side)
                    FirstFall = BeforePush;
                else
                {
                    int Different = 0;
                    for (int I=0; I<FirstFall.Num(); ++I)
                        Different += FVector::Dist(FirstFall[I].GetLocation(),BeforePush[I].GetLocation())>50;
                    UE_LOG(LogTemp,Display,TEXT("ShedRoute differing bodies %d"),Different);
                    if (Different<5) return Finish(false,TEXT("Indistinguishable falls"));
                }
                Key(EKeys::SpaceBar,true);
                Key(EKeys::W,true); Next();
            }
            break;
        case 8:
            if (Side ? Rig.Y < -180 : Rig.X > 1010)
            {
                Key(EKeys::W,false); Key(EKeys::SpaceBar,false); Next();
            }
            break;
        case 9:
            if (Age>1.2)
            {
                Shot(Side ? TEXT("SidePush") : TEXT("FrontPush")); Next();
            }
            break;
        case 10:
            if (Age>.5) { Tap(EKeys::Three); Key(EKeys::V,true); Next(); }
            break;
        case 11:
            if (Age>2.5 && Shed->CanSave())
            {
                if (!View(false)) return Finish(false,TEXT("Blocked after push"));
                Shed->Snapshot(Saved);
                int Moved = 0;
                for (int I=0; I<Saved.Num(); ++I)
                    Moved += FVector::Dist(Saved[I].GetLocation(),BeforePush[I].GetLocation())>50;
                UE_LOG(LogTemp,Display,TEXT("ShedRoute pushed %d of %d"),Moved,Saved.Num());
                if (!Moved) return Finish(false,TEXT("Debris did not move"));
                Shot(Side ? TEXT("SideReveal") : TEXT("DoorReveal"));
                Tap(EKeys::K); Next();
            }
            break;
        case 12:
            if (Age>.6)
            {
                if (Machine->Message!=TEXT("Yard saved")) return Finish(false,TEXT("Saving wreckage"));
                Tap(EKeys::H); Next();
            }
            break;
        case 13:
            if (Age>.2) { Tap(EKeys::H); Next(); }
            break;
        case 14:
            if (Age>.65)
            {
                if (!View(true) || Shed->IsDown()) return Finish(false,TEXT("Reset did not restore doors"));
                Tap(EKeys::L); Next();
            }
            break;
        case 15:
            if (Age>.6)
            {
                TArray<FTransform> Loaded;
                Shed->Snapshot(Loaded);
                if (!View(false) || Loaded.Num()!=Saved.Num()) return Finish(false,TEXT("Reload state"));
                for (int I=0; I<Loaded.Num(); ++I)
                    if (FVector::Dist(Loaded[I].GetLocation(),Saved[I].GetLocation())>5 ||
                        Loaded[I].GetRotation().AngularDistance(Saved[I].GetRotation())>.12)
                        return Finish(false,TEXT("Reload pose drift"));
                Tap(EKeys::H); Next();
            }
            break;
        case 16:
            if (Age>.2) { Tap(EKeys::H); Next(); }
            break;
        case 17:
            if (Age>.65)
            {
                if (!View(true)) return Finish(false,TEXT("Final reset view"));
                if (Side) return Finish(true,TEXT("Both impacts, push, reveal, reload and reset"));
                Side=true;
                Frame=0;
                Stage=2;
                At=Now;
            }
            break;
        }
        return true;
    }
};
}

void StartShedTest(ATrackLoader* Machine)
{
    FShedRoute Route;
    Route.Machine = Machine;
    Route.Record = FParse::Param(FCommandLine::Get(),TEXT("Lot17RecordHits"));
    if (Route.Record)
    {
        FApp::SetFixedDeltaTime(1./24.);
        FApp::SetUseFixedTimeStep(true);
    }
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
        [Route=MoveTemp(Route)](float Dt) mutable { return Route.Tick(Dt); }));
}
#endif
