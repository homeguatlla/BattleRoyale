#include "SquadMemberData.h"

float FSquadMemberData::GetHealthFraction() const
{
	if (MaxHealth <= 0.0f)
		return 0.0f;
	return FMath::Clamp(Health / MaxHealth, 0.0f, 1.0f);
}
