#include "EvergreenGameMode.h"
#include "EvergreenPlayerCharacter.h"

AEvergreenGameMode::AEvergreenGameMode()
{
	DefaultPawnClass = AEvergreenPlayerCharacter::StaticClass();
}
