enum CH_EFiaCampaignPhase
{
	EARLY_HEAVY_RESERVE = 0,
	INSURGENT_DEFENSE = 1,
	RECOVERY = 2,
	DEFEATED = 3
}

enum CH_EFiaCellState
{
	ABSTRACT = 0,
	PHYSICAL = 1,
	ENGAGED = 2,
	RECOVERING = 3,
	ELIMINATED = 4
}

enum CH_EFiaOperationType
{
	DEFEND_BASE = 0,
	QRF = 1,
	AMBUSH = 2,
	MINE_OR_IED = 3,
	RECOVER_BASE = 4
}

class CH_FiaCampaignState
{
	CH_EFiaCampaignPhase m_ePhase = CH_EFiaCampaignPhase.EARLY_HEAVY_RESERVE;
	bool m_bHeavyReplacementCutoff;
	int m_iTankReserve = 2;
	int m_iHelicopterReserve = 2;
	int m_iOwnedBases;
	int m_iCamps;
	int m_iCaches;
	int m_iLivingCells;
	int m_iPhysicalCells;
	int m_iActiveQrfs;
	float m_fLastTerritoryLossAtSeconds = -1;
	float m_fLastRecoveryAttemptAtSeconds = -1;
}

class CH_FiaCellRecord
{
	string m_sCellId;
	string m_sAnchorBaseId;
	CH_EFaction m_eFront = CH_EFaction.NONE;
	CH_EFiaCellState m_eState = CH_EFiaCellState.ABSTRACT;
	CH_EFiaOperationType m_eOperation = CH_EFiaOperationType.DEFEND_BASE;
	int m_iStrength;
	float m_fLastStateChangeAtSeconds;
}

class CH_FiaSiteRecord
{
	string m_sSiteId;
	string m_sAnchorBaseId;
	bool m_bAlive = true;
	float m_fStoredSupply;
}

class CH_FiaForcePackage
{
	int m_iRiflemen;
	int m_iMachineGunners;
	int m_iLaunchers;
	int m_iEngineers;
	int m_iTechnicals;
	int m_iHeavyVehicles;
	int m_iHelicopters;
}

class CH_FiaOperationRequest
{
	string m_sOperationId;
	CH_EFiaOperationType m_eType;
	string m_sTargetBaseId;
	int m_iNearbyConventionalPlayers;
	float m_fRequestedAtSeconds;
}

// FIA's asymmetric economy is supply-funded. Mines and IEDs are intentionally
// its cheapest combat tool so the small player/AI faction remains a nuisance
// after its finite early heavy reserve has been lost.
class CH_FiaAssetCostPolicy
{
	static int GetSupplyCost(CH_EAssetCategory category)
	{
		switch (category)
		{
			case CH_EAssetCategory.MINE_OR_IED: return 10;
			case CH_EAssetCategory.INFANTRY_KIT: return 20;
			case CH_EAssetCategory.FORTIFICATION: return 35;
			case CH_EAssetCategory.FACTION_LAUNCHER: return 50;
			case CH_EAssetCategory.LIGHT_TRANSPORT: return 60;
			case CH_EAssetCategory.TECHNICAL: return 100;
			case CH_EAssetCategory.TANK: return 500;
			case CH_EAssetCategory.HELICOPTER: return 500;
		}

		return -1;
	}
}

// Workbench/scenario adapters own actual prefab spawning and despawning. The
// campaign director owns only budgets and authorization so it remains testable.
class CH_IFiaPhysicalizationAdapter
{
	bool MaterializeCell(notnull CH_FiaCellRecord cell, notnull CH_FiaForcePackage forcePackage)
	{
		return false;
	}

	bool AbstractCell(notnull CH_FiaCellRecord cell)
	{
		return false;
	}

	bool BeginOperation(notnull CH_FiaCellRecord cell, notnull CH_FiaOperationRequest request, notnull CH_FiaForcePackage forcePackage)
	{
		return false;
	}
}
