#include "MatchStatsData.h"

int32 FMatchStatsData::GetTotalKills() const
{
	auto total = 0;
	for (const auto& player : Players)
		total += player.NumKills;
	return total;
}

float FMatchStatsData::GetTotalDamage() const
{
	auto total = 0.0f;
	for (const auto& player : Players)
		total += player.DamageDealt;
	return total;
}
