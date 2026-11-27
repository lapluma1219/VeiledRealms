#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "VeiledRealmsGameMode.generated.h"
UCLASS()
class AVeiledRealmsGameMode : public AGameModeBase {
 GENERATED_BODY()
 public: virtual void BeginPlay() override;
};
