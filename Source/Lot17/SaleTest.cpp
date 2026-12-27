#include "TrackLoader.h"
#include "LakeviewSale.h"
#include "LanaiSite.h"
#include "ShedDemolition.h"
#include "Containers/Ticker.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
namespace
{
struct FSaleRoute
{
    TWeakObjectPtr<ATrackLoader> Machine;
    double At = FPlatformTime::Seconds(), Clock = At, ShotAt = -1;
    int Step = 0, Depth = 300, Frame = 0;
    bool Full = false, Record = false;
    FGuid Id;
    int InitialBid = 0;
    double Worst = 0;
    int Frames = 0;

    bool Finish(bool Pass,const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("SaleRoute %s depth=%d step=%d %s"),Pass ? TEXT("PASS") : TEXT("FAIL"),Depth,Step,Why);
        FPlatformMisc::RequestExitWithStatus(false,Pass ? 0 : 1);
        return false;
    }

    bool Tick(float Dt)
    {
        Clock += Dt;
        const double Now = Record ? Clock : FPlatformTime::Seconds();
        const double Age = Now-At;
        if (!Machine.IsValid() || Age>18) return Finish(false,TEXT("Lost machine or timeout"));
        auto* PC = Machine->GetWorld()->GetFirstPlayerController();
        if (!PC || !PC->GetPawn()) return true;
        auto& Sale = *Machine->Sale;
        const auto& Price = Sale.Price;
        const bool Deep = Depth==450;
        auto Key = [&](FKey K,bool Down) {
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
        };
        auto Tap = [&](FKey K) { Key(K,true); Key(K,false); };
        auto Next = [&] {
            UE_LOG(LogTemp,Display,TEXT("SaleRoute %d step=%d mode=%d views=%d %s %s"),
                Depth,Step,int(Sale.Mode),Price.Rays,*Machine->Message,*Sale.Error);
            At = Now;
            ++Step;
        };
        auto Shot = [&](const TCHAR* Name) {
            if (Record) return true;
            if (ShotAt<0)
            {
                FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Sale%d%s.png"),Depth,Name),false,false);
                ShotAt = Now;
            }
            if (Now-ShotAt<.28) return false;
            ShotAt = -1;
            return true;
        };
        if (Record && Step>=3 && Step<=20)
        {
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Flip%d_%04d.png"),Depth,Frame++),false,false);
        }
        if (Step==12)
        {
            ++Frames;
            Worst = FMath::Max(Worst,double(Dt));
        }
        if (Age<(Record ? .93 : .42)) return true;
        switch (Step)
        {
        case 0:
            if (Age<1.5) break;
            if (!Full) Tap(EKeys::E);
            Next(); break;
        case 1:
            if (PC->GetPawn()!=Machine.Get()) return Finish(false,TEXT("Enter loader"));
            Id = Sale.Run;
            if (!Full)
            {
                Machine->Shed->HaulAway();
                Machine->Rig.LanaiDepth = Depth;
                Machine->Site->Restore({Depth,Ranch::Lanai::Complete},true);
            }
            Tap(EKeys::F); Next(); break;
        case 2:
            Tap(EKeys::O); Next(); break;
        case 3:
            if (Sale.Mode!=EMarket::Finish || Sale.Error.IsEmpty()) return Finish(false,TEXT("Premature listing"));
            Tap(EKeys::One); Next(); break;
        case 4:
            Tap(EKeys::Two); Next(); break;
        case 5:
            Tap(EKeys::Three); Next(); break;
        case 6:
            if (!Price.Ready() || !Sale.Error.IsEmpty()) return Finish(false,TEXT("No price"));
            if (Deep) { Tap(EKeys::One); Tap(EKeys::Three); }
            else Tap(EKeys::Two);
            Next(); break;
        case 7:
            Tap(EKeys::O); Next(); break;
        case 8:
            if (Sale.Mode!=EMarket::Offers) return Finish(false,TEXT("Offer screen"));
            InitialBid = Price.Offers[Deep];
            Tap(EKeys::F); Next(); break;
        case 9:
            if (Sale.Mode!=EMarket::Finish) return Finish(false,TEXT("Decline"));
            Tap(EKeys::Two); Next(); break;
        case 10:
            if (Sale.Picks.Yard!=(Deep ? 2 : 1) || Price.Offers[Deep]==InitialBid ||
                Price.Best()!=int(Deep) || Price.Rays!=3 || Price.Net(Deep)!=(Deep ? 2400000 : 2600000) ||
                Price.Offers[Deep]!=(Deep ? 25800000 : 25100000)) return Finish(false,TEXT("Appraisal"));
            if (ShotAt<0)
            {
                // Obstruct only the middle line from the actual slider.
                auto* Blocker = NewObject<UBoxComponent>(&Sale);
                Blocker->InitBoxExtent({10,20,25});
                Blocker->SetCollisionProfileName(TEXT("BlockAll"));
                Blocker->SetWorldLocation(Machine->Shed->Doorway.TransformPosition({960,0,0}));
                Blocker->RegisterComponent();
                const int Visible = Sale.ClearRays();
                Blocker->DestroyComponent();
                if (Visible!=2 || Sale.ClearRays()!=3) return Finish(false,TEXT("View obstruction"));
            }
            if (!Shot(TEXT("Yard"))) break;
            Tap(EKeys::K); Next(); break;
        case 11:
            if (Machine->Message!=TEXT("Yard saved")) return Finish(false,TEXT("Checkpoint"));
            Tap(EKeys::Two);
            Tap(EKeys::L);
            if (Sale.Run!=Id || Sale.Picks.Yard!=(Deep ? 2 : 1) || Sale.Mode!=EMarket::Finish)
                return Finish(false,TEXT("Recover finishes"));
            Tap(EKeys::C); Next(); break;
        case 12:
            if (Age<2.6) break;
            if (ShotAt<0)
                UE_LOG(LogTemp,Display,TEXT("SaleRoute appraisal %d lawn=%d shade=%d bids=%d/%d net=%d mean=%.2fms worst=%.2fms"),
                    Depth,Price.Lawn,Price.Shade,Price.Offers[0],Price.Offers[1],Price.Net(Deep),1000*Age/Frames,1000*Worst);
            if (!Shot(TEXT("Patio"))) break;
            Tap(EKeys::C); Tap(EKeys::O); Next(); break;
        case 13:
            if (Age<1.45) break;
            if (Sale.Selected!=int(Deep) || Sale.Mode!=EMarket::Offers) return Finish(false,TEXT("Best offer"));
            if (!Shot(TEXT("Offers"))) break;
            Tap(Deep ? EKeys::One : EKeys::Two); Next(); break;
        case 14:
            if (Sale.Selected==int(Deep)) return Finish(false,TEXT("Other buyer"));
            Tap(Deep ? EKeys::Two : EKeys::One); Next(); break;
        case 15:
            Tap(EKeys::Enter); Next(); break;
        case 16:
            if (Age<1.7) break;
            if (!Sale.Sold() || !Sale.HasAlbum() || Sale.Latest.Id!=Id ||
                Sale.Latest.Buyer!=int(Deep)) return Finish(false,TEXT("Closing"));
            if (!Shot(TEXT("Sold"))) break;
            Tap(EKeys::Enter); Key(EKeys::P,true); Next(); break;
        case 17:
            if (Age<1.6) break;
            if (!Sale.Album) return Finish(false,TEXT("Album"));
            if (!Shot(TEXT("Photos"))) break;
            Key(EKeys::P,false); Key(EKeys::V,true); Next(); break;
        case 18:
        {
            if (Age<1.2) break;
            FVector Eye;
            FRotator Look;
            PC->GetPlayerViewPoint(Eye,Look);
            if (!Eye.Equals(Machine->Shed->Doorway.GetLocation(),.5)) return Finish(false,TEXT("Door camera"));
            if (!Shot(TEXT("Door"))) break;
            Key(EKeys::V,false); Tap(EKeys::E); Next(); break;
        }
        case 19:
            if (PC->GetPawn()==Machine.Get()) return Finish(false,TEXT("Visit"));
            Tap(EKeys::E); Next(); break;
        case 20:
            Tap(EKeys::L); Next(); break;
        case 21:
            if (!Sale.Sold() || Sale.Run!=Id || Sale.Selected!=int(Deep) || !Sale.HasAlbum())
                return Finish(false,TEXT("Reopened sold run"));
            Tap(EKeys::H); Next(); break;
        case 22:
            Tap(EKeys::H); Next(); break;
        case 23:
        {
            FClosing Prior;
            if (Sale.Active() || Sale.Run==Id || Machine->Shed->IsDown() || Sale.Picks.Cents() ||
                !ALakeviewSale::ReadClosing(Id,Prior) || Prior.Price.Net(Prior.Buyer)!=(Deep ? 2400000 : 2600000))
                return Finish(false,TEXT("Replay or history"));
            Key(EKeys::P,true); Next(); break;
        }
        case 24:
            if (!Sale.Album || Sale.Latest.Id!=Id) return Finish(false,TEXT("Missing previous sale"));
            Key(EKeys::P,false);
            if (Deep) return Finish(true,TEXT("Both margins, restage, album, reload and replay"));
            if (Full)
            {
                StartLanaiTest(Machine.Get(),true);
                return false;
            }
            Depth = 450;
            At = Now;
            Frame = Frames = 0;
            Worst = 0;
            Step = 1;
            break;
        }
        return true;
    }
};
}

void StartSaleTest(ATrackLoader* Machine)
{
    FSaleRoute Route;
    Route.Machine = Machine;
    Route.Full = FParse::Param(FCommandLine::Get(),TEXT("Lot17FullFlip"));
    if (Route.Full) Route.Depth = Machine->Site->Plan.Depth;
    Route.Record = FParse::Param(FCommandLine::Get(),TEXT("Lot17RecordSale"));
    if (Route.Record)
    {
        FApp::SetFixedDeltaTime(1./24.);
        FApp::SetUseFixedTimeStep(true);
    }
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
        [Route=MoveTemp(Route)](float Dt) mutable { return Route.Tick(Dt); }));
}
#endif
