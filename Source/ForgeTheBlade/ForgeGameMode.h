#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ForgeGameMode.generated.h"
UCLASS()
class AForgeGameMode : public AGameModeBase {
 GENERATED_BODY()
 public: virtual void BeginPlay() override;
};
