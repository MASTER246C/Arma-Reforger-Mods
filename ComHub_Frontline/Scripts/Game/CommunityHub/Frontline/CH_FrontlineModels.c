enum CH_EBaseRole
{
	FORWARD = 0,
	BLUFOR_HOME_HQ = 1,
	REDFOR_HOME_HQ = 2
}

enum CH_EStrategicSiteType
{
	NONE = 0,
	HEADQUARTERS = 1,
	SUPPLY_DEPOT = 2,
	FACTORY = 3,
	ARMORY = 4,
	ARMOR_YARD = 5,
	AIRFIELD = 6,
	RADIO_TOWER = 7,
	PORT = 8
}

class CH_StrategicBaseDefinition
{
	string m_sBaseId;
	string m_sDisplayName;
	CH_EBaseRole m_eRole;
	CH_EFaction m_eInitialOwner;
	CH_EStrategicSiteType m_eStrategicSiteType = CH_EStrategicSiteType.NONE;
	ref array<string> m_aNeighbourIds = {};
	float m_fSupplyCapacity = 1500;
	float m_fInitialSupply = 1000;
	float m_fSupplyPerMinute = 25;
	float m_fOilCapacity = 100;
	float m_fInitialOilBarrels;
	float m_fOilBarrelsPerMinute = 1;
	bool m_bProducesOil;
	bool m_bAllowsConstruction = true;
	bool m_bAllowsRadioRelay;
	float m_fRadioCoverageRadius = CH_RadioRelayPolicy.COVERAGE_RADIUS_METERS;
	float m_fCaptureRadius = 75;
	float m_fStabilizationSeconds = 90;
	string m_sWorldBaseName;
	vector m_vWorldPosition;
	bool m_bHasWorldBinding;

	void CH_StrategicBaseDefinition(string baseId = "", string displayName = "", CH_EBaseRole role = CH_EBaseRole.FORWARD, CH_EFaction initialOwner = CH_EFaction.FIA)
	{
		m_sBaseId = baseId;
		m_sDisplayName = displayName;
		m_eRole = role;
		m_eInitialOwner = initialOwner;
	}

	void AddNeighbour(string baseId)
	{
		if (!baseId.IsEmpty() && !m_aNeighbourIds.Contains(baseId))
			m_aNeighbourIds.Insert(baseId);
	}

	bool IsHomeHq()
	{
		return m_eRole == CH_EBaseRole.BLUFOR_HOME_HQ || m_eRole == CH_EBaseRole.REDFOR_HOME_HQ;
	}

	CH_EFaction GetHomeFaction()
	{
		if (m_eRole == CH_EBaseRole.BLUFOR_HOME_HQ)
			return CH_EFaction.BLUFOR;
		if (m_eRole == CH_EBaseRole.REDFOR_HOME_HQ)
			return CH_EFaction.REDFOR;
		return CH_EFaction.NONE;
	}
}

class CH_StrategicBaseState
{
	ref CH_StrategicBaseDefinition m_pDefinition;
	CH_EFaction m_eOwner;
	float m_fSupply;
	float m_fOilBarrels;
	bool m_bHasArsenal;
	bool m_bHasHelipad;
	bool m_bHasRepairWorkshop;
	bool m_bHasOilStorage;
	bool m_bHasRadioRelay;
	bool m_bRadioRelayOnline;
	int m_iRadioRelayNextUpkeepMinute = -1;
	int m_iOwnershipRevision;
	float m_fLastContestedAtSeconds = -1;
	float m_fStabilizedAtSeconds = -1;

	void CH_StrategicBaseState(notnull CH_StrategicBaseDefinition definition)
	{
		m_pDefinition = definition;
		m_eOwner = definition.m_eInitialOwner;
		m_fSupply = Math.Clamp(definition.m_fInitialSupply, 0, definition.m_fSupplyCapacity);
		m_fOilBarrels = Math.Clamp(definition.m_fInitialOilBarrels, 0, definition.m_fOilCapacity);
	}

	bool HasFacility(CH_EFacilityType facilityType)
	{
		switch (facilityType)
		{
			case CH_EFacilityType.ARSENAL: return m_bHasArsenal;
			case CH_EFacilityType.HELIPAD: return m_bHasHelipad;
			case CH_EFacilityType.REPAIR_WORKSHOP: return m_bHasRepairWorkshop;
			case CH_EFacilityType.OIL_STORAGE: return m_bHasOilStorage;
			case CH_EFacilityType.RADIO_RELAY: return m_bHasRadioRelay;
		}

		return false;
	}

	void SetFacilityBuilt(CH_EFacilityType facilityType)
	{
		switch (facilityType)
		{
			case CH_EFacilityType.ARSENAL: m_bHasArsenal = true; break;
			case CH_EFacilityType.HELIPAD: m_bHasHelipad = true; break;
			case CH_EFacilityType.REPAIR_WORKSHOP: m_bHasRepairWorkshop = true; break;
			case CH_EFacilityType.OIL_STORAGE: m_bHasOilStorage = true; break;
			case CH_EFacilityType.RADIO_RELAY: m_bHasRadioRelay = true; break;
		}
	}

	void SetRadioRelayOnline(bool online, int nextUpkeepMinute = -1)
	{
		m_bRadioRelayOnline = online;
		m_iRadioRelayNextUpkeepMinute = nextUpkeepMinute;
	}

	bool CanGenerateSupply()
	{
		if (m_eOwner == CH_EFaction.FIA)
			return true;

		CH_EFaction homeFaction = m_pDefinition.GetHomeFaction();
		return homeFaction != CH_EFaction.NONE && m_eOwner == homeFaction;
	}

	bool IsStabilized(float nowSeconds)
	{
		return m_fStabilizedAtSeconds < 0 || nowSeconds >= m_fStabilizedAtSeconds;
	}
}

class CH_CapturePresence
{
	int m_iBlufor;
	int m_iRedfor;
	int m_iFia;
}

enum CH_ECaptureHudState
{
	IDLE = 0,
	CONTESTED = 1,
	BLUFOR_PROGRESS = 2,
	REDFOR_PROGRESS = 3,
	LOCKED = 4
}

class CH_CaptureProgressState
{
	string m_sBaseId;
	CH_EFaction m_eCapturingFaction = CH_EFaction.NONE;
	float m_fProgress01;
	bool m_bContested;

	void CH_CaptureProgressState(string baseId = "")
	{
		m_sBaseId = baseId;
	}

	void Reset()
	{
		m_eCapturingFaction = CH_EFaction.NONE;
		m_fProgress01 = 0;
		m_bContested = false;
	}
}
