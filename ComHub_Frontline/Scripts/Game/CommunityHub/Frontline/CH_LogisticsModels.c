enum CH_EFacilityType
{
	ARSENAL = 0,
	HELIPAD = 1,
	REPAIR_WORKSHOP = 2,
	OIL_STORAGE = 3,
	RADIO_RELAY = 4
}

enum CH_EOilTransactionReason
{
	UNKNOWN = 0,
	PRODUCTION = 1,
	BARREL_DEPOSIT = 2,
	VEHICLE_REQUEST = 3,
	ADMIN_CORRECTION = 4,
	HOME_DELIVERY = 5,
	RADIO_RELAY_UPKEEP = 6,
	BARREL_PICKUP = 7,
	VEHICLE_LOAD = 8,
	VEHICLE_UNLOAD = 9,
	PLAYER_SALE = 10
}

class CH_FacilityPolicy
{
	static int GetSupplyCost(CH_EFacilityType facilityType)
	{
		switch (facilityType)
		{
			case CH_EFacilityType.ARSENAL: return 200;
			case CH_EFacilityType.HELIPAD: return 200;
			case CH_EFacilityType.REPAIR_WORKSHOP: return 250;
			case CH_EFacilityType.OIL_STORAGE: return 150;
			case CH_EFacilityType.RADIO_RELAY: return 300;
		}

		return -1;
	}

	static vector GetPlacementOffset(CH_EFacilityType facilityType)
	{
		switch (facilityType)
		{
			case CH_EFacilityType.ARSENAL: return "8 0 8";
			case CH_EFacilityType.HELIPAD: return "35 0 0";
			case CH_EFacilityType.REPAIR_WORKSHOP: return "12 0 -18";
			case CH_EFacilityType.OIL_STORAGE: return "-12 0 -15";
			case CH_EFacilityType.RADIO_RELAY: return "20 0 22";
		}

		return "0 0 0";
	}
}

class CH_RadioRelayPolicy
{
	static const int MAX_RELAY_SITES = 7;
	static const float COVERAGE_RADIUS_METERS = 7500;
	static const float HOURLY_OIL_COST = 1;
	static const int UPKEEP_INTERVAL_MINUTES = 60;
}

class CH_BaseEconomyStatus
{
	string m_sBaseName;
	float m_fSupply;
	float m_fSupplyCapacity;
	float m_fOil;
	float m_fOilCapacity;
	bool m_bRelaySite;
	bool m_bRelayBuilt;
	bool m_bRelayOnline;
	int m_iRelayMinutesUntilUpkeep = -1;
}

class CH_OilTransaction
{
	string m_sTransactionId;
	string m_sBaseId;
	float m_fDeltaBarrels;
	CH_EOilTransactionReason m_eReason;
	string m_sActorIdentityId;
}

class CH_OilTransactionLedger
{
	protected ref set<string> m_sProcessedIds = new set<string>();

	bool Apply(notnull CH_FrontlineRegistry registry, notnull CH_OilTransaction transaction)
	{
		if (transaction.m_sTransactionId.IsEmpty() || m_sProcessedIds.Contains(transaction.m_sTransactionId))
			return false;

		CH_StrategicBaseState state = registry.Get(transaction.m_sBaseId);
		if (!state)
			return false;

		float newBalance = state.m_fOilBarrels + transaction.m_fDeltaBarrels;
		if (newBalance < 0 || newBalance > state.m_pDefinition.m_fOilCapacity)
			return false;

		state.m_fOilBarrels = newBalance;
		m_sProcessedIds.Insert(transaction.m_sTransactionId);
		CH_StructuredLog.Info("oil", "transaction_applied", string.Format(
			"transaction_id=%1 base_id=%2 delta=%3 reason=%4 actor=%5 balance=%6",
			transaction.m_sTransactionId, transaction.m_sBaseId, transaction.m_fDeltaBarrels,
			typename.EnumToString(CH_EOilTransactionReason, transaction.m_eReason), transaction.m_sActorIdentityId, state.m_fOilBarrels));
		return true;
	}
}

class CH_VehicleCapPolicy
{
	static int GetHelicopterCap(CH_EFaction faction)
	{
		if (faction == CH_EFaction.BLUFOR || faction == CH_EFaction.REDFOR)
			return 3;
		if (faction == CH_EFaction.FIA)
			return 2;
		return 0;
	}

	static int GetArmorCap(CH_EFaction faction)
	{
		if (faction == CH_EFaction.BLUFOR || faction == CH_EFaction.REDFOR)
			return 2;
		if (faction == CH_EFaction.FIA)
			return 1;
		return 0;
	}
}

class CH_FacilityBuildResult
{
	bool m_bAllowed;
	string m_sReason;
	int m_iSupplyCost;
}

class CH_VehicleRequestResult
{
	bool m_bAllowed;
	string m_sReason;
	string m_sBaseId;
	string m_sVehicleId;
	CH_EAssetCategory m_eCategory;
	CH_EFaction m_eFaction;
	CH_EAssetCurrency m_eCurrency = CH_EAssetCurrency.NONE;
	int m_iSupplyCost;
	int m_iOilCost;
	float m_fBaseSupply;
	float m_fBaseOil;
	int m_iActiveArmor;
	int m_iArmorCap;
	int m_iBlockedOilCharged;
	vector m_vSpawnPosition;
}

class CH_VehicleRequestPolicy
{
	static const float SPAWN_PAD_CLEAR_RADIUS = 6;

	static bool IsSupported(CH_EAssetCategory category)
	{
		return category == CH_EAssetCategory.LIGHT_TRANSPORT || category == CH_EAssetCategory.SUPPLY_TRUCK ||
			category == CH_EAssetCategory.APC || category == CH_EAssetCategory.TANK;
	}

	static vector GetPlacementOffset(CH_EAssetCategory category)
	{
		if (category == CH_EAssetCategory.LIGHT_TRANSPORT)
			return "-22 0 18";
		if (category == CH_EAssetCategory.SUPPLY_TRUCK)
			return "-30 0 30";
		if (category == CH_EAssetCategory.APC)
			return "-40 0 42";
		if (category == CH_EAssetCategory.TANK)
			return "-52 0 54";
		return "0 0 0";
	}
}

enum CH_EVehicleSupplyStorageMode
{
	CUSTOM_LEDGER = 0,
	NATIVE_RESOURCE_CONTAINER = 1
}

// Server-session cargo record for vehicles that do not ship with a native
// Reforger SUPPLIES container. The replicated vehicle ID is the identity, so
// reconnects and action retries cannot create a second balance for one vehicle.
class CH_VehicleSupplyCargoRecord
{
	string m_sVehicleId;
	float m_fSupply;
	float m_fCapacity;
	CH_EVehicleSupplyStorageMode m_eStorageMode = CH_EVehicleSupplyStorageMode.CUSTOM_LEDGER;
}

class CH_VehicleSupplyTransferResult
{
	bool m_bAllowed;
	string m_sReason;
	string m_sBaseId;
	string m_sVehicleId;
	CH_EVehicleSupplyStorageMode m_eStorageMode = CH_EVehicleSupplyStorageMode.CUSTOM_LEDGER;
	float m_fTransferred;
	float m_fVehicleSupply;
	float m_fVehicleCapacity;
	float m_fBaseSupply;
}

class CH_BaseEconomyObjectRecord
{
	string m_sObjectId;
	string m_sBaseId;
	string m_sObjectType;
	IEntity m_pEntity;
	bool m_bFollowsBaseOwnership;
}

class CH_VehicleSupplyCapacityPolicy
{
	static const float TRANSFER_BATCH = 100;
	static const float VEHICLE_SEARCH_RADIUS = 15;
	static const float LIGHT_VEHICLE_CAPACITY = 250;
	static const float UTILITY_VEHICLE_CAPACITY = 600;
	static const float SUPPLY_TRUCK_CAPACITY = 1000;
	static const float ARMORED_VEHICLE_CAPACITY = 150;
	static const float HELICOPTER_CAPACITY = 150;
	static const float AIRPLANE_CAPACITY = 100;

	static float GetFallbackCapacity(notnull BaseVehicle vehicle)
	{
		if (vehicle.FindComponent(HelicopterControllerComponent))
			return HELICOPTER_CAPACITY;
		if (vehicle.FindComponent(AirplaneControllerComponent))
			return AIRPLANE_CAPACITY;
		if (vehicle.FindComponent(TrackedControllerComponent))
			return ARMORED_VEHICLE_CAPACITY;

		EntityPrefabData prefabData = vehicle.GetPrefabData();
		if (!prefabData)
			return LIGHT_VEHICLE_CAPACITY;

		string prefabName = prefabData.GetPrefabName();
		prefabName.ToLower();
		if (prefabName.Contains("supply") || prefabName.Contains("logistic"))
			return SUPPLY_TRUCK_CAPACITY;
		if (prefabName.Contains("truck") || prefabName.Contains("ural") || prefabName.Contains("kamaz") || prefabName.Contains("m923") || prefabName.Contains("van"))
			return UTILITY_VEHICLE_CAPACITY;
		return LIGHT_VEHICLE_CAPACITY;
	}
}

// Oil is intentionally separate from Reforger's native SUPPLIES resource.
// Each supported logistics truck owns one server-session record, while the
// attached entities provide an immediately readable cargo state to players.
class CH_VehicleOilCargoRecord
{
	string m_sVehicleId;
	BaseVehicle m_pVehicle;
	int m_iBarrels;
	// Home-delivery oil stays blocked from player sale even if it is moved through
	// another base. The remainder of m_iBarrels is sale-eligible transported oil.
	int m_iBlockedFromSaleBarrels;
	int m_iCapacity = 16;
	ref array<IEntity> m_aVisualBarrels = {};
}

class CH_VehicleOilTransferResult
{
	bool m_bAllowed;
	string m_sReason;
	string m_sBaseId;
	string m_sVehicleId;
	int m_iTransferred;
	int m_iVehicleBarrels;
	int m_iVehicleCapacity;
	float m_fBaseOil;
}

class CH_VehicleOilCargoPolicy
{
	static const int CAPACITY_BARRELS = 16;
	static const int TRANSFER_BATCH_BARRELS = 1;
	static const float VEHICLE_SEARCH_RADIUS = 15;
	static const int SALE_CURRENCY_PER_BARREL = 10;

	static bool IsSupportedSupplyTruck(notnull BaseVehicle vehicle)
	{
		EntityPrefabData prefabData = vehicle.GetPrefabData();
		if (!prefabData)
			return false;

		string prefabName = prefabData.GetPrefabName();
		prefabName.ToLower();
		return prefabName.Contains("m923a1_transport.et") || prefabName.Contains("ural4320_transport.et") || prefabName.Contains("ural4320_fia_transport.et");
	}

	// Four rows of four upright barrels. Keeping the placement policy isolated
	// makes faction-specific bed offsets easy to tune after the first visual test.
	static vector GetVisualOffset(notnull BaseVehicle vehicle, int barrelIndex)
	{
		int column = barrelIndex % 4;
		int row = barrelIndex / 4;
		vector offset = "0 0 0";
		offset[0] = -0.87 + (column * 0.58);
		offset[1] = 1.45;
		offset[2] = -0.2 - (row * 0.70);

		EntityPrefabData prefabData = vehicle.GetPrefabData();
		if (prefabData)
		{
			string prefabName = prefabData.GetPrefabName();
			prefabName.ToLower();
			if (prefabName.Contains("ural4320"))
				offset[1] = 1.55;
		}
		return offset;
	}
}

class CH_OilSaleResult
{
	bool m_bAllowed;
	string m_sReason;
	string m_sBaseId;
	string m_sVehicleId;
	int m_iBarrelsSold;
	int m_iCurrencyAwarded;
	int m_iPlayerCurrency;
	int m_iVehicleBarrels;
	int m_iVehicleBlockedBarrels;
}
