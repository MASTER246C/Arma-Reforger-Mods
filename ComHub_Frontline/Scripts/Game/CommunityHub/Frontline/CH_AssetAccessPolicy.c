enum CH_ETerritoryTier
{
	STARTING = 0,
	EXPANDING = 1,
	ESTABLISHED = 2,
	DOMINANT = 3
}

enum CH_EAssetCategory
{
	INFANTRY_KIT = 0,
	FACTION_LAUNCHER = 1,
	SUPPLY_TRUCK = 2,
	LIGHT_TRANSPORT = 3,
	TECHNICAL = 4,
	APC = 5,
	TANK = 6,
	HELICOPTER = 7,
	ARTILLERY = 8,
	FORTIFICATION = 9,
	MINE_OR_IED = 10
}

enum CH_EAssetCurrency
{
	NONE = 0,
	SUPPLY = 1,
	OIL = 2
}

class CH_AssetAccessRequest
{
	CH_EFaction m_eFaction;
	CH_EAssetCategory m_eCategory;
	string m_sRequestBaseId;
	// Kept on the request for adapter compatibility. The server always applies
	// CH_AssetCostPolicy's fixed cost instead of trusting a client-sent price.
	int m_iSupplyCost;
	int m_iOilCost;
	string m_sRequestId;
}

class CH_AssetAccessResult
{
	bool m_bAllowed;
	string m_sReason;
	CH_ETerritoryTier m_eTerritoryTier;
	CH_EStrategicSiteType m_eRequiredSite = CH_EStrategicSiteType.NONE;
	CH_EAssetCurrency m_eCurrency = CH_EAssetCurrency.NONE;
	int m_iCost;
}

class CH_AssetCostPolicy
{
	static CH_EAssetCurrency GetCurrency(CH_EAssetCategory category)
	{
		switch (category)
		{
			case CH_EAssetCategory.INFANTRY_KIT:
			case CH_EAssetCategory.FACTION_LAUNCHER:
			case CH_EAssetCategory.SUPPLY_TRUCK:
			case CH_EAssetCategory.LIGHT_TRANSPORT:
			case CH_EAssetCategory.FORTIFICATION:
			case CH_EAssetCategory.MINE_OR_IED:
				return CH_EAssetCurrency.SUPPLY;

			case CH_EAssetCategory.TECHNICAL:
			case CH_EAssetCategory.APC:
			case CH_EAssetCategory.TANK:
			case CH_EAssetCategory.HELICOPTER:
			case CH_EAssetCategory.ARTILLERY:
				return CH_EAssetCurrency.OIL;
		}

		return CH_EAssetCurrency.NONE;
	}

	static int GetCost(CH_EAssetCategory category)
	{
		switch (category)
		{
			case CH_EAssetCategory.INFANTRY_KIT: return 25;
			case CH_EAssetCategory.FACTION_LAUNCHER: return 75;
			case CH_EAssetCategory.SUPPLY_TRUCK: return 125;
			case CH_EAssetCategory.LIGHT_TRANSPORT: return 75;
			case CH_EAssetCategory.TECHNICAL: return 5;
			case CH_EAssetCategory.APC: return 10;
			case CH_EAssetCategory.TANK: return 16;
			case CH_EAssetCategory.HELICOPTER: return 12;
			case CH_EAssetCategory.ARTILLERY: return 14;
			case CH_EAssetCategory.FORTIFICATION: return 50;
			case CH_EAssetCategory.MINE_OR_IED: return 25;
		}

		return -1;
	}
}

class CH_AssetAccessPolicy
{
	static CH_ETerritoryTier GetTerritoryTier(notnull CH_FrontlineRegistry registry, CH_EFaction faction)
	{
		int capturedForwardBases = Math.Max(registry.CountOwnedBy(faction) - 1, 0);
		if (capturedForwardBases >= 4) return CH_ETerritoryTier.DOMINANT;
		if (capturedForwardBases >= 2) return CH_ETerritoryTier.ESTABLISHED;
		if (capturedForwardBases >= 1) return CH_ETerritoryTier.EXPANDING;
		return CH_ETerritoryTier.STARTING;
	}

	static CH_AssetAccessResult EvaluateConventional(notnull CH_FrontlineRegistry registry, notnull CH_AssetAccessRequest request)
	{
		CH_AssetAccessResult result = new CH_AssetAccessResult();
		result.m_eTerritoryTier = GetTerritoryTier(registry, request.m_eFaction);
		result.m_eCurrency = CH_AssetCostPolicy.GetCurrency(request.m_eCategory);
		result.m_iCost = CH_AssetCostPolicy.GetCost(request.m_eCategory);
		if (result.m_eCurrency == CH_EAssetCurrency.NONE || result.m_iCost < 0)
		{
			result.m_sReason = "unsupported_category";
			return result;
		}

		CH_StrategicBaseState requestBase = registry.Get(request.m_sRequestBaseId);
		if (!requestBase || requestBase.m_eOwner != request.m_eFaction)
		{
			result.m_sReason = "request_base_not_owned";
			return result;
		}

		if (!registry.IsConnectedToHome(request.m_sRequestBaseId, request.m_eFaction))
		{
			result.m_sReason = "request_base_not_connected_to_home";
			return result;
		}

		switch (request.m_eCategory)
		{
			case CH_EAssetCategory.INFANTRY_KIT:
			case CH_EAssetCategory.FACTION_LAUNCHER:
			case CH_EAssetCategory.SUPPLY_TRUCK:
			case CH_EAssetCategory.LIGHT_TRANSPORT:
				result.m_bAllowed = true;
				result.m_sReason = "starter_capability";
				return result;

			case CH_EAssetCategory.TECHNICAL:
			case CH_EAssetCategory.FORTIFICATION:
			case CH_EAssetCategory.MINE_OR_IED:
				if (result.m_eTerritoryTier >= CH_ETerritoryTier.EXPANDING)
				{
					result.m_bAllowed = true;
					result.m_sReason = "first_land_capture_complete";
				}
				else
					result.m_sReason = "requires_one_captured_base";
				return result;

			case CH_EAssetCategory.APC:
				result.m_eRequiredSite = CH_EStrategicSiteType.FACTORY;
				if (result.m_eTerritoryTier < CH_ETerritoryTier.ESTABLISHED)
					result.m_sReason = "requires_established_territory";
				else if (!registry.HasOwnedSite(request.m_eFaction, CH_EStrategicSiteType.FACTORY) && !registry.HasOwnedSite(request.m_eFaction, CH_EStrategicSiteType.ARMOR_YARD))
					result.m_sReason = "requires_factory_or_armor_yard";
				else
				{
					result.m_bAllowed = true;
					result.m_sReason = "territory_and_industry_unlocked";
				}
				return result;

			case CH_EAssetCategory.TANK:
				result.m_eRequiredSite = CH_EStrategicSiteType.ARMOR_YARD;
				if (result.m_eTerritoryTier < CH_ETerritoryTier.ESTABLISHED)
					result.m_sReason = "requires_established_territory";
				else if (!registry.HasOwnedSite(request.m_eFaction, CH_EStrategicSiteType.ARMOR_YARD))
					result.m_sReason = "requires_armor_yard";
				else
				{
					result.m_bAllowed = true;
					result.m_sReason = "territory_and_armor_yard_unlocked";
				}
				return result;

			case CH_EAssetCategory.HELICOPTER:
				result.m_eRequiredSite = CH_EStrategicSiteType.AIRFIELD;
				if (result.m_eTerritoryTier < CH_ETerritoryTier.ESTABLISHED)
					result.m_sReason = "requires_established_territory";
				else if (!registry.HasOwnedSite(request.m_eFaction, CH_EStrategicSiteType.AIRFIELD))
					result.m_sReason = "requires_airfield";
				else
				{
					result.m_bAllowed = true;
					result.m_sReason = "territory_and_airfield_unlocked";
				}
				return result;

			case CH_EAssetCategory.ARTILLERY:
				result.m_eRequiredSite = CH_EStrategicSiteType.FACTORY;
				if (result.m_eTerritoryTier < CH_ETerritoryTier.DOMINANT)
					result.m_sReason = "requires_dominant_territory";
				else if (!registry.HasOwnedSite(request.m_eFaction, CH_EStrategicSiteType.FACTORY))
					result.m_sReason = "requires_factory";
				else
				{
					result.m_bAllowed = true;
					result.m_sReason = "dominant_territory_and_factory_unlocked";
				}
				return result;
		}

		result.m_sReason = "unsupported_category";
		return result;
	}
}
