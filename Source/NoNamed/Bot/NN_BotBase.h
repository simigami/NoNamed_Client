#pragma once

#include "CoreMinimal.h"
#include "NoNamed/Character/NN_CharacterBase.h"
#include "NN_BotBase.generated.h"

/**
 * Base world representation for bots.
 */
UCLASS()
class NONAMED_API ANN_BotBase : public ANN_CharacterBase
{
	GENERATED_BODY()

public:
	ANN_BotBase();
};
