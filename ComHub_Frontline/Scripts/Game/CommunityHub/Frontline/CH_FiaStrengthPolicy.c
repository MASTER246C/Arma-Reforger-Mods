class CH_FiaStrengthPolicy
{
	// FIA fields fewer bodies than a conventional force, but never degrades into
	// harmless riflemen while it still owns supply-producing territory.
	static CH_FiaForcePackage BuildDefensePackage(int nearbyConventionalPlayers, bool strategicSite, bool supplyAvailable, bool earlyHeavyAuthorized)
	{
		CH_FiaForcePackage result = new CH_FiaForcePackage();
		int pressure = Math.ClampInt(nearbyConventionalPlayers, 0, 8);
		result.m_iRiflemen = 5 + pressure;
		result.m_iMachineGunners = 1 + pressure / 3;
		result.m_iEngineers = 1;

		if (supplyAvailable)
		{
			result.m_iLaunchers = Math.Max(1, pressure / 3);
			result.m_iTechnicals = 1 + pressure / 5;
		}

		if (strategicSite)
		{
			result.m_iRiflemen += 2;
			result.m_iMachineGunners++;
		}

		if (earlyHeavyAuthorized)
			result.m_iHeavyVehicles = 1;

		return result;
	}

	static CH_FiaForcePackage BuildQrfPackage(int nearbyConventionalPlayers, bool supplyAvailable)
	{
		CH_FiaForcePackage result = new CH_FiaForcePackage();
		int pressure = Math.ClampInt(nearbyConventionalPlayers, 0, 8);
		result.m_iRiflemen = 4 + pressure;
		result.m_iMachineGunners = 1 + pressure / 4;
		result.m_iEngineers = 1;
		if (supplyAvailable)
		{
			result.m_iLaunchers = 1;
			result.m_iTechnicals = 1;
		}
		return result;
	}
}

class CH_FiaLoadPolicy
{
	static int GetMaximumPhysicalCells(CH_PerformanceSnapshot snapshot)
	{
		if (!snapshot)
			return 4;

		float governingFps = snapshot.m_fCurrentFps;
		if (snapshot.m_fFifteenMinuteLow > 0)
			governingFps = Math.Min(governingFps, snapshot.m_fFifteenMinuteLow);

		if (governingFps < 20) return 1;
		if (governingFps < 30) return 2;
		if (governingFps < 40) return 3;
		return 5;
	}

	static bool IsCritical(CH_PerformanceSnapshot snapshot)
	{
		if (!snapshot)
			return false;
		float governingFps = snapshot.m_fCurrentFps;
		if (snapshot.m_fFifteenMinuteLow > 0)
			governingFps = Math.Min(governingFps, snapshot.m_fFifteenMinuteLow);
		return governingFps > 0 && governingFps < 15;
	}
}
