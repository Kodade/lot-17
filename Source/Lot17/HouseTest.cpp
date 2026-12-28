#include "TrackLoader.h"
#include "CottageSite.h"
#include "RanchWalker.h"
#include "Containers/Ticker.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "HAL/FileManager.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
namespace
{
struct FHouseRoute
{
    TWeakObjectPtr<ATrackLoader> Machine;
    int Step = 0, Last = -1, Frame = 0, Frames = 0;
    bool Garden = false, Restored = false, Record = false, Raised = false;
    double At = FPlatformTime::Seconds(), Clock = At, ShotAt = -1, Worst = 0;
    FGuid Saved;

    bool Finish(bool Pass,const TCHAR* Reason)
    {
        UE_LOG(LogTemp,Display,TEXT("HouseRoute %s stage=%d operation=%d %s"),
            Pass ? TEXT("PASS") : TEXT("FAIL"),Step,Last,Reason);
        FPlatformMisc::RequestExitWithStatus(false,Pass ? 0 : 1);
        return false;
    }

    bool Tick(float Dt)
    {
        using Ranch::Task;
        Clock += Dt;
        const double Now = Record ? Clock : FPlatformTime::Seconds();
        const double Age = Now-At;
        if (!Machine.IsValid() || Age>10) return Finish(false,TEXT("Lost machine or stalled task"));
        auto& Loader = *Machine.Get();
        auto* PC = Loader.GetWorld()->GetFirstPlayerController();
        if (!PC || !PC->GetPawn()) return true;
        auto Key = [&](FKey K,bool Down) {
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
        };
        auto Tap = [&](FKey K) { Key(K,true); Key(K,false); };
        if (!Loader.House)
        {
            if (Age<1.0) return true;
            Tap(EKeys::N);
            Tap(EKeys::N);
            UE_LOG(LogTemp,Display,TEXT("HouseRoute leaving Lakeview"));
            return false;
        }
        auto& Site = *Loader.House;
        const auto& H = Site.Plan;
        const TCHAR* Name = Garden ? TEXT("Oak") : TEXT("Lake");
        auto Next = [&] {
            UE_LOG(LogTemp,Display,TEXT("HouseRoute %s step=%d job=%d %s %s"),Name,Step,int(H.Next),*Loader.Message,*Site.Error);
            At = Now;
            ++Step;
        };
        auto Shot = [&](const TCHAR* Label) {
            if (Record) return true;
            if (ShotAt<0)
            {
                FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("House%s%s.png"),Name,Label),false,false);
                ShotAt = Now;
            }
            if (Now-ShotAt<.21) return false;
            ShotAt = -1;
            return true;
        };
        if (Record && Step!=25)
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Cypress_%04d.png"),Frame++),false,false);
        if (Step==10)
        {
            ++Frames;
            Worst = FMath::Max(Worst,double(Dt));
        }
        if (Step==6 && H.Next==Task::Rear && Site.Progress>.64 && !Raised && !Record)
        {
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("House%sLift.png"),Name),false,false);
            Raised = true;
        }
        if (Age<(Record ? .82 : .26) && Step!=6 && Step!=13) return true;
        switch (Step)
        {
        case 0:
            if (Age<1.5 || !Shot(TEXT("Lot"))) break;
            Tap(EKeys::E); Next(); break;
        case 1:
            if (PC->GetPawn()!=Machine.Get()) return Finish(false,TEXT("Enter"));
            if (!Record) Tap(EKeys::B);
            if (!Site.Driving()) return Finish(false,TEXT("Empty bucket"));
            Tap(EKeys::C); Key(EKeys::W,true); Next(); break;
        case 2:
            if (Loader.Rig.Bucket<H.Threshold) break;
            Key(EKeys::W,false); Next(); break;
        case 3:
            if (!Shot(TEXT("Loader"))) break;
            Tap(EKeys::B); Next(); break;
        case 4:
            if (Site.Driving()) return Finish(false,TEXT("Survey"));
            if (Garden) { Tap(EKeys::One); Tap(EKeys::Two); }
            Tap(EKeys::O); Next(); break;
        case 5:
            if (H.Garden!=int(Garden) || H.Wide==int(Garden) || Site.Mode!=EHouseMode::Build)
                return Finish(false,TEXT("Plan or early listing"));
            if (!Shot(TEXT("Survey"))) break;
            Last = -1;
            Next(); break;
        case 6:
            if (int(H.Next)!=Last)
            {
                Key(EKeys::LeftMouseButton,false);
                Last = int(H.Next);
                At = Now;
                UE_LOG(LogTemp,Display,TEXT("HouseRoute %s operation=%d %s"),Name,Last,*Site.Prompt());
                return true;
            }
            if (H.Next==Task::Partitions && !Restored && !Record)
            {
                if (Age<.42 || !Shot(TEXT("Walls"))) break;
                Saved = Site.Run;
                Tap(EKeys::K); Next(); break;
            }
            if (H.Done()) { Step = 10; At = Now; break; }
            if (!Site.Held && Age>.11)
            {
                if (H.Next==Task::Deck && !Shot(TEXT("Frame"))) break;
                if (H.Next==Task::Rear)
                {
                    Tap(EKeys::One); Tap(EKeys::Two);
                    if (H.Garden!=int(Garden) || H.Wide==int(Garden) || Loader.Rig.Bucket ||
                        Loader.Rig.Total()!=Ranch::Loader().Total()) return Finish(false,TEXT("Locked footprint or soil"));
                }
                if (H.Next==Task::Siding)
                {
                    if (Garden) { Tap(EKeys::One); Tap(EKeys::Two); }
                    else Tap(EKeys::Three);
                }
                Key(EKeys::LeftMouseButton,true);
            }
            break;
        case 7:
            if (Loader.Message!=TEXT("Cypress Point saved")) return Finish(false,TEXT("Checkpoint"));
            // Simulate the next save stopping after a partial write, in the test folder only.
            if (!FFileHelper::SaveStringToFile(TEXT("partial"),*(Site.RootPath()/TEXT("Site.bin.tmp"))))
                return Finish(false,TEXT("Interrupted write fixture"));
            Tap(EKeys::H); Next(); break;
        case 8:
            Tap(EKeys::H); Next(); break;
        case 9:
            if (!Site.Driving() || Site.Run==Saved) return Finish(false,TEXT("Reset"));
            Tap(EKeys::L);
            Step = 24; At = Now; break;
        case 24:
            if (H.Next!=Task::Partitions || Site.Run!=Saved || H.Garden!=int(Garden) ||
                H.Wide==int(Garden) || H.Liters()!=8640) return Finish(false,TEXT("Restore framing"));
            if (!IFileManager::Get().Delete(*(Site.RootPath()/TEXT("Site.bin.tmp")),true))
                return Finish(false,TEXT("Missing partial write"));
            UE_LOG(LogTemp,Display,TEXT("HouseRoute recovered %s after interrupted save"),Name);
            Restored = true;
            Step = 6; At = Now; break;
        case 10:
            if (Age<2.5) break;
            if (ShotAt<0)
                UE_LOG(LogTemp,Display,TEXT("HouseRoute sample %s views=%d mean=%.2fms worst=%.2fms"),
                    Name,Site.ClearRays(),Age*1000/Frames,Worst*1000);
            if (!Shot(TEXT("Exterior"))) break;
            Tap(EKeys::C); Next(); break;
        case 11:
            if (Age<.78 || !Shot(TEXT("Rear"))) break;
            Tap(EKeys::C); Next(); break;
        case 12:
            if (Age<1.2 || !Shot(TEXT("Room"))) break;
            Tap(EKeys::C);
            Step = 27; At = Now; break;
        case 27:
            if (Age<1 || !Shot(TEXT("Kitchen"))) break;
            Tap(EKeys::C);
            Step = 28; At = Now; break;
        case 28:
            if (Age<1 || !Shot(TEXT("Bed"))) break;
            Tap(EKeys::E);
            Step = 26; At = Now; break;
        case 26:
            Key(EKeys::W,true);
            Step = 13; At = Now; break;
        case 13:
        {
            const FVector P = Site.GetActorTransform().InverseTransformPosition(PC->GetPawn()->GetActorLocation());
            if (Age>4)
            {
                UE_LOG(LogTemp,Display,TEXT("HouseRoute stuck %s"),*P.ToString());
                return Finish(false,TEXT("Entry blocked"));
            }
            if (PC->GetPawn()==Machine.Get() || P.X<-235) break;
            Key(EKeys::W,false); Next(); break;
        }
        case 14:
        {
            if (!Shot(TEXT("Walk"))) break;
            // Check capsule clearance from the hall into the bath and bedroom.
            for (double X : {-230.,60.})
            {
                const auto& T = Site.GetActorTransform();
                FCollisionQueryParams Query(SCENE_QUERY_STAT(CottageDoors),false,PC->GetPawn());
                if (Loader.GetWorld()->SweepTestByChannel(T.TransformPosition({X,-36,116}),T.TransformPosition({X,188,116}),
                    FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(34,90),Query))
                    return Finish(false,TEXT("Room doorway blocked"));
            }
            Tap(EKeys::E); Key(EKeys::V,true); Next(); break;
        }
        case 15:
            if (Age<1.18 || !Shot(TEXT("View"))) break;
            Key(EKeys::V,false);
            Tap(EKeys::O); Next(); break;
        case 16:
        {
            const auto& Bid = Site.Bids;
            UE_LOG(LogTemp,Display,TEXT("HouseRoute bids %s views=%d cost=%d offers=%d/%d net=%d"),Name,Bid.Rays,Bid.Cost,
                Bid.Offers[0],Bid.Offers[1],Bid.Net(Garden));
            if (Site.Mode!=EHouseMode::Offers || Bid.Rays!=(Garden ? 0 : 3) || Bid.Best()!=int(Garden) ||
                Bid.Net(Garden)!=(Garden ? 3150000 : 3370000)) return Finish(false,TEXT("Appraisal"));
            Tap(Garden ? EKeys::One : EKeys::Two);
            Step = 25; At = Now; break;
        }
        case 25:
            if (Site.Selected==int(Garden)) return Finish(false,TEXT("Selection"));
            Tap(EKeys::F);
            Step = 17; At = Now; break;
        case 17:
            if (Site.Mode!=EHouseMode::Build) return Finish(false,TEXT("Restage"));
            Tap(EKeys::O); Next(); break;
        case 18:
            if (Age<1.65 || !Shot(TEXT("Offers"))) break;
            Tap(EKeys::Enter); Next(); break;
        case 19:
            if (Age<1.6) break;
            if (Site.Mode!=EHouseMode::Sold || !Site.HasAlbum() || Site.Selected!=int(Garden))
                return Finish(false,TEXT("Closing"));
            if (!Shot(TEXT("Sold"))) break;
            Tap(EKeys::Enter);
            Key(EKeys::P,true); Next(); break;
        case 20:
            if (Age<1.8 || !Shot(TEXT("Album"))) break;
            if (!Site.Album) return Finish(false,TEXT("Album"));
            Key(EKeys::P,false);
            if (Record) return Finish(true,TEXT("Recording"));
            Tap(EKeys::L); Next(); break;
        case 21:
            if (Site.Mode!=EHouseMode::Sold || Site.Run!=Saved || Site.Selected!=int(Garden) || !Site.HasAlbum())
                return Finish(false,TEXT("Sold checkpoint"));
            Tap(EKeys::H); Next(); break;
        case 22:
            Tap(EKeys::H); Next(); break;
        case 23:
            if (!Site.Driving() || Site.Run==Saved || H.Next!=Task::Stake) return Finish(false,TEXT("Replay"));
            if (Garden) return Finish(true,TEXT("Travel, grade, build, restore, walk and sell both orientations"));
            Garden = true;
            Restored = Raised = false;
            Worst = Frames = 0;
            Step = 1; At = Now; break;
        }
        return true;
    }
};
}

void StartHouseTest(ATrackLoader* Machine)
{
    FHouseRoute Route;
    Route.Machine = Machine;
    Route.Record = Machine->House && FParse::Param(FCommandLine::Get(),TEXT("Lot17RecordHouse"));
    if (Route.Record)
    {
        FApp::SetFixedDeltaTime(1./24.);
        FApp::SetUseFixedTimeStep(true);
    }
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
        [Route=MoveTemp(Route)](float Dt) mutable { return Route.Tick(Dt); }));
}
#endif
