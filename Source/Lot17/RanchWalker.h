#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "RanchWalker.generated.h"

UCLASS()
class ARanchWalker : public ACharacter
{
    GENERATED_BODY()

public:
    ARanchWalker();
    bool Visiting = false;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;

private:
    void EnterLoader();
    void MoveForward(float Value);
    void Strafe(float Value);
};

UCLASS()
class ARanchGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ARanchGameMode();
    virtual void StartPlay() override;
};
