#include "RanchWalker.h"
#include "TrackLoader.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, Lot17, "Lot17");

ARanchGameMode::ARanchGameMode()
{
    DefaultPawnClass = ARanchWalker::StaticClass();
    HUDClass = ARanchHUD::StaticClass();
}

ARanchWalker::ARanchWalker()
{
    GetCapsuleComponent()->InitCapsuleSize(34.f, 90.f);
    GetCharacterMovement()->MaxWalkSpeed = 320.f;
    bUseControllerRotationYaw = true;

    // The capsule is centered at the waist. Put the lens 165 cm above the ground.
    UCameraComponent* Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
    Camera->SetupAttachment(GetCapsuleComponent());
    Camera->SetRelativeLocation(FVector(0, 0, 75));
    Camera->bUsePawnControlRotation = true;
    Camera->FieldOfView = 85.f;
}

void ARanchWalker::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAction("Travel",IE_Pressed,this,&ARanchWalker::Travel);
    Input->BindAction("Operate", IE_Pressed, this, &ARanchWalker::EnterLoader);
    Input->BindAxis("Forward", this, &ARanchWalker::MoveForward);
    Input->BindAxis("Strafe", this, &ARanchWalker::Strafe);
    Input->BindAxis("LookX", this, &APawn::AddControllerYawInput);
    Input->BindAxis("LookY", this, &APawn::AddControllerPitchInput);
}

bool ARanchWalker::Cypress() const
{
    return GetWorld()->GetMapName().EndsWith(TEXT("CypressPoint"));
}

bool ARanchWalker::Leaving() const
{
    return TravelUntil>GetWorld()->GetTimeSeconds();
}

void ARanchWalker::Travel()
{
    if (Leaving())
        UGameplayStatics::OpenLevel(this,Cypress() ? TEXT("/Game/Lot17/Maps/LakeviewRanch") : TEXT("/Game/Lot17/Maps/CypressPoint"));
    else TravelUntil = GetWorld()->GetTimeSeconds()+4;
}

void ARanchWalker::EnterLoader()
{
    TravelUntil = 0;
    TActorIterator<ATrackLoader> It(GetWorld());
    if (It)
        It->Enter(this);
}

void ARanchWalker::MoveForward(float Value)
{
    AddMovementInput(GetActorForwardVector(), Value);
}

void ARanchWalker::Strafe(float Value)
{
    AddMovementInput(GetActorRightVector(), Value);
}
