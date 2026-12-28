#include "RanchWalker.h"
#include "TrackLoader.h"
#include "Camera/CameraActor.h"
#include "Containers/Ticker.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
namespace
{
// Walk using movement input and the real capsule, never teleport through obstacles.
struct FRanchWalk
{
    TWeakObjectPtr<UWorld> World;
    double Began = FPlatformTime::Seconds();
    double Reached = 0;
    double SampleStart = 0;
    double LastFrame = 0;
    double Worst = 0;
    int32 Frames = 0;
    int32 Index = 0;

    struct FMark
    {
        FVector2D XY;
        float Yaw;
        const TCHAR* Shot;
    };

    static bool Finish(bool Passed, const TCHAR* Reason)
    {
        UE_LOG(LogTemp, Display, TEXT("Lot17Walk %s %s"), Passed ? TEXT("PASS") : TEXT("FAIL"), Reason);
        FPlatformMisc::RequestExitWithStatus(false, Passed ? 0 : 1);
        return false;
    }

    bool Tick(float)
    {
        static const FMark Marks[] = {
            {{-135, 0}, 0, TEXT("Doorway")},
            {{325, 0}, 0, nullptr},
            {{325, -395}, 0, TEXT("Lakeside")},
            {{1160, -395}, 0, nullptr},
            {{1640, 302}, 180, TEXT("Listing")}
        };
        const double Now = FPlatformTime::Seconds();
        if (!World.IsValid() || Now - Began > 110)
            return Finish(false, TEXT("Route timeout or map changed"));

        APlayerController* PC = World->GetFirstPlayerController();
        ARanchWalker* Walker = PC ? Cast<ARanchWalker>(PC->GetPawn()) : nullptr;
        if (!Walker || !PC->GetWorld()->GetGameViewport())
            return true;
        if (Index == UE_ARRAY_COUNT(Marks))
        {
            if (FScreenshotRequest::IsScreenshotRequested())
                return true;
            return Finish(true, TEXT("Route complete"));
        }

        const FMark& Mark = Marks[Index];
        const FVector2D Offset = Mark.XY - FVector2D(Walker->GetActorLocation());
        // Cross the threshold through the same W binding as a human player.
        if (Index == 1)
        {
            if (Offset.X > 30)
                return true;
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W, IE_Released, 0.f));
            ++Index;
            return true;
        }
        if (Offset.Size() > 20)
        {
            const FVector Direction = FVector(Offset, 0).GetSafeNormal();
            PC->SetControlRotation(Direction.Rotation());
            Walker->AddMovementInput(Direction);
            return true;
        }
        if (!Mark.Shot)
        {
            ++Index;
            return true;
        }

        PC->SetControlRotation(FRotator(-3, Mark.Yaw, 0));
        if (!Reached)
            Reached = Now;
        if (Now - Reached < 4)
            return true;

        if (!LastFrame)
            SampleStart = Now;
        else
        {
            Worst = FMath::Max(Worst, Now - LastFrame);
            ++Frames;
        }
        LastFrame = Now;
        if (Now - SampleStart < 5)
            return true;

        FVector Eye;
        FRotator Look;
        PC->GetPlayerViewPoint(Eye, Look);
        if (Index == 0 || Index == 4)
        {
            bool Matched = false;
            for (TActorIterator<ACameraActor> It(World.Get()); It; ++It)
                Matched |= It->ActorHasTag(Mark.Shot) && FVector::Dist(It->GetActorLocation(), Eye) < 35;
            if (!Matched)
                return Finish(false, TEXT("Camera mark missing or misplaced"));
        }
        FHitResult Hit;
        const bool HitShed = World->LineTraceSingleByChannel(Hit, Eye, Eye + Look.Vector() * 1900,
            ECC_Visibility, FCollisionQueryParams(SCENE_QUERY_STAT(RanchView), false, Walker))
            && Hit.GetActor() && Hit.GetActor()->ActorHasTag(TEXT("Shed"));
        if (HitShed != (Index == 0) || (Index == 2 && Hit.bBlockingHit))
            return Finish(false, TEXT("Unexpected shed sight line"));

        const FIntPoint Size = World->GetGameViewport()->Viewport->GetSizeXY();
        UE_LOG(LogTemp, Display, TEXT("Lot17Walk %s %dx%d eye=%s frames=%d mean=%.2fms worst=%.2fms"),
            Mark.Shot, Size.X, Size.Y, *Eye.ToString(), Frames, 1000 * (Now - SampleStart) / Frames, Worst * 1000);
        FScreenshotRequest::RequestScreenshot(FString(Mark.Shot) + TEXT(".png"), false, false);
        if (Index == 0)
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W, IE_Pressed, 1.f));
        ++Index;
        Reached = LastFrame = Worst = 0;
        Frames = 0;
        return true;
    }
};
}
#endif

void ARanchGameMode::StartPlay()
{
    Super::StartPlay();
    ATrackLoader* Machine = GetWorld()->SpawnActor<ATrackLoader>();
#if !UE_BUILD_SHIPPING
    if (FApp::IsGame() && !GIsEditor && FParse::Param(FCommandLine::Get(), TEXT("Lot17HouseTest")))
        StartHouseTest(Machine);
    else if (FApp::IsGame() && !GIsEditor && FParse::Param(FCommandLine::Get(), TEXT("Lot17SaleTest")))
    {
        if (FParse::Param(FCommandLine::Get(), TEXT("Lot17FullFlip"))) StartLanaiTest(Machine);
        else StartSaleTest(Machine);
    }
    else if (FApp::IsGame() && !GIsEditor && FParse::Param(FCommandLine::Get(), TEXT("Lot17LanaiTest")))
        StartLanaiTest(Machine);
    if (FApp::IsGame() && !GIsEditor && FParse::Param(FCommandLine::Get(), TEXT("Lot17ShedTest")))
        StartShedTest(Machine);
    if (FApp::IsGame() && !GIsEditor && FParse::Param(FCommandLine::Get(), TEXT("Lot17LoaderTest")))
        StartLoaderTest(GetWorld(), Machine);
    if (FApp::IsGame() && !GIsEditor && FParse::Param(FCommandLine::Get(), TEXT("Lot17WalkTest")))
    {
        FTSTicker::GetCoreTicker().AddTicker(
            FTickerDelegate::CreateLambda([Walk = FRanchWalk{GetWorld()}](float Dt) mutable { return Walk.Tick(Dt); }));
    }
#endif
}
