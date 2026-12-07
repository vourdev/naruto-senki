#pragma once
#include "Enums/Enums.hpp"
#include <string>

namespace KugutsuEnum
{
	// Kankuro
	mk_const(Karasu);
	mk_const(Sanshouuo);
	mk_const(Saso);

	mk_const(Parents);
	mk_const(EidaDaemon);

	inline bool isGuardianCompanion(const std::string &name)
	{
		return name == Parents || name == EidaDaemon;
	}
} // namespace Kugutsu
