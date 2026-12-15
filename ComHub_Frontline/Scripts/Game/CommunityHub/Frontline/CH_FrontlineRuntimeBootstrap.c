// Server-authoritative runtime for the standalone Community Hub game mode.
// This file intentionally has no stock campaign-mode dependencies.
class CH_FrontlineRuntimeBootstrap
{
	protected static const float CAPTURE_DURATION_SECONDS = 333.0;
	protected static ref CH_FrontlineRuntimeBootstrap s_pInstance;
	protected SCR_BaseGameMode m_pGameMode;
	protected ref CH_FrontlineRegistry m_pRegistry;
	protected ref map<string, ref CH_CaptureProgressState> m_mCaptureProgress = new map<string, ref CH_CaptureProgressState>();
	protected ref map<string, ref SCR_MapMarkerBase> m_mObjectiveMarkers = new map<string, ref SCR_MapMarkerBase>();
	protected ref map<string, ref SCR_MapMarkerBase> m_mCurrentObjectiveMarkers = new map<string, ref SCR_MapMarkerBase>();
	protected ref map<string, string> m_mCurrentObjectiveBaseIds = new map<string, string>();
	protected ref CH_SupplyTransactionLedger m_pSupplyLedger = new CH_SupplyTransactionLedger();
	protected ref CH_OilTransactionLedger m_pOilLedger = new CH_OilTransactionLedger();
	protected ref map<int, int> m_mCarriedOilByPlayer = new map<int, int>();
	protected ref map<int, int> m_mBlockedCarriedOilByPlayer = new map<int, int>();
	protected ref map<string, int> m_mBlockedOilByBase = new map<string, int>();
	protected ref map<string, ref CH_VehicleSupplyCargoRecord> m_mVehicleSupplyCargo = new map<string, ref CH_VehicleSupplyCargoRecord>();
	protected ref map<string, ref CH_VehicleOilCargoRecord> m_mVehicleOilCargo = new map<string, ref CH_VehicleOilCargoRecord>();
	protected ref CH_ServerProfileService m_pProfileService;
	protected ref map<string, ref CH_BaseEconomyObjectRecord> m_mBaseEconomyObjects = new map<string, ref CH_BaseEconomyObjectRecord>();
	protected ref map<string, vector> m_mBaseSupplyStoragePositions = new map<string, vector>();
	protected BaseVehicle m_pNearestVehicle;
	protected vector m_vNearestVehicleQueryOrigin;
	protected float m_fNearestVehicleDistanceSq;
	protected CH_EFaction m_eArmorCountFaction;
	protected int m_iArmorCount;
	protected int m_iSupplyTransferSequence;
	protected int m_iOilTransferSequence;
	protected int m_iOilSaleSequence;
	protected int m_iVehicleRequestSequence;
	protected int m_iRadioRelayUpkeepSequence;
	protected ref CH_RollingFloatWindow m_pFiveMinuteWindow;
	protected ref CH_RollingFloatWindow m_pFifteenMinuteWindow;
	protected CH_EFaction m_eDominationCandidate = CH_EFaction.NONE;
	protected float m_fDominationStartedAt = -1;
	protected float m_fSessionFpsSum;
	protected float m_fPerformanceWarmupEndsAtSeconds;
	protected int m_iSessionSampleCount;
	protected int m_iEconomyMinutesElapsed;
	protected int m_iBoundSectors;
	protected bool m_bRunning;
	protected bool m_bGameOver;
	protected bool m_bObjectiveMarkersCreated;
	protected bool m_bObjectiveTasksCreated;
	protected bool m_bFiaDefendersSpawned;
	protected bool m_bConstructionTerminalsSpawned;
	protected static const ResourceName FIA_LIGHT_FIRETEAM = "{1BB20A4B3A53D0F5}Prefabs/Groups/INDFOR/Group_FIA_LightFireTeam.et";
	protected static const ResourceName FIA_FIRETEAM = "{5BEA04939D148B1D}Prefabs/Groups/INDFOR/Group_FIA_FireTeam.et";
	protected static const ResourceName FIA_RIFLE_SQUAD = "{CE41AF625D05D0F0}Prefabs/Groups/INDFOR/Group_FIA_RifleSquad.et";
	protected static const ResourceName FIA_AT_TEAM = "{2CC26054775FBA2C}Prefabs/Groups/INDFOR/Group_FIA_Team_AT.et";
	protected static const ResourceName FIA_MACHINE_GUN_TEAM = "{22F33D3EC8F281AB}Prefabs/Groups/INDFOR/Group_FIA_MachineGunTeam.et";
	protected static const ResourceName ARSENAL_US = "{BE99D77D1155B127}Prefabs/Props/Military/Arsenal/ArsenalBoxes/US/ArsenalBox_US.et";
	protected static const ResourceName ARSENAL_USSR = "{EDE6EC8B05227E3E}Prefabs/Props/Military/Arsenal/ArsenalBoxes/USSR/ArsenalBox_USSR.et";
	protected static const ResourceName ARSENAL_FIA = "{39568880CC1F9CED}Prefabs/Props/Military/Arsenal/ArsenalBoxes/FIA/ArsenalBox_FIA.et";
	protected static const ResourceName HELIPAD = "{303D1F2871E4E4C6}Prefabs/Compositions/Misc/SubCompositions/Storage/Slotted/Storage_Helipad_01.et";
	// Standalone wrappers keep the stock faction maintenance composition but add
	// Community Hub's proven server-authoritative vehicle request actions. The
	// stock maintenance catalog expects Conflict services and opens empty here.
	protected static const ResourceName WORKSHOP_US = "{C410000000000007}Prefabs/CommunityHub/Logistics/CH_VehicleWorkshop_US.et";
	protected static const ResourceName WORKSHOP_USSR = "{C410000000000008}Prefabs/CommunityHub/Logistics/CH_VehicleWorkshop_USSR.et";
	protected static const ResourceName WORKSHOP_FIA = "{C410000000000009}Prefabs/CommunityHub/Logistics/CH_VehicleWorkshop_FIA.et";
	protected static const ResourceName OIL_STORAGE = "{48D88E385C227340}Prefabs/Compositions/Misc/SubCompositions/Barrel_Filled_01.et";
	// Cargo uses a render-only ScriptModel (Type 2 = no physics). Do not use the
	// stock filled-barrel composition here: it includes physical child props.
	protected static const ResourceName VEHICLE_OIL_VISUAL = "{C41000000000000A}Prefabs/CommunityHub/Logistics/CH_OilCargoBarrelVisual.et";
	protected static const ResourceName RADIO_RELAY_US = "{7183F1A80BC18B7C}Prefabs/Props/Military/Compositions/US/RadioStation_US.et";
	protected static const ResourceName RADIO_RELAY_USSR = "{ABA12EC2F6D0F778}Prefabs/Props/Military/Compositions/USSR/RadioStation_USSR.et";
	protected static const ResourceName RADIO_RELAY_FIA = "{13CB32BC2782FCDB}Prefabs/Props/Military/Compositions/FIA/RadioStation_FIA.et";
	protected static const ResourceName FRONTLINE_TASK = "{1D0F815858EE24AD}Prefabs/Tasks/BaseTask.et";
	protected static const ResourceName REQUEST_TERMINAL_US = "{C410000000000004}Prefabs/CommunityHub/Logistics/CH_RequestTerminal.et";
	protected static const ResourceName REQUEST_TERMINAL_USSR = "{C410000000000005}Prefabs/CommunityHub/Logistics/CH_RequestTerminal_USSR.et";
	protected static const ResourceName REQUEST_TERMINAL_FIA = "{C410000000000006}Prefabs/CommunityHub/Logistics/CH_RequestTerminal_FIA.et";
	// Current Reforger 1.8 stock supply-storage compositions. These contain the
	// native provider/storage setup that the rear-of-truck transfer action finds.
	// The portable-container item prefab exposed a script-readable balance but
	// did not act as a vanilla base depot. Using these assets does not add a
	// Conflict game-mode dependency to the standalone runtime.
	protected static const ResourceName SUPPLY_STORAGE_US = "{22D2EFA80AC9DBD1}Prefabs/Compositions/Slotted/SlotFlatSmall/SupplyCache_S_US_01.et";
	protected static const ResourceName SUPPLY_STORAGE_USSR = "{D774D8C83D10DB68}Prefabs/Compositions/Slotted/SlotFlatSmall/SupplyCache_S_USSR_01.et";
	protected static const ResourceName SUPPLY_STORAGE_FIA = "{AB1A97B1BAE8C395}Prefabs/Compositions/Slotted/SlotFlatSmall/SupplyCache_S_FIA_01.et";
	protected static const ResourceName VEHICLE_US_LIGHT = "{47D94E1193A88497}Prefabs/Vehicles/Wheeled/M151A2/M151A2_transport.et";
	protected static const ResourceName VEHICLE_US_SUPPLY = "{F1FBD0972FA5FE09}Prefabs/Vehicles/Wheeled/M923A1/M923A1_transport.et";
	protected static const ResourceName VEHICLE_USSR_LIGHT = "{259EE7B78C51B624}Prefabs/Vehicles/Wheeled/UAZ469/UAZ469.et";
	protected static const ResourceName VEHICLE_USSR_SUPPLY = "{16C1F16C9B053801}Prefabs/Vehicles/Wheeled/Ural4320/Ural4320_transport.et";
	protected static const ResourceName VEHICLE_FIA_LIGHT = "{F7E9AA0C813EABDA}Prefabs/Vehicles/Wheeled/UAZ469/UAZ469_FIA.et";
	protected static const ResourceName VEHICLE_FIA_SUPPLY = "{16E32C3ABEAFC2C6}Prefabs/Vehicles/Wheeled/Ural4320/Ural4320_FIA_transport.et";
	// Stock Reforger APCs keep the first armored tier dependency-free.
	protected static const ResourceName VEHICLE_US_APC = "{0FBF8F010F81A4E5}Prefabs/Vehicles/Wheeled/LAV25/LAV25.et";
	protected static const ResourceName VEHICLE_USSR_APC = "{C012BB3488BEA0C2}Prefabs/Vehicles/Wheeled/BTR70/BTR70.et";
	protected static const ResourceName VEHICLE_FIA_APC = "{B47110AA1A806556}Prefabs/Vehicles/Wheeled/BTR70/BTR70_FIA.et";
	// Populated when the selected Workshop tank pair is mounted by the server.
	protected static const ResourceName VEHICLE_US_TANK = "";
	protected static const ResourceName VEHICLE_USSR_TANK = "";
	protected static const ResourceName VEHICLE_FIA_TANK = "";

	static void Start(notnull SCR_BaseGameMode gameMode)
	{
		if (s_pInstance)
			return;
		s_pInstance = new CH_FrontlineRuntimeBootstrap();
		s_pInstance.StartInternal(gameMode);
	}

	static void Stop()
	{
		if (!s_pInstance)
			return;
		s_pInstance.StopInternal();
		s_pInstance = null;
	}

	static CH_FrontlineRuntimeBootstrap GetInstance()
	{
		return s_pInstance;
	}

	CH_FrontlineRegistry GetRegistry()
	{
		return m_pRegistry;
	}

	bool IsRunning()
	{
		return m_bRunning;
	}

	void BindSector(string baseId, vector worldPosition, float captureRadius)
	{
		if (!Replication.IsServer() || !m_pRegistry)
			return;

		CH_StrategicBaseState state = m_pRegistry.Get(baseId);
		if (!state)
		{
			CH_StructuredLog.Error("frontline", "sector_binding_rejected", string.Format("base_id=%1 reason=unknown_base", baseId));
			return;
		}

		bool wasBound = state.m_pDefinition.m_bHasWorldBinding;
		state.m_pDefinition.m_vWorldPosition = worldPosition;
		state.m_pDefinition.m_fCaptureRadius = Math.Max(captureRadius, 10);
		state.m_pDefinition.m_bHasWorldBinding = true;
		if (!wasBound)
			m_iBoundSectors++;

		CH_StructuredLog.Info("frontline", "sector_bound", string.Format(
			"base_id=%1 radius=%2 bound=%3 expected=%4", baseId, state.m_pDefinition.m_fCaptureRadius, m_iBoundSectors, m_pRegistry.Count()));

		if (m_iBoundSectors == m_pRegistry.Count())
			CreateObjectiveMarkers();
	}

	// Uses the engine map-marker API rather than placing MapMarkerDotCircle
	// world entities.  The latter are capture-ring visuals and are unsuitable as
	// a player-facing objective map.
	protected void CreateObjectiveMarkers()
	{
		if (m_bObjectiveMarkersCreated || !m_pGameMode || !m_pRegistry)
			return;

		SCR_MapMarkerManagerComponent markerManager = SCR_MapMarkerManagerComponent.Cast(m_pGameMode.FindComponent(SCR_MapMarkerManagerComponent));
		if (!markerManager)
		{
			CH_StructuredLog.Error("frontline", "objective_markers_unavailable", "reason=map_marker_manager_missing");
			return;
		}

		array<ref CH_StrategicBaseState> states;
		m_pRegistry.GetAll(states);
		int markerCount;
		foreach (CH_StrategicBaseState state : states)
		{
			CH_StrategicBaseDefinition definition = state.m_pDefinition;
			if (!definition || !definition.m_bHasWorldBinding)
				continue;

			if (RefreshObjectiveMarker(definition.m_sBaseId, markerManager))
				markerCount++;
		}

		if (markerCount <= 0)
		{
			CH_StructuredLog.Error("frontline", "objective_markers_unavailable", "reason=no_bound_sector_positions");
			return;
		}

		m_bObjectiveMarkersCreated = true;
		CH_StructuredLog.Info("frontline", "objective_markers_ready", string.Format("count=%1 style=per_objective", markerCount));
		RefreshCurrentObjectiveMarkers();
		CreateObjectiveTasks();
		ValidateRadioCoverage();
		SpawnConstructionTerminals();
		SpawnInitialFiaDefenders();
	}

	protected void CreateObjectiveTasks()
	{
		if (m_bObjectiveTasksCreated || !Replication.IsServer())
			return;

		SCR_TaskSystem taskSystem = SCR_TaskSystem.GetInstance();
		if (!taskSystem)
		{
			CH_StructuredLog.Error("tasks", "objective_tasks_unavailable", "reason=task_system_missing");
			return;
		}

		array<ref CH_StrategicBaseState> states;
		m_pRegistry.GetAll(states);
		int taskCount;
		foreach (CH_StrategicBaseState state : states)
		{
			CH_StrategicBaseDefinition definition = state.m_pDefinition;
			if (!definition || !definition.m_bHasWorldBinding)
				continue;

			string taskId = "CH_FRONTLINE_" + definition.m_sBaseId;
			string description = "Capture this objective if enemy-held, or defend it if friendly-held. Hold the clear capture area for 333 seconds. US and USSR must follow connected territory from their home HQs; COE delays both armies. The live owner and relay state are shown on the map marker.";
			SCR_Task task = taskSystem.CreateTask(FRONTLINE_TASK, taskId, definition.m_sDisplayName, description, definition.m_vWorldPosition);
			if (!task)
			{
				CH_StructuredLog.Error("tasks", "objective_task_failed", string.Format("base_id=%1 task_id=%2", definition.m_sBaseId, taskId));
				continue;
			}

			taskSystem.SetTaskOwnership(task, SCR_ETaskOwnership.NONE);
			taskSystem.SetTaskVisibility(task, SCR_ETaskVisibility.EVERYONE);
			taskSystem.SetTaskUIVisibility(task, SCR_ETaskUIVisibility.ALL);
			taskCount++;
		}

		m_bObjectiveTasksCreated = taskCount == m_pRegistry.Count();
		if (m_bObjectiveTasksCreated)
			CH_StructuredLog.Info("tasks", "objective_tasks_ready", string.Format("count=%1 visibility=all_players ui=list_and_map", taskCount));
		else
			CH_StructuredLog.Error("tasks", "objective_tasks_incomplete", string.Format("created=%1 expected=%2", taskCount, m_pRegistry.Count()));
	}

	protected void ValidateRadioCoverage()
	{
		array<vector> relayPositions = {};
		array<ref CH_StrategicBaseState> states;
		m_pRegistry.GetAll(states);
		foreach (CH_StrategicBaseState state : states)
		{
			if (state.m_pDefinition && state.m_pDefinition.m_bAllowsRadioRelay && state.m_pDefinition.m_bHasWorldBinding)
				relayPositions.Insert(state.m_pDefinition.m_vWorldPosition);
		}

		if (relayPositions.Count() != CH_RadioRelayPolicy.MAX_RELAY_SITES)
		{
			CH_StructuredLog.Error("radio", "coverage_validation_failed", string.Format(
				"reason=relay_site_count configured=%1 expected=%2", relayPositions.Count(), CH_RadioRelayPolicy.MAX_RELAY_SITES));
			return;
		}

		int sampleCount;
		int coveredCount;
		float radiusSq = CH_RadioRelayPolicy.COVERAGE_RADIUS_METERS * CH_RadioRelayPolicy.COVERAGE_RADIUS_METERS;
		for (float x = 500; x <= 12750; x += 250)
		{
			for (float z = 500; z <= 12750; z += 250)
			{
				sampleCount++;
				vector samplePosition = Vector(x, 0, z);
				foreach (vector relayPosition : relayPositions)
				{
					if (vector.DistanceSq(samplePosition, relayPosition) <= radiusSq)
					{
						coveredCount++;
						break;
					}
				}
			}
		}

		float coveragePercent = coveredCount * 100.0 / sampleCount;
		if (coveragePercent < 99)
			CH_StructuredLog.Error("radio", "coverage_validation_failed", string.Format(
				"sites=%1 radius_m=%2 covered=%3 samples=%4 percent=%5 target=99", relayPositions.Count(), CH_RadioRelayPolicy.COVERAGE_RADIUS_METERS, coveredCount, sampleCount, coveragePercent));
		else
			CH_StructuredLog.Info("radio", "coverage_validated", string.Format(
				"sites=%1 radius_m=%2 covered=%3 samples=%4 percent=%5 target=99 area=operational_test_square", relayPositions.Count(), CH_RadioRelayPolicy.COVERAGE_RADIUS_METERS, coveredCount, sampleCount, coveragePercent));
	}

	protected void SpawnConstructionTerminals()
	{
		if (m_bConstructionTerminalsSpawned || !Replication.IsServer())
			return;

		m_bConstructionTerminalsSpawned = true;
		array<ref CH_StrategicBaseState> states;
		m_pRegistry.GetAll(states);
		int terminalCount;
		int storageCount;
		foreach (CH_StrategicBaseState state : states)
		{
			if (SpawnConstructionTerminal(state))
				terminalCount++;
			if (SpawnSupplyStorage(state))
				storageCount++;
			if (state.m_pDefinition.m_bProducesOil)
				SpawnOilProductionMarker(state);
		}

		CH_StructuredLog.Info("construction", "starter_logistics_spawned", string.Format(
			"terminals=%1 native_storage_yards=%2 expected_each=%3 all_sectors_enabled=true supply_authority=vanilla_storage",
			terminalCount, storageCount, m_pRegistry.Count()));
	}

	protected bool SpawnConstructionTerminal(notnull CH_StrategicBaseState state)
	{
		if (!state.m_pDefinition || !state.m_pDefinition.m_bHasWorldBinding)
			return false;

		ResourceName terminalPrefabName = REQUEST_TERMINAL_FIA;
		if (state.m_eOwner == CH_EFaction.BLUFOR)
			terminalPrefabName = REQUEST_TERMINAL_US;
		else if (state.m_eOwner == CH_EFaction.REDFOR)
			terminalPrefabName = REQUEST_TERMINAL_USSR;

		Resource terminalPrefab = Resource.Load(terminalPrefabName);
		if (!terminalPrefab)
		{
			CH_StructuredLog.Error("construction", "terminal_spawn_failed", string.Format("base_id=%1 reason=prefab_load_failed prefab=%2", state.m_pDefinition.m_sBaseId, terminalPrefabName));
			return false;
		}

		World world = GetGame().GetWorld();
		vector spawnPosition = state.m_pDefinition.m_vWorldPosition + GetTerminalOffset(state.m_pDefinition.m_sBaseId);
		spawnPosition[1] = world.GetSurfaceY(spawnPosition[0], spawnPosition[2]);
		EntitySpawnParams spawnParams = new EntitySpawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixIdentity4(spawnParams.Transform);
		spawnParams.Transform[3] = spawnPosition;
		IEntity terminalEntity = GetGame().SpawnEntityPrefab(terminalPrefab, world, spawnParams);
		if (!terminalEntity)
		{
			CH_StructuredLog.Error("construction", "terminal_spawn_failed", string.Format("base_id=%1 reason=spawn_failed prefab=%2 position=%3", state.m_pDefinition.m_sBaseId, terminalPrefabName, spawnPosition));
			return false;
		}

		CH_LogisticsTerminalComponent terminal = CH_LogisticsTerminalComponent.Cast(terminalEntity.FindComponent(CH_LogisticsTerminalComponent));
		if (!terminal)
		{
			CH_StructuredLog.Error("construction", "terminal_spawn_failed", string.Format("base_id=%1 reason=component_missing", state.m_pDefinition.m_sBaseId));
			return false;
		}

		terminal.Configure(state.m_pDefinition.m_sBaseId);
		RegisterBaseEconomyObject(terminalEntity, state.m_pDefinition.m_sBaseId, "request_terminal");
		return true;
	}

	protected bool SpawnSupplyStorage(notnull CH_StrategicBaseState state)
	{
		if (!state.m_pDefinition || !state.m_pDefinition.m_bHasWorldBinding)
			return false;

		ResourceName storagePrefabName = ResolveSupplyStoragePrefab(state.m_pDefinition.m_sBaseId, state.m_eOwner);
		Resource storagePrefab = Resource.Load(storagePrefabName);
		World world = GetGame().GetWorld();
		if (!storagePrefab || !world)
		{
			CH_StructuredLog.Error("construction", "supply_storage_spawn_failed", string.Format(
				"base_id=%1 reason=prefab_or_world_unavailable prefab=%2", state.m_pDefinition.m_sBaseId, storagePrefabName));
			return false;
		}

		vector spawnPosition = state.m_pDefinition.m_vWorldPosition + GetSupplyStorageOffset(state.m_pDefinition.m_sBaseId);
		spawnPosition[1] = world.GetSurfaceY(spawnPosition[0], spawnPosition[2]);
		EntitySpawnParams spawnParams = new EntitySpawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixIdentity4(spawnParams.Transform);
		spawnParams.Transform[3] = spawnPosition;
		IEntity storageEntity = GetGame().SpawnEntityPrefab(storagePrefab, world, spawnParams);
		if (!storageEntity)
		{
			CH_StructuredLog.Error("construction", "supply_storage_spawn_failed", string.Format(
				"base_id=%1 reason=spawn_failed prefab=%2 position=%3", state.m_pDefinition.m_sBaseId, storagePrefabName, spawnPosition));
			return false;
		}

		SCR_ResourceComponent resourceComponent = FindSupplyResourceComponent(storageEntity);
		if (!resourceComponent || !m_pSupplyLedger.RegisterNativeStorage(m_pRegistry, state.m_pDefinition.m_sBaseId, resourceComponent))
		{
			CH_StructuredLog.Error("construction", "supply_storage_spawn_failed", string.Format(
				"base_id=%1 reason=native_resource_container_unavailable prefab=%2", state.m_pDefinition.m_sBaseId, storagePrefabName));
			SCR_EntityHelper.DeleteEntityAndChildren(storageEntity);
			return false;
		}

		m_mBaseSupplyStoragePositions.Set(state.m_pDefinition.m_sBaseId, spawnPosition);
		RegisterBaseEconomyObject(storageEntity, state.m_pDefinition.m_sBaseId, "native_supply_storage");
		CH_StructuredLog.Info("construction", "supply_storage_spawned", string.Format(
			"base_id=%1 prefab=%2 position=%3 authority=vanilla_resource_container tent_storage=false", state.m_pDefinition.m_sBaseId, storagePrefabName, spawnPosition));
		return true;
	}

	protected ResourceName ResolveSupplyStoragePrefab(string baseId, CH_EFaction owner)
	{
		if (owner == CH_EFaction.BLUFOR)
			return SUPPLY_STORAGE_US;
		if (owner == CH_EFaction.REDFOR)
			return SUPPLY_STORAGE_USSR;
		return SUPPLY_STORAGE_FIA;
	}

	protected SCR_ResourceComponent FindSupplyResourceComponent(IEntity root)
	{
		if (!root)
			return null;

		for (IEntity entity = root; entity; entity = entity.GetSibling())
		{
			SCR_ResourceComponent resourceComponent = SCR_ResourceComponent.Cast(entity.FindComponent(SCR_ResourceComponent));
			if (resourceComponent && resourceComponent.GetContainer(EResourceType.SUPPLIES))
				return resourceComponent;

			SCR_ResourceComponent childComponent = FindSupplyResourceComponent(entity.GetChildren());
			if (childComponent)
				return childComponent;
		}

		return null;
	}

	protected vector GetSupplyStorageOffset(string baseId)
	{
		vector offset = GetTerminalOffset(baseId);
		offset[0] = offset[0] + 14;
		offset[2] = offset[2] + 4;
		return offset;
	}

	protected void SpawnOilProductionMarker(notnull CH_StrategicBaseState state)
	{
		Resource prefab = Resource.Load(OIL_STORAGE);
		World world = GetGame().GetWorld();
		if (!prefab || !world)
			return;

		vector spawnPosition = state.m_pDefinition.m_vWorldPosition + "15 0 -15";
		spawnPosition[1] = world.GetSurfaceY(spawnPosition[0], spawnPosition[2]);
		EntitySpawnParams spawnParams = new EntitySpawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixIdentity4(spawnParams.Transform);
		spawnParams.Transform[3] = spawnPosition;
		IEntity marker = GetGame().SpawnEntityPrefab(prefab, world, spawnParams);
		if (marker)
		{
			RegisterBaseEconomyObject(marker, state.m_pDefinition.m_sBaseId, "oil_production_marker");
			CH_StructuredLog.Info("oil", "production_marker_spawned", string.Format("base_id=%1 position=%2", state.m_pDefinition.m_sBaseId, spawnPosition));
		}
	}

	protected vector GetTerminalOffset(string baseId)
	{
		// Home and player-FIA terminals sit within the four-metre action radius
		// of their authored spawn point so a new player immediately sees how to
		// begin building instead of wandering away from the starting base.
		if (baseId == "BLUFOR_HQ") return "54 0 -40";
		if (baseId == "REDFOR_HQ") return "57 0 52";
		if (baseId == "FIA_BASE_04") return "53 0 -47";
		return "30 0 25";
	}

	protected void SpawnInitialFiaDefenders()
	{
		if (m_bFiaDefendersSpawned || !Replication.IsServer())
			return;

		m_bFiaDefendersSpawned = true;
		int groupCount;
		groupCount += SpawnFiaGroupAtBase("FIA_BASE_01", FIA_LIGHT_FIRETEAM, "12 0 10");
		groupCount += SpawnFiaGroupAtBase("FIA_US_ROUTE_02", FIA_LIGHT_FIRETEAM, "-10 0 12");
		groupCount += SpawnFiaGroupAtBase("FIA_RED_ROUTE_01", FIA_LIGHT_FIRETEAM, "12 0 -10");
		groupCount += SpawnFiaGroupAtBase("FIA_RED_ROUTE_02", FIA_LIGHT_FIRETEAM, "-12 0 -8");
		groupCount += SpawnFiaGroupAtBase("FIA_BASE_02", FIA_FIRETEAM, "-14 0 8");
		groupCount += SpawnFiaGroupAtBase("FIA_BASE_03", FIA_LIGHT_FIRETEAM, "10 0 -12");
		groupCount += SpawnFiaGroupAtBase("FIA_MAIN_ROUTE_01", FIA_LIGHT_FIRETEAM, "-10 0 10");
		groupCount += SpawnFiaGroupAtBase("FIA_BASE_04", FIA_RIFLE_SQUAD, "18 0 8");
		groupCount += SpawnFiaGroupAtBase("FIA_BASE_04", FIA_AT_TEAM, "-20 0 15");
		groupCount += SpawnFiaGroupAtBase("FIA_BASE_04", FIA_MACHINE_GUN_TEAM, "5 0 -22");
		groupCount += SpawnFiaGroupAtBase("FIA_EAST_01", FIA_LIGHT_FIRETEAM, "10 0 10");
		groupCount += SpawnFiaGroupAtBase("FIA_EAST_02", FIA_LIGHT_FIRETEAM, "-10 0 10");
		CH_StructuredLog.Info("fia", "initial_defenders_spawned", string.Format("groups=%1 planned_ai=50 airport_groups=3", groupCount));
	}

	protected int SpawnFiaGroupAtBase(string baseId, ResourceName prefabName, vector offset)
	{
		CH_StrategicBaseState state = m_pRegistry.Get(baseId);
		if (!state || !state.m_pDefinition || !state.m_pDefinition.m_bHasWorldBinding)
			return 0;

		World world = GetGame().GetWorld();
		if (!world)
			return 0;

		Resource prefab = Resource.Load(prefabName);
		if (!prefab)
		{
			CH_StructuredLog.Error("fia", "defender_spawn_failed", string.Format("base_id=%1 reason=prefab_load_failed prefab=%2", baseId, prefabName));
			return 0;
		}

		vector spawnPosition = state.m_pDefinition.m_vWorldPosition;
		spawnPosition[0] = spawnPosition[0] + offset[0];
		spawnPosition[2] = spawnPosition[2] + offset[2];
		spawnPosition[1] = world.GetSurfaceY(spawnPosition[0], spawnPosition[2]);

		EntitySpawnParams spawnParams = new EntitySpawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixIdentity4(spawnParams.Transform);
		spawnParams.Transform[3] = spawnPosition;
		IEntity group = GetGame().SpawnEntityPrefab(prefab, world, spawnParams);
		if (!group)
		{
			CH_StructuredLog.Error("fia", "defender_spawn_failed", string.Format("base_id=%1 reason=spawn_failed prefab=%2 position=%3", baseId, prefabName, spawnPosition));
			return 0;
		}

		CH_StructuredLog.Info("fia", "defender_group_spawned", string.Format("base_id=%1 prefab=%2 position=%3", baseId, prefabName, spawnPosition));
		return 1;
	}

	protected bool RefreshObjectiveMarker(string baseId, SCR_MapMarkerManagerComponent markerManager = null)
	{
		if (!m_pGameMode || !m_pRegistry)
			return false;

		if (!markerManager)
			markerManager = SCR_MapMarkerManagerComponent.Cast(m_pGameMode.FindComponent(SCR_MapMarkerManagerComponent));
		if (!markerManager)
			return false;

		CH_StrategicBaseState state = m_pRegistry.Get(baseId);
		if (!state || !state.m_pDefinition || !state.m_pDefinition.m_bHasWorldBinding)
			return false;

		SCR_MapMarkerBase oldMarker = m_mObjectiveMarkers.Get(baseId);
		if (oldMarker)
		{
			markerManager.RemoveStaticMarker(oldMarker);
			m_mObjectiveMarkers.Remove(baseId);
		}

		CH_StrategicBaseDefinition definition = state.m_pDefinition;
		bool usedIconFallback;
		int iconEntry = CH_MapMarkerUtilities.ResolvePlacedIcon(markerManager, SCR_EScenarioFrameworkMarkerCustom.OBJECTIVE_MARKER, usedIconFallback);
		if (iconEntry < 0)
		{
			CH_StructuredLog.Error("frontline", "objective_marker_failed", string.Format("base_id=%1 reason=no_valid_placed_icon", baseId));
			return false;
		}

		SCR_MapMarkerBase marker = new SCR_MapMarkerBase();
		marker.SetType(SCR_EMapMarkerType.PLACED_CUSTOM);
		marker.SetIconEntry(iconEntry);
		marker.SetColorEntry(GetOwnerMarkerColor(state.m_eOwner));
		marker.SetWorldPos(definition.m_vWorldPosition[0], definition.m_vWorldPosition[2]);
		float storedSupply;
		float supplyCapacity;
		TryGetBaseSupply(baseId, storedSupply, supplyCapacity);
		string markerText = string.Format("%1 | S %2 | O %3", GetCompactBaseMapLabel(baseId), Math.Round(storedSupply), Math.Round(state.m_fOilBarrels));
		if (definition.m_bAllowsRadioRelay)
		{
			string relayState = "R-";
			if (state.m_bHasRadioRelay && state.m_bRadioRelayOnline)
				relayState = "R+";
			markerText += " | " + relayState;
		}
		marker.SetCustomText(markerText);
		marker.SetCanBeRemovedByOwner(false);
		markerManager.InsertStaticMarker(marker, false, true);
		m_mObjectiveMarkers.Insert(baseId, marker);
		if (usedIconFallback)
			CH_StructuredLog.Info("frontline", "objective_marker_icon_fallback", string.Format("base_id=%1 icon=%2", baseId, iconEntry));
		return true;
	}

	protected string GetCompactBaseMapLabel(string baseId)
	{
		if (baseId == "BLUFOR_HQ") return "US HQ";
		if (baseId == "FIA_BASE_01") return "LE MOULE";
		if (baseId == "FIA_US_ROUTE_02") return "MORTON W";
		if (baseId == "FIA_RED_ROUTE_01") return "ST-PIERRE N";
		if (baseId == "FIA_RED_ROUTE_02") return "MORTON E";
		if (baseId == "FIA_BASE_02") return "HIGHWAY";
		if (baseId == "FIA_BASE_03") return "OIL REFINERY";
		if (baseId == "FIA_MAIN_ROUTE_01") return "MONTIGNAC";
		if (baseId == "FIA_BASE_04") return "COE AIRFIELD";
		if (baseId == "FIA_EAST_01") return "ENTRE-DEUX";
		if (baseId == "FIA_EAST_02") return "PROVINS";
		if (baseId == "REDFOR_HQ") return "USSR HQ";
		return baseId;
	}

	protected string GetOwnerMapTag(CH_EFaction faction)
	{
		if (faction == CH_EFaction.BLUFOR)
			return "US";
		if (faction == CH_EFaction.REDFOR)
			return "USSR";
		if (faction == CH_EFaction.FIA)
			return "COE";
		return "NEUTRAL";
	}

	protected int GetOwnerMarkerColor(CH_EFaction faction)
	{
		if (faction == CH_EFaction.BLUFOR)
			return SCR_EScenarioFrameworkMarkerCustomColor.BLUFOR;
		if (faction == CH_EFaction.REDFOR)
			return SCR_EScenarioFrameworkMarkerCustomColor.OPFOR;
		if (faction == CH_EFaction.FIA)
			return SCR_EScenarioFrameworkMarkerCustomColor.INDEPENDENT;
		return SCR_EScenarioFrameworkMarkerCustomColor.WHITE;
	}

	// Each conventional faction always sees a route-aware attack marker. A
	// separate defend marker appears without replacing it while one of that
	// faction's owned sectors has live enemy capture progress. FIA receives the
	// two conventional advance targets so its small player team can disrupt both
	// fronts instead of guessing where the fight is moving.
	protected void RefreshCurrentObjectiveMarkers()
	{
		if (!Replication.IsServer() || !m_bObjectiveMarkersCreated || !m_pGameMode || !m_pRegistry)
			return;

		string usAttack = GetCurrentAttackObjective(CH_EFaction.BLUFOR);
		string ussrAttack = GetCurrentAttackObjective(CH_EFaction.REDFOR);
		UpdateCurrentObjectiveMarker("US_ATTACK", usAttack, "ATK", CH_EFaction.BLUFOR, GetOwnerMarkerColor(CH_EFaction.BLUFOR));
		UpdateCurrentObjectiveMarker("USSR_ATTACK", ussrAttack, "ATK", CH_EFaction.REDFOR, GetOwnerMarkerColor(CH_EFaction.REDFOR));
		UpdateCurrentObjectiveMarker("US_DEFEND", GetUrgentDefendObjective(CH_EFaction.BLUFOR), "DEF", CH_EFaction.BLUFOR, SCR_EScenarioFrameworkMarkerCustomColor.REFORGER_ORANGE);
		UpdateCurrentObjectiveMarker("USSR_DEFEND", GetUrgentDefendObjective(CH_EFaction.REDFOR), "DEF", CH_EFaction.REDFOR, SCR_EScenarioFrameworkMarkerCustomColor.REFORGER_ORANGE);

		if (!usAttack.IsEmpty() && usAttack == ussrAttack)
		{
			UpdateCurrentObjectiveMarker("FIA_STOP_BOTH", usAttack, "STOP BOTH", CH_EFaction.FIA, SCR_EScenarioFrameworkMarkerCustomColor.INDEPENDENT);
			RemoveCurrentObjectiveMarker("FIA_STOP_US");
			RemoveCurrentObjectiveMarker("FIA_STOP_USSR");
		}
		else
		{
			RemoveCurrentObjectiveMarker("FIA_STOP_BOTH");
			UpdateCurrentObjectiveMarker("FIA_STOP_US", usAttack, "STOP US", CH_EFaction.FIA, SCR_EScenarioFrameworkMarkerCustomColor.INDEPENDENT);
			UpdateCurrentObjectiveMarker("FIA_STOP_USSR", ussrAttack, "STOP USSR", CH_EFaction.FIA, SCR_EScenarioFrameworkMarkerCustomColor.INDEPENDENT);
		}

		UpdateCurrentObjectiveMarker("FIA_DEFEND", GetUrgentDefendObjective(CH_EFaction.FIA), "DEF", CH_EFaction.FIA, SCR_EScenarioFrameworkMarkerCustomColor.REFORGER_ORANGE);
	}

	protected string GetCurrentAttackObjective(CH_EFaction faction)
	{
		array<string> routeIds = {};
		if (faction == CH_EFaction.BLUFOR)
		{
			routeIds = { "FIA_BASE_01", "FIA_US_ROUTE_02", "FIA_BASE_02", "FIA_BASE_03", "FIA_MAIN_ROUTE_01", "FIA_BASE_04", "FIA_EAST_01", "FIA_EAST_02", "FIA_RED_ROUTE_02", "FIA_RED_ROUTE_01", "REDFOR_HQ" };
		}
		else if (faction == CH_EFaction.REDFOR)
		{
			routeIds = { "FIA_RED_ROUTE_01", "FIA_RED_ROUTE_02", "FIA_BASE_02", "FIA_BASE_03", "FIA_MAIN_ROUTE_01", "FIA_BASE_04", "FIA_EAST_01", "FIA_EAST_02", "FIA_US_ROUTE_02", "FIA_BASE_01", "BLUFOR_HQ" };
		}
		else
		{
			return string.Empty;
		}

		foreach (string baseId : routeIds)
		{
			if (m_pRegistry.CanAttackFromConnectedTerritory(baseId, faction))
				return baseId;
		}

		// The ordered lanes above are the intended experience. This fallback
		// keeps the marker useful if ownership changes in an unexpected order.
		array<ref CH_StrategicBaseState> states;
		m_pRegistry.GetAll(states);
		foreach (CH_StrategicBaseState state : states)
		{
			if (state.m_pDefinition && m_pRegistry.CanAttackFromConnectedTerritory(state.m_pDefinition.m_sBaseId, faction))
				return state.m_pDefinition.m_sBaseId;
		}

		return string.Empty;
	}

	protected string GetUrgentDefendObjective(CH_EFaction faction)
	{
		string urgentBaseId;
		float highestProgress;
		foreach (string baseId, CH_CaptureProgressState progress : m_mCaptureProgress)
		{
			if (!progress || progress.m_fProgress01 <= 0 || progress.m_eCapturingFaction == CH_EFaction.NONE || progress.m_eCapturingFaction == faction)
				continue;

			CH_StrategicBaseState state = m_pRegistry.Get(baseId);
			if (!state || state.m_eOwner != faction)
				continue;

			if (urgentBaseId.IsEmpty() || progress.m_fProgress01 > highestProgress)
			{
				urgentBaseId = baseId;
				highestProgress = progress.m_fProgress01;
			}
		}

		return urgentBaseId;
	}

	protected void UpdateCurrentObjectiveMarker(string markerKey, string baseId, string label, CH_EFaction visibleFaction, int colorEntry)
	{
		if (baseId.IsEmpty())
		{
			RemoveCurrentObjectiveMarker(markerKey);
			return;
		}

		string compactLabel = label;
		if (label == "DEF")
			compactLabel = string.Format("DEF %1%%", GetCaptureProgressPercent(baseId));

		SCR_MapMarkerBase existingMarker = m_mCurrentObjectiveMarkers.Get(markerKey);
		if (existingMarker && m_mCurrentObjectiveBaseIds.Get(markerKey) == baseId && existingMarker.GetCustomText() == compactLabel)
			return;

		RemoveCurrentObjectiveMarker(markerKey);
		CH_StrategicBaseState state = m_pRegistry.Get(baseId);
		if (!state || !state.m_pDefinition || !state.m_pDefinition.m_bHasWorldBinding)
			return;

		SCR_MapMarkerManagerComponent markerManager = SCR_MapMarkerManagerComponent.Cast(m_pGameMode.FindComponent(SCR_MapMarkerManagerComponent));
		SCR_FactionManager factionManager = SCR_FactionManager.Cast(GetGame().GetFactionManager());
		if (!markerManager || !factionManager)
			return;

		Faction faction = factionManager.GetFactionByKey(GetFactionKey(visibleFaction));
		if (!faction)
			return;
		int factionIndex = factionManager.GetFactionIndex(faction);
		if (factionIndex < 0)
			return;

		bool usedIconFallback;
		int iconEntry = CH_MapMarkerUtilities.ResolvePlacedIcon(markerManager, SCR_EScenarioFrameworkMarkerCustom.OBJECTIVE_MARKER2, usedIconFallback);
		if (iconEntry < 0)
		{
			CH_StructuredLog.Error("tasks", "current_objective_marker_failed", string.Format("marker=%1 base_id=%2 reason=no_valid_placed_icon", markerKey, baseId));
			return;
		}

		SCR_MapMarkerBase marker = new SCR_MapMarkerBase();
		marker.SetType(SCR_EMapMarkerType.PLACED_CUSTOM);
		marker.SetIconEntry(iconEntry);
		marker.SetColorEntry(colorEntry);
		marker.SetWorldPos(state.m_pDefinition.m_vWorldPosition[0], state.m_pDefinition.m_vWorldPosition[2]);
		marker.SetCustomText(compactLabel);
		marker.SetCanBeRemovedByOwner(false);
		marker.AddMarkerFactionFlags(factionIndex);
		markerManager.InsertStaticMarker(marker, false, true);
		m_mCurrentObjectiveMarkers.Insert(markerKey, marker);
		m_mCurrentObjectiveBaseIds.Insert(markerKey, baseId);
		CH_StructuredLog.Info("tasks", "current_objective_changed", string.Format("marker=%1 faction=%2 base_id=%3 label=%4 icon=%5 fallback=%6", markerKey, CH_Factions.ToLogString(visibleFaction), baseId, label, iconEntry, usedIconFallback));
	}

	protected int GetCaptureProgressPercent(string baseId)
	{
		CH_CaptureProgressState progress = m_mCaptureProgress.Get(baseId);
		if (!progress)
			return 0;
		return Math.Round(Math.Clamp(progress.m_fProgress01, 0, 1) * 100);
	}

	protected void RemoveCurrentObjectiveMarker(string markerKey)
	{
		SCR_MapMarkerBase marker = m_mCurrentObjectiveMarkers.Get(markerKey);
		if (marker && m_pGameMode)
		{
			SCR_MapMarkerManagerComponent markerManager = SCR_MapMarkerManagerComponent.Cast(m_pGameMode.FindComponent(SCR_MapMarkerManagerComponent));
			if (markerManager)
				markerManager.RemoveStaticMarker(marker);
		}

		m_mCurrentObjectiveMarkers.Remove(markerKey);
		m_mCurrentObjectiveBaseIds.Remove(markerKey);
	}

	protected string GetFactionKey(CH_EFaction faction)
	{
		if (faction == CH_EFaction.BLUFOR)
			return CH_Factions.BLUFOR_KEY;
		if (faction == CH_EFaction.REDFOR)
			return CH_Factions.REDFOR_KEY;
		if (faction == CH_EFaction.FIA)
			return CH_Factions.FIA_KEY;
		return string.Empty;
	}

	void SubmitCapturePresence(string baseId, notnull CH_CapturePresence presence, float elapsedSeconds)
	{
		if (!Replication.IsServer() || !m_bRunning || m_bGameOver || elapsedSeconds <= 0)
			return;

		CH_StrategicBaseState baseState = m_pRegistry.Get(baseId);
		if (!baseState || !baseState.m_pDefinition.m_bHasWorldBinding)
			return;

		CH_CaptureProgressState progress = GetOrCreateCaptureProgress(baseId);
		CH_ECaptureResolution resolution = CH_CaptureResolver.Resolve(presence);
		if (resolution == CH_ECaptureResolution.IDLE || resolution == CH_ECaptureResolution.CONTESTED)
		{
			bool hadActiveCapture = progress.m_fProgress01 > 0;
			progress.m_bContested = resolution == CH_ECaptureResolution.CONTESTED;
			if (progress.m_bContested)
				baseState.m_fLastContestedAtSeconds = GetWorldSeconds();

			progress.m_fProgress01 = Math.Max(progress.m_fProgress01 - elapsedSeconds / CAPTURE_DURATION_SECONDS, 0);
			if (progress.m_fProgress01 <= 0 && resolution == CH_ECaptureResolution.IDLE)
				progress.Reset();
			if (hadActiveCapture && progress.m_fProgress01 <= 0)
				RefreshCurrentObjectiveMarkers();
			CH_ECaptureHudState idleHudState = CH_ECaptureHudState.IDLE;
			if (progress.m_bContested)
				idleHudState = CH_ECaptureHudState.CONTESTED;
			BroadcastCaptureHud(baseState, idleHudState, progress.m_fProgress01, presence);
			return;
		}

		CH_EFaction capturingFaction = CH_EFaction.BLUFOR;
		if (resolution == CH_ECaptureResolution.REDFOR_PROGRESS)
			capturingFaction = CH_EFaction.REDFOR;

		if (capturingFaction == baseState.m_eOwner)
		{
			bool hadActiveCapture = progress.m_fProgress01 > 0;
			progress.Reset();
			if (hadActiveCapture)
				RefreshCurrentObjectiveMarkers();
			BroadcastCaptureHud(baseState, CH_ECaptureHudState.IDLE, 0, presence);
			return;
		}

		baseState.m_fLastContestedAtSeconds = GetWorldSeconds();
		progress.m_bContested = false;
		if (!m_pRegistry.CanAttackFromConnectedTerritory(baseId, capturingFaction))
		{
			bool hadActiveCapture = progress.m_fProgress01 > 0;
			progress.Reset();
			if (hadActiveCapture)
				RefreshCurrentObjectiveMarkers();
			BroadcastCaptureHud(baseState, CH_ECaptureHudState.LOCKED, 0, presence);
			return;
		}

		if (progress.m_eCapturingFaction != capturingFaction)
		{
			progress.m_eCapturingFaction = capturingFaction;
			progress.m_fProgress01 = 0;
			CH_StructuredLog.Info("frontline", "capture_started", string.Format(
				"base_id=%1 capturing_faction=%2 blufor=%3 redfor=%4 fia=%5 duration_seconds=%6",
				baseId, CH_Factions.ToLogString(capturingFaction), presence.m_iBlufor, presence.m_iRedfor, presence.m_iFia, CAPTURE_DURATION_SECONDS));
			RefreshCurrentObjectiveMarkers();
		}

		int previousMapStep = Math.Floor(progress.m_fProgress01 * 10);
		progress.m_fProgress01 = Math.Min(progress.m_fProgress01 + elapsedSeconds / CAPTURE_DURATION_SECONDS, 1);
		int currentMapStep = Math.Floor(progress.m_fProgress01 * 10);
		if (currentMapStep != previousMapStep)
			RefreshCurrentObjectiveMarkers();
		CH_ECaptureHudState hudState = CH_ECaptureHudState.BLUFOR_PROGRESS;
		if (capturingFaction == CH_EFaction.REDFOR)
			hudState = CH_ECaptureHudState.REDFOR_PROGRESS;
		BroadcastCaptureHud(baseState, hudState, progress.m_fProgress01, presence);
		if (progress.m_fProgress01 < 1)
			return;

		string correlationId = string.Format("capture-%1-%2", baseId, baseState.m_iOwnershipRevision + 1);
		if (CommitCapture(baseId, capturingFaction, "standalone_sector", correlationId))
			progress.Reset();
	}

	protected void BroadcastCaptureHud(notnull CH_StrategicBaseState baseState, CH_ECaptureHudState hudState, float progress01, notnull CH_CapturePresence presence)
	{
		CH_FrontlineGameModeComponent adapter = CH_FrontlineGameModeComponent.Cast(m_pGameMode.FindComponent(CH_FrontlineGameModeComponent));
		if (!adapter)
			return;

		adapter.BroadcastCaptureState(
			baseState.m_pDefinition.m_sDisplayName,
			baseState.m_pDefinition.m_vWorldPosition,
			baseState.m_pDefinition.m_fCaptureRadius,
			hudState,
			progress01,
			presence.m_iBlufor,
			presence.m_iRedfor,
			presence.m_iFia);
	}

	bool CommitCapture(string baseId, CH_EFaction newOwner, string reason, string correlationId)
	{
		if (!Replication.IsServer() || !m_bRunning || m_bGameOver || newOwner == CH_EFaction.NONE)
			return false;

		CH_StrategicBaseState state = m_pRegistry.Get(baseId);
		if (!state || state.m_eOwner == newOwner)
			return false;

		CH_EFaction oldOwner = state.m_eOwner;
		state.m_eOwner = newOwner;
		state.m_iOwnershipRevision++;
		state.m_fLastContestedAtSeconds = GetWorldSeconds();
		state.m_fStabilizedAtSeconds = state.m_fLastContestedAtSeconds + Math.Max(state.m_pDefinition.m_fStabilizationSeconds, 0);
		if (state.m_bHasRadioRelay)
		{
			state.SetRadioRelayOnline(false, m_iEconomyMinutesElapsed + 1);
			CH_StructuredLog.Info("radio", "relay_disabled_on_capture", string.Format(
				"base_id=%1 old_owner=%2 new_owner=%3 restart_cost_oil=%4", baseId, CH_Factions.ToLogString(oldOwner), CH_Factions.ToLogString(newOwner), CH_RadioRelayPolicy.HOURLY_OIL_COST));
		}

		float preservedSupply;
		float preservedCapacity;
		TryGetBaseSupply(baseId, preservedSupply, preservedCapacity);
		CH_StructuredLog.Info("frontline", "base_captured", string.Format(
			"base_id=%1 old_owner=%2 new_owner=%3 revision=%4 supply_preserved=%5 reason=%6 correlation_id=%7",
			baseId, CH_Factions.ToLogString(oldOwner), CH_Factions.ToLogString(newOwner), state.m_iOwnershipRevision, preservedSupply, reason, correlationId));
		ApplyBaseOwnershipToRegisteredObjects(baseId, newOwner, oldOwner);
		RefreshObjectiveMarker(baseId);
		RefreshCurrentObjectiveMarkers();
		CH_FrontlineGameModeComponent adapter = CH_FrontlineGameModeComponent.Cast(m_pGameMode.FindComponent(CH_FrontlineGameModeComponent));
		if (adapter)
			adapter.BroadcastCaptureUpdate(state.m_pDefinition.m_sDisplayName, newOwner);
		ResetDominationCandidate();
		return true;
	}

	CH_AssetAccessResult EvaluateAssetAccess(notnull CH_AssetAccessRequest request)
	{
		if (!m_pRegistry || !CH_Factions.IsConventional(request.m_eFaction))
		{
			CH_AssetAccessResult denied = new CH_AssetAccessResult();
			denied.m_sReason = "unsupported_faction";
			return denied;
		}

		CH_AssetAccessResult result = CH_AssetAccessPolicy.EvaluateConventional(m_pRegistry, request);
		CH_StrategicBaseState requestBase = m_pRegistry.Get(request.m_sRequestBaseId);
		if (result.m_bAllowed && requestBase && !requestBase.IsStabilized(GetWorldSeconds()))
		{
			result.m_bAllowed = false;
			result.m_sReason = "request_base_not_stabilized";
		}
		return result;
	}

	bool TryPurchaseAsset(notnull CH_AssetAccessRequest request, string actorIdentityId, out CH_AssetAccessResult result)
	{
		result = EvaluateAssetAccess(request);
		if (!Replication.IsServer() || !result.m_bAllowed || result.m_iCost < 0 || request.m_sRequestId.IsEmpty())
			return false;

		if (result.m_eCurrency == CH_EAssetCurrency.SUPPLY)
		{
			CH_SupplyTransaction supplyTransaction = new CH_SupplyTransaction();
			supplyTransaction.m_sTransactionId = request.m_sRequestId;
			supplyTransaction.m_sBaseId = request.m_sRequestBaseId;
			supplyTransaction.m_fDelta = -result.m_iCost;
			supplyTransaction.m_eReason = CH_ESupplyTransactionReason.ASSET_REQUEST;
			supplyTransaction.m_sActorIdentityId = actorIdentityId;
			if (m_pSupplyLedger.Apply(m_pRegistry, supplyTransaction))
				return true;

			result.m_bAllowed = false;
			result.m_sReason = "supply_transaction_rejected";
			return false;
		}

		if (result.m_eCurrency == CH_EAssetCurrency.OIL)
		{
			CH_OilTransaction oilTransaction = new CH_OilTransaction();
			oilTransaction.m_sTransactionId = request.m_sRequestId;
			oilTransaction.m_sBaseId = request.m_sRequestBaseId;
			oilTransaction.m_fDeltaBarrels = -result.m_iCost;
			oilTransaction.m_eReason = CH_EOilTransactionReason.VEHICLE_REQUEST;
			oilTransaction.m_sActorIdentityId = actorIdentityId;
			if (m_pOilLedger.Apply(m_pRegistry, oilTransaction))
			{
				ConsumeBlockedBaseOil(request.m_sRequestBaseId, result.m_iCost);
				return true;
			}

			result.m_bAllowed = false;
			result.m_sReason = "oil_transaction_rejected";
			return false;
		}

		result.m_bAllowed = false;
		result.m_sReason = "asset_currency_not_supported";
		return false;
	}

	CH_FacilityBuildResult EvaluateFacilityBuild(string baseId, CH_EFacilityType facilityType, CH_EFaction actorFaction)
	{
		CH_FacilityBuildResult result = new CH_FacilityBuildResult();
		result.m_iSupplyCost = CH_FacilityPolicy.GetSupplyCost(facilityType);
		if (!m_pRegistry || result.m_iSupplyCost < 0)
		{
			result.m_sReason = "unsupported_facility";
			return result;
		}

		CH_StrategicBaseState state = m_pRegistry.Get(baseId);
		if (!state || state.m_eOwner != actorFaction)
		{
			result.m_sReason = "base_not_owned_by_player_faction";
			return result;
		}

		if (!state.m_pDefinition.m_bAllowsConstruction)
		{
			result.m_sReason = "construction_disabled";
			return result;
		}

		if (facilityType == CH_EFacilityType.RADIO_RELAY && !state.m_pDefinition.m_bAllowsRadioRelay)
		{
			result.m_sReason = "radio_relay_site_not_authorized";
			return result;
		}

		if (CH_Factions.IsConventional(actorFaction) && !m_pRegistry.IsConnectedToHome(baseId, actorFaction))
		{
			result.m_sReason = "base_not_connected_to_home";
			return result;
		}

		if (!state.IsStabilized(GetWorldSeconds()))
		{
			result.m_sReason = "base_not_stabilized";
			return result;
		}

		if (state.HasFacility(facilityType))
		{
			result.m_sReason = "facility_already_built";
			return result;
		}

		float storedSupply;
		float storageCapacity;
		if (!TryGetBaseSupply(baseId, storedSupply, storageCapacity))
		{
			result.m_sReason = "base_supply_storage_unavailable";
			return result;
		}

		if (storedSupply < result.m_iSupplyCost)
		{
			result.m_sReason = "insufficient_supply";
			return result;
		}

		if (ResolveFacilityPrefab(facilityType, actorFaction).IsEmpty())
		{
			result.m_sReason = "facility_prefab_unavailable";
			return result;
		}

		result.m_bAllowed = true;
		result.m_sReason = "ready";
		return result;
	}

	bool TryBuildFacility(string baseId, CH_EFacilityType facilityType, CH_EFaction actorFaction, vector terminalPosition, string actorIdentityId, out CH_FacilityBuildResult result)
	{
		result = EvaluateFacilityBuild(baseId, facilityType, actorFaction);
		if (!Replication.IsServer() || !result.m_bAllowed)
			return false;

		CH_StrategicBaseState state = m_pRegistry.Get(baseId);
		ResourceName prefabName = ResolveFacilityPrefab(facilityType, actorFaction);
		Resource prefab = Resource.Load(prefabName);
		if (!prefab)
		{
			result.m_bAllowed = false;
			result.m_sReason = "prefab_load_failed";
			return false;
		}

		string transactionId = string.Format("facility-%1-%2-%3-%4", baseId, facilityType, state.m_iOwnershipRevision, GetGame().GetWorld().GetWorldTime());
		CH_SupplyTransaction charge = new CH_SupplyTransaction();
		charge.m_sTransactionId = transactionId;
		charge.m_sBaseId = baseId;
		charge.m_fDelta = -result.m_iSupplyCost;
		charge.m_eReason = CH_ESupplyTransactionReason.WITHDRAWAL;
		charge.m_sActorIdentityId = actorIdentityId;
		if (!m_pSupplyLedger.Apply(m_pRegistry, charge))
		{
			result.m_bAllowed = false;
			result.m_sReason = "supply_charge_rejected";
			return false;
		}

		World world = GetGame().GetWorld();
		vector spawnPosition = terminalPosition + CH_FacilityPolicy.GetPlacementOffset(facilityType);
		spawnPosition[1] = world.GetSurfaceY(spawnPosition[0], spawnPosition[2]);
		EntitySpawnParams spawnParams = new EntitySpawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixIdentity4(spawnParams.Transform);
		spawnParams.Transform[3] = spawnPosition;
		IEntity facility = GetGame().SpawnEntityPrefab(prefab, world, spawnParams);
		if (!facility)
		{
			CH_SupplyTransaction refund = new CH_SupplyTransaction();
			refund.m_sTransactionId = transactionId + "-refund";
			refund.m_sBaseId = baseId;
			refund.m_fDelta = result.m_iSupplyCost;
			refund.m_eReason = CH_ESupplyTransactionReason.ADMIN_CORRECTION;
			refund.m_sActorIdentityId = "server";
			m_pSupplyLedger.Apply(m_pRegistry, refund);
			result.m_bAllowed = false;
			result.m_sReason = "facility_spawn_failed_refunded";
			return false;
		}

		state.SetFacilityBuilt(facilityType);
		CH_LogisticsTerminalComponent facilityTerminal = CH_LogisticsTerminalComponent.Cast(facility.FindComponent(CH_LogisticsTerminalComponent));
		if (facilityTerminal)
			facilityTerminal.Configure(baseId);
		RegisterBaseEconomyObject(facility, baseId, typename.EnumToString(CH_EFacilityType, facilityType));
		if (facilityType == CH_EFacilityType.RADIO_RELAY)
		{
			bool powered = FundRadioRelayForHour(state, actorIdentityId, "relay-build");
			if (!powered)
				state.SetRadioRelayOnline(false, m_iEconomyMinutesElapsed + 1);
			RefreshObjectiveMarker(baseId);
		}
		CH_StructuredLog.Info("construction", "facility_built", string.Format(
			"base_id=%1 facility=%2 faction=%3 supply_cost=%4 position=%5 actor=%6",
			baseId, typename.EnumToString(CH_EFacilityType, facilityType), CH_Factions.ToLogString(actorFaction),
			result.m_iSupplyCost, spawnPosition, actorIdentityId));
		return true;
	}

	protected ResourceName ResolveFacilityPrefab(CH_EFacilityType facilityType, CH_EFaction faction)
	{
		if (facilityType == CH_EFacilityType.HELIPAD)
			return HELIPAD;
		if (facilityType == CH_EFacilityType.OIL_STORAGE)
			return OIL_STORAGE;
		if (facilityType == CH_EFacilityType.RADIO_RELAY)
		{
			if (faction == CH_EFaction.BLUFOR) return RADIO_RELAY_US;
			if (faction == CH_EFaction.REDFOR) return RADIO_RELAY_USSR;
			if (faction == CH_EFaction.FIA) return RADIO_RELAY_FIA;
		}

		if (facilityType == CH_EFacilityType.ARSENAL)
		{
			if (faction == CH_EFaction.BLUFOR) return ARSENAL_US;
			if (faction == CH_EFaction.REDFOR) return ARSENAL_USSR;
			if (faction == CH_EFaction.FIA) return ARSENAL_FIA;
		}

		if (facilityType == CH_EFacilityType.REPAIR_WORKSHOP)
		{
			if (faction == CH_EFaction.BLUFOR) return WORKSHOP_US;
			if (faction == CH_EFaction.REDFOR) return WORKSHOP_USSR;
			if (faction == CH_EFaction.FIA) return WORKSHOP_FIA;
		}

		return ResourceName.Empty;
	}

	bool CanServiceRadioRelay(string baseId, CH_EFaction actorFaction, out string reason)
	{
		reason = "runtime_not_ready";
		if (!m_pRegistry)
			return false;

		CH_StrategicBaseState state = m_pRegistry.Get(baseId);
		if (!state || state.m_eOwner != actorFaction)
		{
			reason = "base_not_owned_by_player_faction";
			return false;
		}
		if (!state.m_pDefinition.m_bAllowsRadioRelay)
		{
			reason = "not_a_radio_relay_site";
			return false;
		}
		if (!state.m_bHasRadioRelay)
		{
			reason = "build_radio_relay_first";
			return false;
		}
		if (state.m_bRadioRelayOnline && state.m_iRadioRelayNextUpkeepMinute > m_iEconomyMinutesElapsed)
		{
			reason = "relay_already_online_and_paid";
			return false;
		}
		if (state.m_fOilBarrels < CH_RadioRelayPolicy.HOURLY_OIL_COST)
		{
			reason = "insufficient_oil_for_relay";
			return false;
		}

		reason = "ready";
		return true;
	}

	bool TryServiceRadioRelay(string baseId, CH_EFaction actorFaction, string actorIdentityId, out string reason)
	{
		if (!Replication.IsServer() || !CanServiceRadioRelay(baseId, actorFaction, reason))
			return false;

		CH_StrategicBaseState state = m_pRegistry.Get(baseId);
		if (!FundRadioRelayForHour(state, actorIdentityId, "manual-restart"))
		{
			reason = "relay_oil_charge_rejected";
			return false;
		}

		reason = "relay_online_for_60_minutes";
		return true;
	}

	CH_BaseEconomyStatus GetBaseEconomyStatus(string baseId)
	{
		if (!m_pRegistry)
			return null;

		CH_StrategicBaseState state = m_pRegistry.Get(baseId);
		if (!state || !state.m_pDefinition)
			return null;

		CH_BaseEconomyStatus status = new CH_BaseEconomyStatus();
		status.m_sBaseName = state.m_pDefinition.m_sDisplayName;
		if (!TryGetBaseSupply(baseId, status.m_fSupply, status.m_fSupplyCapacity))
			return null;
		status.m_fOil = state.m_fOilBarrels;
		status.m_fOilCapacity = state.m_pDefinition.m_fOilCapacity;
		status.m_bRelaySite = state.m_pDefinition.m_bAllowsRadioRelay;
		status.m_bRelayBuilt = state.m_bHasRadioRelay;
		status.m_bRelayOnline = state.m_bRadioRelayOnline;
		if (status.m_bRelayOnline)
			status.m_iRelayMinutesUntilUpkeep = Math.Max(state.m_iRadioRelayNextUpkeepMinute - m_iEconomyMinutesElapsed, 0);
		return status;
	}

	protected bool FundRadioRelayForHour(notnull CH_StrategicBaseState state, string actorIdentityId, string operation)
	{
		if (state.m_fOilBarrels < CH_RadioRelayPolicy.HOURLY_OIL_COST)
			return false;

		m_iRadioRelayUpkeepSequence++;
		CH_OilTransaction transaction = new CH_OilTransaction();
		transaction.m_sTransactionId = string.Format("relay-upkeep-%1-%2-%3-%4", state.m_pDefinition.m_sBaseId, operation, m_iEconomyMinutesElapsed, m_iRadioRelayUpkeepSequence);
		transaction.m_sBaseId = state.m_pDefinition.m_sBaseId;
		transaction.m_fDeltaBarrels = -CH_RadioRelayPolicy.HOURLY_OIL_COST;
		transaction.m_eReason = CH_EOilTransactionReason.RADIO_RELAY_UPKEEP;
		transaction.m_sActorIdentityId = actorIdentityId;
		if (!m_pOilLedger.Apply(m_pRegistry, transaction))
			return false;
		ConsumeBlockedBaseOil(state.m_pDefinition.m_sBaseId, CH_RadioRelayPolicy.HOURLY_OIL_COST);

		bool wasOnline = state.m_bRadioRelayOnline;
		state.SetRadioRelayOnline(true, m_iEconomyMinutesElapsed + CH_RadioRelayPolicy.UPKEEP_INTERVAL_MINUTES);
		RefreshObjectiveMarker(state.m_pDefinition.m_sBaseId);
		CH_StructuredLog.Info("radio", "relay_hour_funded", string.Format(
			"base_id=%1 faction=%2 oil_cost=%3 next_upkeep_minute=%4 operation=%5 status_changed=%6",
			state.m_pDefinition.m_sBaseId, CH_Factions.ToLogString(state.m_eOwner), CH_RadioRelayPolicy.HOURLY_OIL_COST,
			state.m_iRadioRelayNextUpkeepMinute, operation, !wasOnline));
		return true;
	}

	CH_VehicleRequestResult EvaluateVehicleRequest(string baseId, CH_EAssetCategory category, CH_EFaction actorFaction, vector terminalPosition)
	{
		CH_VehicleRequestResult result = new CH_VehicleRequestResult();
		result.m_sBaseId = baseId;
		result.m_eCategory = category;
		result.m_eFaction = actorFaction;
		result.m_eCurrency = CH_AssetCostPolicy.GetCurrency(category);
		int fixedCost = CH_AssetCostPolicy.GetCost(category);
		if (result.m_eCurrency == CH_EAssetCurrency.SUPPLY)
			result.m_iSupplyCost = fixedCost;
		else if (result.m_eCurrency == CH_EAssetCurrency.OIL)
			result.m_iOilCost = fixedCost;
		if (!m_pRegistry || !CH_VehicleRequestPolicy.IsSupported(category) || fixedCost < 0 || result.m_eCurrency == CH_EAssetCurrency.NONE)
		{
			result.m_sReason = "unsupported_vehicle_request";
			return result;
		}

		CH_StrategicBaseState state = m_pRegistry.Get(baseId);
		if (!state || state.m_eOwner != actorFaction)
		{
			result.m_sReason = "base_not_owned_by_player_faction";
			return result;
		}
		if (!state.IsStabilized(GetWorldSeconds()))
		{
			result.m_sReason = "base_not_stabilized";
			return result;
		}
		if (CH_Factions.IsConventional(actorFaction) && !m_pRegistry.IsConnectedToHome(baseId, actorFaction))
		{
			result.m_sReason = "base_not_connected_to_home";
			return result;
		}

		if (category == CH_EAssetCategory.APC || category == CH_EAssetCategory.TANK)
		{
			if (CH_Factions.IsConventional(actorFaction))
			{
				CH_AssetAccessRequest accessRequest = new CH_AssetAccessRequest();
				accessRequest.m_eFaction = actorFaction;
				accessRequest.m_eCategory = category;
				accessRequest.m_sRequestBaseId = baseId;
				CH_AssetAccessResult accessResult = EvaluateAssetAccess(accessRequest);
				if (!accessResult.m_bAllowed)
				{
					result.m_sReason = accessResult.m_sReason;
					return result;
				}
			}
			else if (actorFaction != CH_EFaction.FIA)
			{
				result.m_sReason = "unsupported_faction";
				return result;
			}

			if (!state.m_bHasOilStorage)
			{
				result.m_sReason = "requires_oil_storage";
				return result;
			}
			result.m_fBaseOil = state.m_fOilBarrels;
			if (result.m_fBaseOil < result.m_iOilCost)
			{
				result.m_sReason = "insufficient_oil";
				return result;
			}

			result.m_iArmorCap = CH_VehicleCapPolicy.GetArmorCap(actorFaction);
			result.m_iActiveArmor = CountActiveArmor(actorFaction);
			if (result.m_iArmorCap <= 0 || result.m_iActiveArmor >= result.m_iArmorCap)
			{
				result.m_sReason = "active_armor_cap_reached";
				return result;
			}
		}
		else
		{
			float storedSupply;
			float storageCapacity;
			if (!TryGetBaseSupply(baseId, storedSupply, storageCapacity))
			{
				result.m_sReason = "base_supply_storage_unavailable";
				return result;
			}
			if (storedSupply < result.m_iSupplyCost)
			{
				result.m_sReason = "insufficient_supply";
				return result;
			}
			result.m_fBaseSupply = storedSupply;
		}

		ResourceName prefabName = ResolveVehicleRequestPrefab(category, actorFaction);
		if (prefabName.IsEmpty())
		{
			result.m_sReason = "vehicle_prefab_unavailable";
			return result;
		}

		World world = GetGame().GetWorld();
		if (!world)
		{
			result.m_sReason = "world_not_ready";
			return result;
		}

		result.m_vSpawnPosition = terminalPosition + CH_VehicleRequestPolicy.GetPlacementOffset(category);
		result.m_vSpawnPosition[1] = world.GetSurfaceY(result.m_vSpawnPosition[0], result.m_vSpawnPosition[2]) + 0.15;
		if (FindNearestVehicle(result.m_vSpawnPosition, CH_VehicleRequestPolicy.SPAWN_PAD_CLEAR_RADIUS))
		{
			result.m_sReason = "vehicle_spawn_pad_blocked_move_existing_vehicle";
			return result;
		}

		result.m_bAllowed = true;
		result.m_sReason = "ready";
		return result;
	}

	bool TryRequestVehicle(string baseId, CH_EAssetCategory category, CH_EFaction actorFaction, vector terminalPosition, IEntity user, out CH_VehicleRequestResult result)
	{
		result = EvaluateVehicleRequest(baseId, category, actorFaction, terminalPosition);
		if (!Replication.IsServer() || !result.m_bAllowed)
			return false;

		ResourceName prefabName = ResolveVehicleRequestPrefab(category, actorFaction);
		Resource prefab = Resource.Load(prefabName);
		if (!prefab)
		{
			result.m_bAllowed = false;
			result.m_sReason = "vehicle_prefab_load_failed";
			return false;
		}

		m_iVehicleRequestSequence++;
		int playerId = GetPlayerId(user);
		string transactionId = string.Format("vehicle-request-%1-%2-%3-%4-%5", baseId, category, playerId, GetGame().GetWorld().GetWorldTime(), m_iVehicleRequestSequence);
		if (!ChargeVehicleRequest(baseId, transactionId, playerId.ToString(), result))
		{
			result.m_bAllowed = false;
			result.m_sReason = "vehicle_currency_charge_rejected";
			return false;
		}

		World world = GetGame().GetWorld();
		EntitySpawnParams spawnParams = new EntitySpawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixIdentity4(spawnParams.Transform);
		spawnParams.Transform[3] = result.m_vSpawnPosition;
		IEntity spawnedEntity = GetGame().SpawnEntityPrefab(prefab, world, spawnParams);
		BaseVehicle vehicle = BaseVehicle.Cast(spawnedEntity);
		if (!vehicle)
		{
			if (spawnedEntity)
				SCR_EntityHelper.DeleteEntityAndChildren(spawnedEntity);
			RefundVehicleRequest(baseId, transactionId, playerId.ToString(), result);
			result.m_bAllowed = false;
			result.m_sReason = "vehicle_spawn_failed_refunded";
			return false;
		}

		InitializeRequestedVehicleCargo(vehicle, category);
		// Requested vehicles remain with the faction that paid for them. A later
		// base recapture must not silently transfer every parked vehicle nearby.
		RegisterBaseEconomyObject(vehicle, baseId, string.Format("requested_%1", typename.EnumToString(CH_EAssetCategory, category)), false);
		result.m_sVehicleId = GetEntityIdentity(vehicle);
		float remainingSupply;
		float storageCapacity;
		TryGetBaseSupply(baseId, remainingSupply, storageCapacity);
		result.m_fBaseSupply = remainingSupply;
		CH_StrategicBaseState state = m_pRegistry.Get(baseId);
		if (state)
			result.m_fBaseOil = state.m_fOilBarrels;
		if (category == CH_EAssetCategory.APC || category == CH_EAssetCategory.TANK)
			result.m_iActiveArmor = CountActiveArmor(actorFaction);
		result.m_bAllowed = true;
		result.m_sReason = "vehicle_requested_empty";
		string vehicleRequestLog = string.Format(
			"base_id=%1 vehicle_id=%2 category=%3 faction=%4 supply_cost=%5 oil_cost=%6 currency=%7 vehicle_supply=0 supply_balance=%8 oil_balance=%9",
			baseId, result.m_sVehicleId, typename.EnumToString(CH_EAssetCategory, category), CH_Factions.ToLogString(actorFaction),
			result.m_iSupplyCost, result.m_iOilCost, typename.EnumToString(CH_EAssetCurrency, result.m_eCurrency), result.m_fBaseSupply, result.m_fBaseOil);
		vehicleRequestLog += string.Format(" active_armor=%1 armor_cap=%2 position=%3 player_id=%4 prefab=%5",
			result.m_iActiveArmor, result.m_iArmorCap, result.m_vSpawnPosition, playerId, prefabName);
		CH_StructuredLog.Info("logistics", "vehicle_requested", vehicleRequestLog);
		return true;
	}

	protected bool ChargeVehicleRequest(string baseId, string transactionId, string actorIdentityId, notnull CH_VehicleRequestResult result)
	{
		if (result.m_eCurrency == CH_EAssetCurrency.SUPPLY)
		{
			CH_SupplyTransaction charge = new CH_SupplyTransaction();
			charge.m_sTransactionId = transactionId;
			charge.m_sBaseId = baseId;
			charge.m_fDelta = -result.m_iSupplyCost;
			charge.m_eReason = CH_ESupplyTransactionReason.ASSET_REQUEST;
			charge.m_sActorIdentityId = actorIdentityId;
			return m_pSupplyLedger.Apply(m_pRegistry, charge);
		}

		if (result.m_eCurrency == CH_EAssetCurrency.OIL)
		{
			CH_OilTransaction chargeOil = new CH_OilTransaction();
			chargeOil.m_sTransactionId = transactionId;
			chargeOil.m_sBaseId = baseId;
			chargeOil.m_fDeltaBarrels = -result.m_iOilCost;
			chargeOil.m_eReason = CH_EOilTransactionReason.VEHICLE_REQUEST;
			chargeOil.m_sActorIdentityId = actorIdentityId;
			if (!m_pOilLedger.Apply(m_pRegistry, chargeOil))
				return false;
			result.m_iBlockedOilCharged = ConsumeBlockedBaseOil(baseId, result.m_iOilCost);
			return true;
		}

		return false;
	}

	protected void RefundVehicleRequest(string baseId, string transactionId, string actorIdentityId, notnull CH_VehicleRequestResult result)
	{
		if (result.m_eCurrency == CH_EAssetCurrency.SUPPLY)
		{
			CH_SupplyTransaction refund = new CH_SupplyTransaction();
			refund.m_sTransactionId = transactionId + "-refund";
			refund.m_sBaseId = baseId;
			refund.m_fDelta = result.m_iSupplyCost;
			refund.m_eReason = CH_ESupplyTransactionReason.ADMIN_CORRECTION;
			refund.m_sActorIdentityId = actorIdentityId;
			m_pSupplyLedger.Apply(m_pRegistry, refund);
			return;
		}

		if (result.m_eCurrency == CH_EAssetCurrency.OIL)
		{
			CH_OilTransaction refundOil = new CH_OilTransaction();
			refundOil.m_sTransactionId = transactionId + "-refund";
			refundOil.m_sBaseId = baseId;
			refundOil.m_fDeltaBarrels = result.m_iOilCost;
			refundOil.m_eReason = CH_EOilTransactionReason.ADMIN_CORRECTION;
			refundOil.m_sActorIdentityId = actorIdentityId;
			if (m_pOilLedger.Apply(m_pRegistry, refundOil) && result.m_iBlockedOilCharged > 0)
				AddBlockedBaseOil(baseId, result.m_iBlockedOilCharged);
		}
	}

	protected void InitializeRequestedVehicleCargo(notnull BaseVehicle vehicle, CH_EAssetCategory category)
	{
		CH_VehicleSupplyTransferResult cargoResult = new CH_VehicleSupplyTransferResult();
		if (!ReadVehicleSupply(vehicle, cargoResult) || !cargoResult)
			return;

		if (category == CH_EAssetCategory.SUPPLY_TRUCK && cargoResult.m_eStorageMode == CH_EVehicleSupplyStorageMode.CUSTOM_LEDGER)
		{
			CH_VehicleSupplyCargoRecord cargo = m_mVehicleSupplyCargo.Get(cargoResult.m_sVehicleId);
			if (cargo)
			{
				cargo.m_fCapacity = CH_VehicleSupplyCapacityPolicy.SUPPLY_TRUCK_CAPACITY;
				cargoResult.m_fVehicleCapacity = cargo.m_fCapacity;
			}
		}

		CH_StructuredLog.Info("logistics", "requested_vehicle_cargo_ready", string.Format(
			"vehicle_id=%1 category=%2 mode=%3 capacity=%4 initial_supply=%5",
			cargoResult.m_sVehicleId, typename.EnumToString(CH_EAssetCategory, category),
			typename.EnumToString(CH_EVehicleSupplyStorageMode, cargoResult.m_eStorageMode), cargoResult.m_fVehicleCapacity, cargoResult.m_fVehicleSupply));
	}

	protected ResourceName ResolveVehicleRequestPrefab(CH_EAssetCategory category, CH_EFaction faction)
	{
		if (category == CH_EAssetCategory.LIGHT_TRANSPORT)
		{
			if (faction == CH_EFaction.BLUFOR) return VEHICLE_US_LIGHT;
			if (faction == CH_EFaction.REDFOR) return VEHICLE_USSR_LIGHT;
			if (faction == CH_EFaction.FIA) return VEHICLE_FIA_LIGHT;
		}
		else if (category == CH_EAssetCategory.SUPPLY_TRUCK)
		{
			if (faction == CH_EFaction.BLUFOR) return VEHICLE_US_SUPPLY;
			if (faction == CH_EFaction.REDFOR) return VEHICLE_USSR_SUPPLY;
			if (faction == CH_EFaction.FIA) return VEHICLE_FIA_SUPPLY;
		}
		else if (category == CH_EAssetCategory.APC)
		{
			if (faction == CH_EFaction.BLUFOR) return VEHICLE_US_APC;
			if (faction == CH_EFaction.REDFOR) return VEHICLE_USSR_APC;
			if (faction == CH_EFaction.FIA) return VEHICLE_FIA_APC;
		}
		else if (category == CH_EAssetCategory.TANK)
		{
			if (faction == CH_EFaction.BLUFOR) return VEHICLE_US_TANK;
			if (faction == CH_EFaction.REDFOR) return VEHICLE_USSR_TANK;
			if (faction == CH_EFaction.FIA) return VEHICLE_FIA_TANK;
		}

		return ResourceName.Empty;
	}

	protected int CountActiveArmor(CH_EFaction faction)
	{
		World world = GetGame().GetWorld();
		if (!world)
			return 0;

		m_eArmorCountFaction = faction;
		m_iArmorCount = 0;
		// Everon's playable land fits well inside this one request-time query.
		world.QueryEntitiesBySphere("6400 0 6400", 20000, CountActiveArmorCandidate, null,
			EQueryEntitiesFlags.DYNAMIC | EQueryEntitiesFlags.WITH_OBJECT);
		return m_iArmorCount;
	}

	protected bool CountActiveArmorCandidate(IEntity entity)
	{
		BaseVehicle vehicle = BaseVehicle.Cast(entity);
		if (!vehicle)
			return true;

		EntityPrefabData prefabData = vehicle.GetPrefabData();
		if (!prefabData)
			return true;

		ResourceName prefabName = prefabData.GetPrefabName();
		ResourceName apcPrefab = ResolveVehicleRequestPrefab(CH_EAssetCategory.APC, m_eArmorCountFaction);
		ResourceName tankPrefab = ResolveVehicleRequestPrefab(CH_EAssetCategory.TANK, m_eArmorCountFaction);
		if ((!apcPrefab.IsEmpty() && prefabName == apcPrefab) || (!tankPrefab.IsEmpty() && prefabName == tankPrefab))
			m_iArmorCount++;
		return true;
	}

	bool TryApplySupplyTransaction(notnull CH_SupplyTransaction transaction)
	{
		return Replication.IsServer() && m_pRegistry && m_pSupplyLedger.Apply(m_pRegistry, transaction);
	}

	protected bool TryGetBaseSupply(string baseId, out float supply, out float capacity)
	{
		supply = 0;
		capacity = 0;
		return m_pRegistry && m_pSupplyLedger && m_pSupplyLedger.TryGetBalance(m_pRegistry, baseId, supply, capacity);
	}

	void RegisterBaseEconomyObject(IEntity objectEntity, string baseId, string objectType, bool followsBaseOwnership = true)
	{
		if (!Replication.IsServer() || !objectEntity || !m_pRegistry)
			return;
		CH_StrategicBaseState state = m_pRegistry.Get(baseId);
		if (!state)
			return;

		string objectId = GetEntityIdentity(objectEntity);
		if (objectId.IsEmpty())
			return;

		CH_BaseEconomyObjectRecord record = new CH_BaseEconomyObjectRecord();
		record.m_sObjectId = objectId;
		record.m_sBaseId = baseId;
		record.m_sObjectType = objectType;
		record.m_pEntity = objectEntity;
		record.m_bFollowsBaseOwnership = followsBaseOwnership;
		m_mBaseEconomyObjects.Set(objectId, record);
		int factionComponentsUpdated;
		if (followsBaseOwnership)
			factionComponentsUpdated = ApplyFactionToEntityHierarchy(objectEntity, state.m_eOwner);
		CH_StructuredLog.Info("economy", "base_object_registered", string.Format(
			"base_id=%1 object_id=%2 object_type=%3 base_context=true follows_base_owner=%4 faction_components_updated=%5",
			baseId, objectId, objectType, followsBaseOwnership, factionComponentsUpdated));
	}

	// Static logistics and services belong to the strategic base, not forever to
	// the prefab faction they were spawned from. Reforger's native resource and
	// arsenal permissions read FactionAffiliationComponent, so update every such
	// component in the composition hierarchy when the base changes hands.
	protected void ApplyBaseOwnershipToRegisteredObjects(string baseId, CH_EFaction newOwner, CH_EFaction oldOwner)
	{
		int objectCount;
		int componentCount;
		foreach (string objectId, CH_BaseEconomyObjectRecord record : m_mBaseEconomyObjects)
		{
			if (!record || !record.m_bFollowsBaseOwnership || record.m_sBaseId != baseId || !record.m_pEntity)
				continue;

			objectCount++;
			componentCount += ApplyFactionToEntityHierarchy(record.m_pEntity, newOwner);
		}

		CH_StructuredLog.Info("construction", "captured_base_services_reaffiliated", string.Format(
			"base_id=%1 old_owner=%2 new_owner=%3 display_new_owner=%4 objects=%5 faction_components_updated=%6 supplies_preserved=true",
			baseId, CH_Factions.ToLogString(oldOwner), CH_Factions.ToLogString(newOwner), GetFactionDisplayName(newOwner), objectCount, componentCount));
	}

	protected int ApplyFactionToEntityHierarchy(IEntity entity, CH_EFaction owner)
	{
		if (!entity || owner == CH_EFaction.NONE)
			return 0;

		FactionManager factionManager = GetGame().GetFactionManager();
		if (!factionManager)
			return 0;
		Faction faction = factionManager.GetFactionByKey(GetFactionKey(owner));
		if (!faction)
			return 0;

		return ApplyFactionToEntityHierarchyInternal(entity, faction);
	}

	protected int ApplyFactionToEntityHierarchyInternal(IEntity entity, notnull Faction faction)
	{
		int updatedCount;
		FactionAffiliationComponent factionComponent = FactionAffiliationComponent.Cast(entity.FindComponent(FactionAffiliationComponent));
		if (factionComponent && factionComponent.GetAffiliatedFaction() != faction)
		{
			factionComponent.SetAffiliatedFaction(faction);
			updatedCount++;
		}

		IEntity child = entity.GetChildren();
		while (child)
		{
			updatedCount += ApplyFactionToEntityHierarchyInternal(child, faction);
			child = child.GetSibling();
		}
		return updatedCount;
	}

	protected string GetFactionDisplayName(CH_EFaction faction)
	{
		if (faction == CH_EFaction.BLUFOR)
			return "US";
		if (faction == CH_EFaction.REDFOR)
			return "USSR";
		if (faction == CH_EFaction.FIA)
			return "COE";
		return "NONE";
	}

	// Custom actions can call this for a terminal, arsenal, workshop, helipad,
	// oil store, or later FOB object. Registered objects resolve the owning base;
	// supplies themselves remain in that base's vanilla storage container.
	string ResolveBaseIdForEconomyObject(IEntity objectEntity)
	{
		if (!objectEntity || !m_pRegistry)
			return string.Empty;

		string objectId = GetEntityIdentity(objectEntity);
		CH_BaseEconomyObjectRecord registered = m_mBaseEconomyObjects.Get(objectId);
		if (registered)
			return registered.m_sBaseId;

		array<ref CH_StrategicBaseState> states;
		m_pRegistry.GetAll(states);
		float closestDistanceSq = float.MAX;
		string closestBaseId;
		vector objectPosition = objectEntity.GetOrigin();
		foreach (CH_StrategicBaseState state : states)
		{
			if (!state.m_pDefinition || !state.m_pDefinition.m_bHasWorldBinding)
				continue;

			float economyRadius = Math.Max(state.m_pDefinition.m_fCaptureRadius, 100);
			float distanceSq = vector.DistanceSq(objectPosition, state.m_pDefinition.m_vWorldPosition);
			if (distanceSq <= economyRadius * economyRadius && distanceSq < closestDistanceSq)
			{
				closestDistanceSq = distanceSq;
				closestBaseId = state.m_pDefinition.m_sBaseId;
			}
		}
		return closestBaseId;
	}

	bool CanLoadVehicleSupplies(string baseId, IEntity user, vector economyObjectPosition, out CH_VehicleSupplyTransferResult result)
	{
		return EvaluateVehicleSupplyTransfer(baseId, user, economyObjectPosition, true, result);
	}

	bool CanUnloadVehicleSupplies(string baseId, IEntity user, vector economyObjectPosition, out CH_VehicleSupplyTransferResult result)
	{
		return EvaluateVehicleSupplyTransfer(baseId, user, economyObjectPosition, false, result);
	}

	bool TryLoadVehicleSupplies(string baseId, IEntity user, vector economyObjectPosition, out CH_VehicleSupplyTransferResult result)
	{
		if (!Replication.IsServer() || !EvaluateVehicleSupplyTransfer(baseId, user, economyObjectPosition, true, result))
			return false;

		vector storagePosition = m_mBaseSupplyStoragePositions.Get(baseId);
		BaseVehicle vehicle = FindNearestVehicle(storagePosition, CH_VehicleSupplyCapacityPolicy.VEHICLE_SEARCH_RADIUS);
		if (!vehicle)
			return DenyVehicleSupplyTransfer(result, "nearby_vehicle_not_found");

		float transferAmount = result.m_fTransferred;
		CH_SupplyTransaction withdrawal = CreateVehicleSupplyTransaction(baseId, user, -transferAmount, "vehicle-load", CH_ESupplyTransactionReason.WITHDRAWAL, result.m_sVehicleId);
		if (!m_pSupplyLedger.Apply(m_pRegistry, withdrawal))
			return DenyVehicleSupplyTransfer(result, "base_withdrawal_rejected");

		if (!SetVehicleSupply(vehicle, result.m_fVehicleSupply + transferAmount, result))
		{
			CH_SupplyTransaction refund = CreateVehicleSupplyTransaction(baseId, user, transferAmount, "vehicle-load-refund", CH_ESupplyTransactionReason.ADMIN_CORRECTION, result.m_sVehicleId);
			m_pSupplyLedger.Apply(m_pRegistry, refund);
			return DenyVehicleSupplyTransfer(result, "vehicle_storage_write_failed_refunded");
		}

		float remainingSupply;
		float storageCapacity;
		TryGetBaseSupply(baseId, remainingSupply, storageCapacity);
		result.m_bAllowed = true;
		result.m_sReason = "loaded";
		result.m_fBaseSupply = remainingSupply;
		CH_StructuredLog.Info("logistics", "vehicle_supply_loaded", string.Format(
			"base_id=%1 vehicle_id=%2 amount=%3 cargo=%4 capacity=%5 base_balance=%6 player_id=%7",
			baseId, result.m_sVehicleId, transferAmount, result.m_fVehicleSupply, result.m_fVehicleCapacity, remainingSupply, GetPlayerId(user)));
		return true;
	}

	bool TryUnloadVehicleSupplies(string baseId, IEntity user, vector economyObjectPosition, out CH_VehicleSupplyTransferResult result)
	{
		if (!Replication.IsServer() || !EvaluateVehicleSupplyTransfer(baseId, user, economyObjectPosition, false, result))
			return false;

		vector storagePosition = m_mBaseSupplyStoragePositions.Get(baseId);
		BaseVehicle vehicle = FindNearestVehicle(storagePosition, CH_VehicleSupplyCapacityPolicy.VEHICLE_SEARCH_RADIUS);
		if (!vehicle)
			return DenyVehicleSupplyTransfer(result, "nearby_vehicle_not_found");

		float transferAmount = result.m_fTransferred;
		float previousVehicleSupply = result.m_fVehicleSupply;
		if (!SetVehicleSupply(vehicle, previousVehicleSupply - transferAmount, result))
			return DenyVehicleSupplyTransfer(result, "vehicle_storage_write_failed");

		CH_SupplyTransaction deposit = CreateVehicleSupplyTransaction(baseId, user, transferAmount, "vehicle-unload", CH_ESupplyTransactionReason.DEPOSIT, result.m_sVehicleId);
		if (!m_pSupplyLedger.Apply(m_pRegistry, deposit))
		{
			SetVehicleSupply(vehicle, previousVehicleSupply, result);
			return DenyVehicleSupplyTransfer(result, "base_deposit_rejected_cargo_restored");
		}

		float remainingSupply;
		float storageCapacity;
		TryGetBaseSupply(baseId, remainingSupply, storageCapacity);
		result.m_bAllowed = true;
		result.m_sReason = "unloaded";
		result.m_fBaseSupply = remainingSupply;
		CH_StructuredLog.Info("logistics", "vehicle_supply_unloaded", string.Format(
			"base_id=%1 vehicle_id=%2 amount=%3 cargo=%4 capacity=%5 base_balance=%6 player_id=%7",
			baseId, result.m_sVehicleId, transferAmount, result.m_fVehicleSupply, result.m_fVehicleCapacity, remainingSupply, GetPlayerId(user)));
		return true;
	}

	protected bool EvaluateVehicleSupplyTransfer(string baseId, IEntity user, vector economyObjectPosition, bool loading, out CH_VehicleSupplyTransferResult result)
	{
		result = new CH_VehicleSupplyTransferResult();
		result.m_sBaseId = baseId;
		result.m_sReason = "vehicle_supply_transfer_unavailable";
		if (!m_pRegistry || !user)
			return false;

		CH_StrategicBaseState state = m_pRegistry.Get(baseId);
		CH_EFaction faction = ResolveEntityFaction(user);
		if (!state || state.m_eOwner != faction)
			return DenyVehicleSupplyTransfer(result, "base_not_owned_by_player_faction");
		if (!state.IsStabilized(GetWorldSeconds()))
			return DenyVehicleSupplyTransfer(result, "base_not_stabilized");
		if (CH_Factions.IsConventional(faction) && !m_pRegistry.IsConnectedToHome(baseId, faction))
			return DenyVehicleSupplyTransfer(result, "base_not_connected_to_home");
		if (!m_mBaseSupplyStoragePositions.Contains(baseId))
			return DenyVehicleSupplyTransfer(result, "base_supply_storage_unavailable");

		float baseSupply;
		float baseCapacity;
		if (!TryGetBaseSupply(baseId, baseSupply, baseCapacity))
			return DenyVehicleSupplyTransfer(result, "base_supply_storage_unavailable");

		vector storagePosition = m_mBaseSupplyStoragePositions.Get(baseId);
		BaseVehicle vehicle = FindNearestVehicle(storagePosition, CH_VehicleSupplyCapacityPolicy.VEHICLE_SEARCH_RADIUS);
		if (!vehicle)
			return DenyVehicleSupplyTransfer(result, "park_vehicle_within_15m");
		if (!ReadVehicleSupply(vehicle, result))
			return DenyVehicleSupplyTransfer(result, "vehicle_storage_unavailable");

		float transferAmount;
		if (loading)
		{
			transferAmount = Math.Min(CH_VehicleSupplyCapacityPolicy.TRANSFER_BATCH, baseSupply);
			transferAmount = Math.Min(transferAmount, result.m_fVehicleCapacity - result.m_fVehicleSupply);
			if (transferAmount <= 0)
			{
				if (baseSupply <= 0)
					return DenyVehicleSupplyTransfer(result, "base_has_no_supply");
				return DenyVehicleSupplyTransfer(result, "vehicle_supply_cargo_full");
			}
		}
		else
		{
			transferAmount = Math.Min(CH_VehicleSupplyCapacityPolicy.TRANSFER_BATCH, result.m_fVehicleSupply);
			transferAmount = Math.Min(transferAmount, baseCapacity - baseSupply);
			if (transferAmount <= 0)
			{
				if (result.m_fVehicleSupply <= 0)
					return DenyVehicleSupplyTransfer(result, "vehicle_supply_cargo_empty");
				return DenyVehicleSupplyTransfer(result, "base_supply_storage_full");
			}
		}

		result.m_bAllowed = true;
		result.m_sReason = "ready";
		result.m_fTransferred = transferAmount;
		result.m_fBaseSupply = baseSupply;
		return true;
	}

	protected bool ReadVehicleSupply(notnull BaseVehicle vehicle, out CH_VehicleSupplyTransferResult result)
	{
		result.m_sVehicleId = GetEntityIdentity(vehicle);
		if (result.m_sVehicleId.IsEmpty())
			return false;

		// Stock logistics vehicles often keep their resource component on a child
		// entity. The engine helper finds that native container and drives the
		// normal visible cargo stacks in the vehicle bed.
		SCR_ResourceComponent resourceComponent = SCR_ResourceComponent.FindResourceComponent(vehicle);
		SCR_ResourceContainer nativeContainer;
		if (resourceComponent)
			nativeContainer = resourceComponent.GetContainer(EResourceType.SUPPLIES);
		if (nativeContainer && nativeContainer.GetMaxResourceValue() > 0)
		{
			result.m_eStorageMode = CH_EVehicleSupplyStorageMode.NATIVE_RESOURCE_CONTAINER;
			result.m_fVehicleSupply = nativeContainer.GetResourceValue();
			result.m_fVehicleCapacity = nativeContainer.GetMaxResourceValue();
			return true;
		}

		CH_VehicleSupplyCargoRecord cargo = m_mVehicleSupplyCargo.Get(result.m_sVehicleId);
		if (!cargo)
		{
			cargo = new CH_VehicleSupplyCargoRecord();
			cargo.m_sVehicleId = result.m_sVehicleId;
			cargo.m_fCapacity = CH_VehicleSupplyCapacityPolicy.GetFallbackCapacity(vehicle);
			m_mVehicleSupplyCargo.Insert(result.m_sVehicleId, cargo);
			CH_StructuredLog.Info("logistics", "vehicle_supply_storage_registered", string.Format(
				"vehicle_id=%1 mode=custom capacity=%2", result.m_sVehicleId, cargo.m_fCapacity));
		}

		result.m_fVehicleSupply = cargo.m_fSupply;
		result.m_fVehicleCapacity = cargo.m_fCapacity;
		result.m_eStorageMode = CH_EVehicleSupplyStorageMode.CUSTOM_LEDGER;
		return cargo.m_fCapacity > 0;
	}

	protected bool SetVehicleSupply(notnull BaseVehicle vehicle, float newValue, inout CH_VehicleSupplyTransferResult result)
	{
		newValue = Math.Clamp(newValue, 0, result.m_fVehicleCapacity);
		SCR_ResourceComponent resourceComponent = SCR_ResourceComponent.FindResourceComponent(vehicle);
		SCR_ResourceContainer nativeContainer;
		if (resourceComponent)
			nativeContainer = resourceComponent.GetContainer(EResourceType.SUPPLIES);
		if (nativeContainer && nativeContainer.GetMaxResourceValue() > 0)
		{
			if (!nativeContainer.SetResourceValue(newValue, true))
				return false;
			result.m_fVehicleSupply = nativeContainer.GetResourceValue();
			return Math.AbsFloat(result.m_fVehicleSupply - newValue) < 0.01;
		}

		CH_VehicleSupplyCargoRecord cargo = m_mVehicleSupplyCargo.Get(result.m_sVehicleId);
		if (!cargo)
			return false;
		cargo.m_fSupply = newValue;
		result.m_fVehicleSupply = cargo.m_fSupply;
		return true;
	}

	protected CH_SupplyTransaction CreateVehicleSupplyTransaction(string baseId, IEntity user, float delta, string operation, CH_ESupplyTransactionReason reason, string vehicleId)
	{
		m_iSupplyTransferSequence++;
		CH_SupplyTransaction transaction = new CH_SupplyTransaction();
		transaction.m_sTransactionId = string.Format("%1-%2-%3-%4-%5", operation, baseId, vehicleId, GetGame().GetWorld().GetWorldTime(), m_iSupplyTransferSequence);
		transaction.m_sBaseId = baseId;
		transaction.m_fDelta = delta;
		transaction.m_eReason = reason;
		transaction.m_sActorIdentityId = GetPlayerId(user).ToString();
		return transaction;
	}

	protected bool DenyVehicleSupplyTransfer(notnull CH_VehicleSupplyTransferResult result, string reason)
	{
		result.m_bAllowed = false;
		result.m_sReason = reason;
		return false;
	}

	protected BaseVehicle FindNearestVehicle(vector position, float radius)
	{
		World world = GetGame().GetWorld();
		if (!world)
			return null;

		m_pNearestVehicle = null;
		m_vNearestVehicleQueryOrigin = position;
		m_fNearestVehicleDistanceSq = radius * radius;
		world.QueryEntitiesBySphere(position, radius, FindNearestVehicleCandidate, null,
			EQueryEntitiesFlags.DYNAMIC | EQueryEntitiesFlags.WITH_OBJECT);
		return m_pNearestVehicle;
	}

	protected bool FindNearestVehicleCandidate(IEntity entity)
	{
		BaseVehicle vehicle = BaseVehicle.Cast(entity);
		if (!vehicle)
			return true;

		float distanceSq = vector.DistanceSq(vehicle.GetOrigin(), m_vNearestVehicleQueryOrigin);
		if (distanceSq <= m_fNearestVehicleDistanceSq)
		{
			m_fNearestVehicleDistanceSq = distanceSq;
			m_pNearestVehicle = vehicle;
		}
		return true;
	}

	protected string GetEntityIdentity(IEntity entity)
	{
		if (!entity)
			return string.Empty;
		RplComponent replication = RplComponent.Cast(entity.FindComponent(RplComponent));
		if (replication)
		{
			RplId replicationId = replication.Id();
			if (replicationId.IsValid())
				return "rpl-" + replicationId.AsString();
		}
		return "entity-" + entity.GetID().ToString();
	}

	bool CanLoadVehicleOil(string baseId, IEntity user, vector terminalPosition, out CH_VehicleOilTransferResult result)
	{
		return EvaluateVehicleOilTransfer(baseId, user, terminalPosition, true, result);
	}

	bool TryLoadVehicleOil(string baseId, IEntity user, vector terminalPosition, out CH_VehicleOilTransferResult result)
	{
		if (!Replication.IsServer() || !EvaluateVehicleOilTransfer(baseId, user, terminalPosition, true, result))
			return false;

		BaseVehicle vehicle = FindNearestOilTruck(terminalPosition, CH_VehicleOilCargoPolicy.VEHICLE_SEARCH_RADIUS);
		if (!vehicle)
			return DenyVehicleOilTransfer(result, "park_supported_supply_truck_within_15m");

		CH_VehicleOilCargoRecord cargo = GetOrCreateVehicleOilCargo(vehicle);
		if (!cargo)
			return DenyVehicleOilTransfer(result, "vehicle_oil_storage_unavailable");

		m_iOilTransferSequence++;
		int playerId = GetPlayerId(user);
		string transactionId = string.Format("vehicle-oil-load-%1-%2-%3", baseId, m_iOilTransferSequence, GetGame().GetWorld().GetWorldTime());
		CH_OilTransaction withdrawal = new CH_OilTransaction();
		withdrawal.m_sTransactionId = transactionId;
		withdrawal.m_sBaseId = baseId;
		withdrawal.m_fDeltaBarrels = -CH_VehicleOilCargoPolicy.TRANSFER_BATCH_BARRELS;
		withdrawal.m_eReason = CH_EOilTransactionReason.VEHICLE_LOAD;
		withdrawal.m_sActorIdentityId = playerId.ToString();
		if (!m_pOilLedger.Apply(m_pRegistry, withdrawal))
			return DenyVehicleOilTransfer(result, "base_oil_debit_failed");

		int blockedLoaded = ConsumeBlockedBaseOil(baseId, CH_VehicleOilCargoPolicy.TRANSFER_BATCH_BARRELS);
		cargo.m_iBarrels++;
		cargo.m_iBlockedFromSaleBarrels += blockedLoaded;
		if (!SpawnVehicleOilVisual(cargo))
		{
			cargo.m_iBarrels--;
			cargo.m_iBlockedFromSaleBarrels -= blockedLoaded;
			if (blockedLoaded > 0)
				AddBlockedBaseOil(baseId, blockedLoaded);
			CH_OilTransaction refund = new CH_OilTransaction();
			refund.m_sTransactionId = transactionId + "-refund";
			refund.m_sBaseId = baseId;
			refund.m_fDeltaBarrels = CH_VehicleOilCargoPolicy.TRANSFER_BATCH_BARRELS;
			refund.m_eReason = CH_EOilTransactionReason.ADMIN_CORRECTION;
			refund.m_sActorIdentityId = "server";
			m_pOilLedger.Apply(m_pRegistry, refund);
			return DenyVehicleOilTransfer(result, "barrel_visual_spawn_failed_refunded");
		}

		CH_StrategicBaseState state = m_pRegistry.Get(baseId);
		result.m_bAllowed = true;
		result.m_sReason = "loaded";
		result.m_iTransferred = 1;
		result.m_iVehicleBarrels = cargo.m_iBarrels;
		result.m_iVehicleCapacity = cargo.m_iCapacity;
		result.m_fBaseOil = state.m_fOilBarrels;
		CH_StructuredLog.Info("oil", "vehicle_barrel_loaded", string.Format(
			"base_id=%1 vehicle_id=%2 player_id=%3 vehicle_barrels=%4 blocked_barrels=%5 capacity=%6 base_oil=%7 visible_barrels=%8",
			baseId, cargo.m_sVehicleId, playerId, cargo.m_iBarrels, cargo.m_iBlockedFromSaleBarrels, cargo.m_iCapacity, state.m_fOilBarrels, cargo.m_aVisualBarrels.Count()));
		return true;
	}

	bool CanUnloadVehicleOil(string baseId, IEntity user, vector terminalPosition, out CH_VehicleOilTransferResult result)
	{
		return EvaluateVehicleOilTransfer(baseId, user, terminalPosition, false, result);
	}

	bool TryUnloadVehicleOil(string baseId, IEntity user, vector terminalPosition, out CH_VehicleOilTransferResult result)
	{
		if (!Replication.IsServer() || !EvaluateVehicleOilTransfer(baseId, user, terminalPosition, false, result))
			return false;

		BaseVehicle vehicle = FindNearestOilTruck(terminalPosition, CH_VehicleOilCargoPolicy.VEHICLE_SEARCH_RADIUS);
		if (!vehicle)
			return DenyVehicleOilTransfer(result, "park_supported_supply_truck_within_15m");

		CH_VehicleOilCargoRecord cargo = GetOrCreateVehicleOilCargo(vehicle);
		if (!cargo || cargo.m_iBarrels <= 0)
			return DenyVehicleOilTransfer(result, "vehicle_has_no_oil_barrels");

		m_iOilTransferSequence++;
		int playerId = GetPlayerId(user);
		CH_OilTransaction deposit = new CH_OilTransaction();
		deposit.m_sTransactionId = string.Format("vehicle-oil-unload-%1-%2-%3", baseId, m_iOilTransferSequence, GetGame().GetWorld().GetWorldTime());
		deposit.m_sBaseId = baseId;
		deposit.m_fDeltaBarrels = CH_VehicleOilCargoPolicy.TRANSFER_BATCH_BARRELS;
		deposit.m_eReason = CH_EOilTransactionReason.VEHICLE_UNLOAD;
		deposit.m_sActorIdentityId = playerId.ToString();
		if (!m_pOilLedger.Apply(m_pRegistry, deposit))
			return DenyVehicleOilTransfer(result, "base_oil_credit_failed");

		int blockedUnloaded;
		if (cargo.m_iBlockedFromSaleBarrels > 0)
		{
			blockedUnloaded = 1;
			cargo.m_iBlockedFromSaleBarrels--;
			AddBlockedBaseOil(baseId, blockedUnloaded);
		}
		cargo.m_iBarrels--;
		RemoveLastVehicleOilVisual(cargo);
		CH_StrategicBaseState state = m_pRegistry.Get(baseId);
		result.m_bAllowed = true;
		result.m_sReason = "unloaded";
		result.m_iTransferred = 1;
		result.m_iVehicleBarrels = cargo.m_iBarrels;
		result.m_iVehicleCapacity = cargo.m_iCapacity;
		result.m_fBaseOil = state.m_fOilBarrels;
		CH_StructuredLog.Info("oil", "vehicle_barrel_unloaded", string.Format(
			"base_id=%1 vehicle_id=%2 player_id=%3 vehicle_barrels=%4 blocked_barrels=%5 capacity=%6 base_oil=%7 visible_barrels=%8",
			baseId, cargo.m_sVehicleId, playerId, cargo.m_iBarrels, cargo.m_iBlockedFromSaleBarrels, cargo.m_iCapacity, state.m_fOilBarrels, cargo.m_aVisualBarrels.Count()));
		return true;
	}

	bool CanSellVehicleOil(string baseId, IEntity user, vector terminalPosition, out CH_OilSaleResult result)
	{
		return EvaluateVehicleOilSale(baseId, user, terminalPosition, result);
	}

	bool TrySellVehicleOil(string baseId, IEntity user, vector terminalPosition, out CH_OilSaleResult result)
	{
		if (!Replication.IsServer() || !EvaluateVehicleOilSale(baseId, user, terminalPosition, result))
			return false;

		BaseVehicle vehicle = FindNearestOilTruck(terminalPosition, CH_VehicleOilCargoPolicy.VEHICLE_SEARCH_RADIUS);
		CH_VehicleOilCargoRecord cargo;
		if (vehicle)
			cargo = GetOrCreateVehicleOilCargo(vehicle);
		if (!cargo || cargo.m_iBarrels - cargo.m_iBlockedFromSaleBarrels <= 0)
			return DenyOilSale(result, "vehicle_has_no_sale_eligible_oil");

		int playerId;
		string identityId;
		string displayName;
		if (!ResolveStablePlayerIdentity(user, playerId, identityId, displayName))
			return DenyOilSale(result, "stable_player_identity_unavailable");

		m_iOilSaleSequence++;
		string correlationId = string.Format("oil-sale-%1-%2-%3-%4", baseId, cargo.m_sVehicleId, m_iOilSaleSequence, GetGame().GetWorld().GetWorldTime());
		CH_PlayerProfileRecord profile;
		if (!m_pProfileService || !m_pProfileService.RecordOilSale(
			identityId, displayName, 1, CH_VehicleOilCargoPolicy.SALE_CURRENCY_PER_BARREL, correlationId, profile))
		{
			return DenyOilSale(result, "profile_credit_failed_oil_unchanged");
		}

		// Sale-eligible barrels are the total minus the blocked subset. Removing one
		// therefore leaves the blocked count unchanged.
		cargo.m_iBarrels--;
		RemoveLastVehicleOilVisual(cargo);
		result.m_bAllowed = true;
		result.m_sReason = "sold";
		result.m_iBarrelsSold = 1;
		result.m_iCurrencyAwarded = CH_VehicleOilCargoPolicy.SALE_CURRENCY_PER_BARREL;
		result.m_iPlayerCurrency = profile.m_iEarnedCurrency;
		result.m_iVehicleBarrels = cargo.m_iBarrels;
		result.m_iVehicleBlockedBarrels = cargo.m_iBlockedFromSaleBarrels;
		CH_StructuredLog.Info("oil", "vehicle_barrel_sold", string.Format(
			"correlation_id=%1 base_id=%2 vehicle_id=%3 player_id=%4 identity_id=%5 barrels=1 currency_awarded=%6 currency_balance=%7 vehicle_barrels=%8 blocked_barrels=%9",
			correlationId, baseId, cargo.m_sVehicleId, playerId, identityId, result.m_iCurrencyAwarded,
			result.m_iPlayerCurrency, cargo.m_iBarrels, cargo.m_iBlockedFromSaleBarrels));
		return true;
	}

	protected bool EvaluateVehicleOilSale(string baseId, IEntity user, vector terminalPosition, out CH_OilSaleResult result)
	{
		result = new CH_OilSaleResult();
		result.m_sBaseId = baseId;
		if (!Replication.IsServer() || !m_pRegistry || !m_pProfileService || !user || baseId.IsEmpty())
			return DenyOilSale(result, "runtime_not_ready");

		CH_EFaction faction = ResolveEntityFaction(user);
		CH_StrategicBaseState state = m_pRegistry.Get(baseId);
		if (!state || state.m_eOwner != faction)
			return DenyOilSale(result, "home_fob_not_owned_by_player_faction");
		if (!IsOriginalHomeForFaction(baseId, faction))
			return DenyOilSale(result, "sell_only_at_original_faction_home_fob");
		if (!state.IsStabilized(GetWorldSeconds()))
			return DenyOilSale(result, "home_fob_not_stabilized");

		BaseVehicle vehicle = FindNearestOilTruck(terminalPosition, CH_VehicleOilCargoPolicy.VEHICLE_SEARCH_RADIUS);
		if (!vehicle)
			return DenyOilSale(result, "park_supported_supply_truck_within_15m");
		CH_VehicleOilCargoRecord cargo = GetOrCreateVehicleOilCargo(vehicle);
		if (!cargo)
			return DenyOilSale(result, "vehicle_oil_storage_unavailable");

		result.m_sVehicleId = cargo.m_sVehicleId;
		result.m_iVehicleBarrels = cargo.m_iBarrels;
		result.m_iVehicleBlockedBarrels = cargo.m_iBlockedFromSaleBarrels;
		if (cargo.m_iBarrels - cargo.m_iBlockedFromSaleBarrels <= 0)
			return DenyOilSale(result, "vehicle_has_no_sale_eligible_oil");

		int playerId;
		string identityId;
		string displayName;
		if (!ResolveStablePlayerIdentity(user, playerId, identityId, displayName))
			return DenyOilSale(result, "stable_player_identity_unavailable");

		result.m_bAllowed = true;
		result.m_sReason = "ready";
		return true;
	}

	protected bool DenyOilSale(notnull CH_OilSaleResult result, string reason)
	{
		result.m_bAllowed = false;
		result.m_sReason = reason;
		return false;
	}

	protected bool EvaluateVehicleOilTransfer(string baseId, IEntity user, vector terminalPosition, bool loadVehicle, out CH_VehicleOilTransferResult result)
	{
		result = new CH_VehicleOilTransferResult();
		result.m_sBaseId = baseId;
		result.m_iTransferred = CH_VehicleOilCargoPolicy.TRANSFER_BATCH_BARRELS;
		result.m_iVehicleCapacity = CH_VehicleOilCargoPolicy.CAPACITY_BARRELS;
		if (!Replication.IsServer() || !m_pRegistry || !user || baseId.IsEmpty())
			return DenyVehicleOilTransfer(result, "runtime_not_ready");

		CH_StrategicBaseState state = m_pRegistry.Get(baseId);
		CH_EFaction faction = ResolveEntityFaction(user);
		if (!state || state.m_eOwner != faction)
			return DenyVehicleOilTransfer(result, "base_not_owned_by_player_faction");
		if (!state.IsStabilized(GetWorldSeconds()))
			return DenyVehicleOilTransfer(result, "base_not_stabilized");
		if (loadVehicle && !state.m_pDefinition.m_bProducesOil && !state.m_bHasOilStorage)
			return DenyVehicleOilTransfer(result, "build_oil_storage_or_use_oil_producer");
		if (!loadVehicle && !state.m_bHasOilStorage)
			return DenyVehicleOilTransfer(result, "build_oil_storage_first");

		BaseVehicle vehicle = FindNearestOilTruck(terminalPosition, CH_VehicleOilCargoPolicy.VEHICLE_SEARCH_RADIUS);
		if (!vehicle)
			return DenyVehicleOilTransfer(result, "park_supported_supply_truck_within_15m");

		CH_VehicleOilCargoRecord cargo = GetOrCreateVehicleOilCargo(vehicle);
		if (!cargo)
			return DenyVehicleOilTransfer(result, "vehicle_oil_storage_unavailable");
		result.m_sVehicleId = cargo.m_sVehicleId;
		result.m_iVehicleBarrels = cargo.m_iBarrels;
		result.m_iVehicleCapacity = cargo.m_iCapacity;
		result.m_fBaseOil = state.m_fOilBarrels;

		if (loadVehicle)
		{
			if (state.m_fOilBarrels < CH_VehicleOilCargoPolicy.TRANSFER_BATCH_BARRELS)
				return DenyVehicleOilTransfer(result, "base_has_no_oil_barrels");
			if (cargo.m_iBarrels >= cargo.m_iCapacity)
				return DenyVehicleOilTransfer(result, "vehicle_oil_cargo_full_16_of_16");
		}
		else
		{
			if (cargo.m_iBarrels <= 0)
				return DenyVehicleOilTransfer(result, "vehicle_has_no_oil_barrels");
			if (state.m_fOilBarrels + CH_VehicleOilCargoPolicy.TRANSFER_BATCH_BARRELS > state.m_pDefinition.m_fOilCapacity)
				return DenyVehicleOilTransfer(result, "oil_storage_full");
		}

		result.m_bAllowed = true;
		result.m_sReason = "ready";
		return true;
	}

	protected CH_VehicleOilCargoRecord GetOrCreateVehicleOilCargo(notnull BaseVehicle vehicle)
	{
		if (!CH_VehicleOilCargoPolicy.IsSupportedSupplyTruck(vehicle))
			return null;

		string vehicleId = GetEntityIdentity(vehicle);
		if (vehicleId.IsEmpty())
			return null;

		CH_VehicleOilCargoRecord cargo = m_mVehicleOilCargo.Get(vehicleId);
		if (cargo)
			return cargo;

		cargo = new CH_VehicleOilCargoRecord();
		cargo.m_sVehicleId = vehicleId;
		cargo.m_pVehicle = vehicle;
		cargo.m_iCapacity = CH_VehicleOilCargoPolicy.CAPACITY_BARRELS;
		m_mVehicleOilCargo.Insert(vehicleId, cargo);
		CH_StructuredLog.Info("oil", "vehicle_oil_storage_registered", string.Format(
			"vehicle_id=%1 capacity=%2", vehicleId, cargo.m_iCapacity));
		return cargo;
	}

	protected BaseVehicle FindNearestOilTruck(vector position, float radius)
	{
		World world = GetGame().GetWorld();
		if (!world)
			return null;

		m_pNearestVehicle = null;
		m_vNearestVehicleQueryOrigin = position;
		m_fNearestVehicleDistanceSq = radius * radius;
		world.QueryEntitiesBySphere(position, radius, FindNearestOilTruckCandidate, null,
			EQueryEntitiesFlags.DYNAMIC | EQueryEntitiesFlags.WITH_OBJECT);
		return m_pNearestVehicle;
	}

	protected bool FindNearestOilTruckCandidate(IEntity entity)
	{
		BaseVehicle vehicle = BaseVehicle.Cast(entity);
		if (!vehicle || !CH_VehicleOilCargoPolicy.IsSupportedSupplyTruck(vehicle))
			return true;

		float distanceSq = vector.DistanceSq(vehicle.GetOrigin(), m_vNearestVehicleQueryOrigin);
		if (distanceSq <= m_fNearestVehicleDistanceSq)
		{
			m_fNearestVehicleDistanceSq = distanceSq;
			m_pNearestVehicle = vehicle;
		}
		return true;
	}

	protected bool SpawnVehicleOilVisual(notnull CH_VehicleOilCargoRecord cargo)
	{
		if (!cargo.m_pVehicle || cargo.m_pVehicle.IsDeleted())
			return false;

		Resource prefab = Resource.Load(VEHICLE_OIL_VISUAL);
		if (!prefab || !prefab.IsValid())
			return false;

		EntitySpawnParams spawnParams = new EntitySpawnParams();
		spawnParams.Parent = cargo.m_pVehicle;
		spawnParams.TransformMode = ETransformMode.LOCAL;
		Math3D.MatrixIdentity4(spawnParams.Transform);
		vector localOffset = CH_VehicleOilCargoPolicy.GetVisualOffset(cargo.m_pVehicle, cargo.m_iBarrels - 1);
		spawnParams.Transform[3] = localOffset;
		IEntity barrel = GetGame().SpawnEntityPrefab(prefab, GetGame().GetWorld(), spawnParams);
		if (!barrel)
			return false;

		CH_OilCargoVisualComponent attachment = CH_OilCargoVisualComponent.Cast(barrel.FindComponent(CH_OilCargoVisualComponent));
		if (!attachment || !attachment.ConfigureAttachment(cargo.m_pVehicle, localOffset))
		{
			SCR_EntityHelper.DeleteEntityAndChildren(barrel);
			CH_StructuredLog.Error("oil", "vehicle_barrel_attachment_failed", string.Format("vehicle_id=%1 slot=%2", cargo.m_sVehicleId, cargo.m_iBarrels));
			return false;
		}

		// This prefab is one render-only ScriptModel with physics type None. The
		// replicated attachment component reconstructs the same truck-local parent
		// relationship on every client and keeps the visual collisionless.
		DisableVehicleOilVisualPhysics(barrel);
		cargo.m_aVisualBarrels.Insert(barrel);
		return true;
	}

	protected void DisableVehicleOilVisualPhysics(IEntity entity)
	{
		if (!entity)
			return;

		Physics physics = entity.GetPhysics();
		if (physics)
			physics.Destroy();

		entity.SetFlags(EntityFlags.PROXY);
		entity.ClearFlags(EntityFlags.TRACEABLE);
		entity.ClearFlags(EntityFlags.ACTIVE);

		IEntity child = entity.GetChildren();
		while (child)
		{
			IEntity nextChild = child.GetSibling();
			DisableVehicleOilVisualPhysics(child);
			child = nextChild;
		}
	}

	protected void RemoveLastVehicleOilVisual(notnull CH_VehicleOilCargoRecord cargo)
	{
		int index = cargo.m_aVisualBarrels.Count() - 1;
		if (index < 0)
			return;
		IEntity barrel = cargo.m_aVisualBarrels[index];
		cargo.m_aVisualBarrels.RemoveOrdered(index);
		if (barrel && !barrel.IsDeleted())
			SCR_EntityHelper.DeleteEntityAndChildren(barrel);
	}

	protected bool DenyVehicleOilTransfer(notnull CH_VehicleOilTransferResult result, string reason)
	{
		result.m_bAllowed = false;
		result.m_sReason = reason;
		return false;
	}

	protected void PruneDestroyedVehicleOilCargo()
	{
		array<string> deletedVehicleIds = {};
		foreach (string vehicleId, CH_VehicleOilCargoRecord cargo : m_mVehicleOilCargo)
		{
			if (cargo && cargo.m_pVehicle && !cargo.m_pVehicle.IsDeleted())
				continue;
			if (cargo && cargo.m_iBarrels > 0)
				CH_StructuredLog.Info("oil", "destroyed_vehicle_oil_lost", string.Format("vehicle_id=%1 barrels=%2", vehicleId, cargo.m_iBarrels));
			deletedVehicleIds.Insert(vehicleId);
		}
		foreach (string deletedVehicleId : deletedVehicleIds)
			m_mVehicleOilCargo.Remove(deletedVehicleId);
	}

	bool CanCollectOil(string baseId, IEntity user, out string reason)
	{
		reason = "oil_pickup_unavailable";
		if (!m_pRegistry || !user)
			return false;

		CH_StrategicBaseState state = m_pRegistry.Get(baseId);
		CH_EFaction faction = ResolveEntityFaction(user);
		if (!state || (!state.m_pDefinition.m_bProducesOil && !state.m_bHasOilStorage))
		{
			reason = "build_oil_storage_or_use_oil_producer";
			return false;
		}
		if (state.m_eOwner != faction)
		{
			reason = "oil_site_not_owned";
			return false;
		}
		if (!state.IsStabilized(GetWorldSeconds()))
		{
			reason = "oil_site_not_stabilized";
			return false;
		}
		if (state.m_fOilBarrels < 1)
		{
			reason = "no_oil_ready";
			return false;
		}

		int playerId = GetPlayerId(user);
		if (playerId <= 0 || m_mCarriedOilByPlayer.Get(playerId) > 0)
		{
			reason = "already_carrying_oil";
			return false;
		}

		reason = "ready";
		return true;
	}

	bool TryCollectOil(string baseId, IEntity user)
	{
		if (!Replication.IsServer())
			return false;

		string reason;
		if (!CanCollectOil(baseId, user, reason))
			return false;

		int playerId = GetPlayerId(user);
		CH_OilTransaction transaction = new CH_OilTransaction();
		transaction.m_sTransactionId = string.Format("oil-pickup-%1-%2-%3", baseId, playerId, GetGame().GetWorld().GetWorldTime());
		transaction.m_sBaseId = baseId;
		transaction.m_fDeltaBarrels = -1;
		transaction.m_eReason = CH_EOilTransactionReason.BARREL_PICKUP;
		transaction.m_sActorIdentityId = playerId.ToString();
		if (!m_pOilLedger.Apply(m_pRegistry, transaction))
			return false;

		m_mCarriedOilByPlayer.Set(playerId, 1);
		int blockedCarried = ConsumeBlockedBaseOil(baseId, 1);
		m_mBlockedCarriedOilByPlayer.Set(playerId, blockedCarried);
		CH_StructuredLog.Info("oil", "barrel_collected", string.Format(
			"base_id=%1 player_id=%2 carried=1 blocked_from_sale=%3", baseId, playerId, blockedCarried));
		return true;
	}

	bool CanDepositOil(string baseId, IEntity user, out string reason)
	{
		reason = "oil_deposit_unavailable";
		if (!m_pRegistry || !user)
			return false;

		CH_StrategicBaseState state = m_pRegistry.Get(baseId);
		CH_EFaction faction = ResolveEntityFaction(user);
		if (!state || state.m_eOwner != faction)
		{
			reason = "base_not_owned_by_player_faction";
			return false;
		}
		if (!state.m_bHasOilStorage)
		{
			reason = "build_oil_storage_first";
			return false;
		}
		if (!state.IsStabilized(GetWorldSeconds()))
		{
			reason = "base_not_stabilized";
			return false;
		}

		int playerId = GetPlayerId(user);
		if (playerId <= 0 || m_mCarriedOilByPlayer.Get(playerId) <= 0)
		{
			reason = "not_carrying_oil";
			return false;
		}
		if (state.m_fOilBarrels >= state.m_pDefinition.m_fOilCapacity)
		{
			reason = "oil_storage_full";
			return false;
		}

		reason = "ready";
		return true;
	}

	bool TryDepositOil(string baseId, IEntity user)
	{
		if (!Replication.IsServer())
			return false;

		string reason;
		if (!CanDepositOil(baseId, user, reason))
			return false;

		int playerId = GetPlayerId(user);
		int carried = m_mCarriedOilByPlayer.Get(playerId);
		CH_OilTransaction transaction = new CH_OilTransaction();
		transaction.m_sTransactionId = string.Format("oil-deposit-%1-%2-%3", baseId, playerId, GetGame().GetWorld().GetWorldTime());
		transaction.m_sBaseId = baseId;
		transaction.m_fDeltaBarrels = carried;
		transaction.m_eReason = CH_EOilTransactionReason.BARREL_DEPOSIT;
		transaction.m_sActorIdentityId = playerId.ToString();
		if (!m_pOilLedger.Apply(m_pRegistry, transaction))
			return false;

		int blockedCarried = m_mBlockedCarriedOilByPlayer.Get(playerId);
		if (blockedCarried > 0)
			AddBlockedBaseOil(baseId, blockedCarried);
		m_mCarriedOilByPlayer.Set(playerId, 0);
		m_mBlockedCarriedOilByPlayer.Set(playerId, 0);
		CH_StructuredLog.Info("oil", "barrel_deposited", string.Format(
			"base_id=%1 player_id=%2 barrels=%3 blocked_from_sale=%4", baseId, playerId, carried, blockedCarried));
		return true;
	}

	protected void InitializeHomeOilProvenance()
	{
		array<string> homeIds = { "BLUFOR_HQ", "REDFOR_HQ", "FIA_BASE_04" };
		foreach (string baseId : homeIds)
		{
			CH_StrategicBaseState state = m_pRegistry.Get(baseId);
			if (state && state.m_fOilBarrels > 0)
				AddBlockedBaseOil(baseId, Math.Round(state.m_fOilBarrels));
		}
	}

	protected int ConsumeBlockedBaseOil(string baseId, int requestedBarrels)
	{
		if (requestedBarrels <= 0)
			return 0;
		int blocked = m_mBlockedOilByBase.Get(baseId);
		int consumed = Math.Min(blocked, requestedBarrels);
		m_mBlockedOilByBase.Set(baseId, blocked - consumed);
		return consumed;
	}

	protected void AddBlockedBaseOil(string baseId, int barrels)
	{
		if (baseId.IsEmpty() || barrels <= 0)
			return;
		m_mBlockedOilByBase.Set(baseId, m_mBlockedOilByBase.Get(baseId) + barrels);
	}

	protected bool IsOriginalHomeForFaction(string baseId, CH_EFaction faction)
	{
		if (faction == CH_EFaction.BLUFOR)
			return baseId == "BLUFOR_HQ";
		if (faction == CH_EFaction.REDFOR)
			return baseId == "REDFOR_HQ";
		if (faction == CH_EFaction.FIA)
			return baseId == "FIA_BASE_04";
		return false;
	}

	protected bool ResolveStablePlayerIdentity(IEntity user, out int playerId, out string identityId, out string displayName)
	{
		playerId = GetPlayerId(user);
		identityId = string.Empty;
		displayName = string.Empty;
		if (playerId <= 0 || !Replication.IsServer())
			return false;

		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (!playerManager)
			return false;
		identityId = SCR_PlayerIdentityUtils.GetPlayerIdentityId(playerId);
		displayName = playerManager.GetPlayerName(playerId);
		return !identityId.IsEmpty();
	}

	protected int GetPlayerId(IEntity user)
	{
		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (!playerManager)
			return 0;
		return playerManager.GetPlayerIdFromControlledEntity(user);
	}

	protected CH_EFaction ResolveEntityFaction(IEntity entity)
	{
		FactionAffiliationComponent factionComponent = FactionAffiliationComponent.Cast(entity.FindComponent(FactionAffiliationComponent));
		if (!factionComponent)
			return CH_EFaction.NONE;
		Faction faction = factionComponent.GetAffiliatedFaction();
		if (!faction)
			return CH_EFaction.NONE;
		string factionKey = faction.GetFactionKey();
		if (factionKey == CH_Factions.BLUFOR_KEY) return CH_EFaction.BLUFOR;
		if (factionKey == CH_Factions.REDFOR_KEY) return CH_EFaction.REDFOR;
		if (factionKey == CH_Factions.FIA_KEY) return CH_EFaction.FIA;
		return CH_EFaction.NONE;
	}

	void FillMetrics(notnull CH_PerformanceSnapshot snapshot)
	{
		if (m_pRegistry)
			snapshot.m_iActiveSectors = m_pRegistry.Count();
	}

	protected void StartInternal(notnull SCR_BaseGameMode gameMode)
	{
		m_pGameMode = gameMode;
		m_pRegistry = new CH_FrontlineRegistry();
		m_pProfileService = CH_ServerProfileService.GetInstance();
		m_pFiveMinuteWindow = new CH_RollingFloatWindow(300);
		m_pFifteenMinuteWindow = new CH_RollingFloatWindow(900);
		BuildVerticalSliceRegistry();
		InitializeHomeOilProvenance();
		m_bRunning = true;
		m_fPerformanceWarmupEndsAtSeconds = GetWorldSeconds() + 30;

		CH_StructuredLog.Info("runtime", "bootstrap_started", string.Format(
			"mode=standalone_oil_war conflict_dependency=false bases=%1 fia_bases=%2 blue_bases=%3 red_bases=%4",
			m_pRegistry.Count(), m_pRegistry.CountOwnedBy(CH_EFaction.FIA), m_pRegistry.CountOwnedBy(CH_EFaction.BLUFOR), m_pRegistry.CountOwnedBy(CH_EFaction.REDFOR)));
		CH_StructuredLog.Info("fia", "policy_loaded", "opening_oil=32 armor_cap=1 helicopter_cap=2 replacement_cutoff_after_both_fronts_advance=true");
		CH_StructuredLog.Info("performance", "sampling_warmup", "seconds=30 startup_frames_excluded_from_rolling_low=true");
		GetGame().GetCallqueue().CallLater(RuleTick, 5000, true);
		GetGame().GetCallqueue().CallLater(EconomyTick, 60000, true);
		GetGame().GetCallqueue().CallLater(SamplePerformance, 5000, true);
	}

	protected void StopInternal()
	{
		if (!m_bRunning)
			return;

		m_bRunning = false;
		GetGame().GetCallqueue().Remove(RuleTick);
		GetGame().GetCallqueue().Remove(EconomyTick);
		GetGame().GetCallqueue().Remove(SamplePerformance);
		foreach (string vehicleId, CH_VehicleOilCargoRecord cargo : m_mVehicleOilCargo)
		{
			if (!cargo)
				continue;
			while (cargo.m_aVisualBarrels.Count() > 0)
				RemoveLastVehicleOilVisual(cargo);
		}
		m_mVehicleOilCargo.Clear();
		m_mBlockedOilByBase.Clear();
		m_mBlockedCarriedOilByPlayer.Clear();
		CH_StructuredLog.Info("runtime", "standalone_stopped", string.Format("bound_sectors=%1 expected_sectors=%2", m_iBoundSectors, m_pRegistry.Count()));
	}

	protected void RuleTick()
	{
		if (!m_bRunning || m_bGameOver || !Replication.IsServer())
			return;

		EvaluateDomination();
	}

	// Economy production is intentionally batched once per minute. Capture and
	// domination rules still tick every five seconds, but routine supply/oil
	// ledger writes no longer flood the dedicated-server log.
	protected void EconomyTick()
	{
		if (!m_bRunning || m_bGameOver || !Replication.IsServer())
			return;
		PruneDestroyedVehicleOilCargo();

		array<ref CH_StrategicBaseState> states;
		m_pRegistry.GetAll(states);
		foreach (CH_StrategicBaseState state : states)
		{
			if (state.CanGenerateSupply())
			{
				float storedSupply;
				float storageCapacity;
				if (TryGetBaseSupply(state.m_pDefinition.m_sBaseId, storedSupply, storageCapacity))
				{
					float gain = Math.Min(state.m_pDefinition.m_fSupplyPerMinute, storageCapacity - storedSupply);
					if (gain > 0)
					{
						CH_SupplyTransaction transaction = new CH_SupplyTransaction();
						transaction.m_sTransactionId = string.Format("production-%1-%2", state.m_pDefinition.m_sBaseId, GetGame().GetWorld().GetWorldTime());
						transaction.m_sBaseId = state.m_pDefinition.m_sBaseId;
						transaction.m_fDelta = gain;
						transaction.m_eReason = CH_ESupplyTransactionReason.PRODUCTION;
						transaction.m_sActorIdentityId = "server";
						m_pSupplyLedger.Apply(m_pRegistry, transaction);
					}
				}
			}

			if (state.m_pDefinition.m_bProducesOil)
			{
				float oilGain = Math.Min(state.m_pDefinition.m_fOilBarrelsPerMinute, state.m_pDefinition.m_fOilCapacity - state.m_fOilBarrels);
				if (oilGain > 0)
				{
					CH_OilTransaction oilTransaction = new CH_OilTransaction();
					oilTransaction.m_sTransactionId = string.Format("oil-production-%1-%2", state.m_pDefinition.m_sBaseId, GetGame().GetWorld().GetWorldTime());
					oilTransaction.m_sBaseId = state.m_pDefinition.m_sBaseId;
					oilTransaction.m_fDeltaBarrels = oilGain;
					oilTransaction.m_eReason = CH_EOilTransactionReason.PRODUCTION;
					oilTransaction.m_sActorIdentityId = "server";
					m_pOilLedger.Apply(m_pRegistry, oilTransaction);
				}
			}
		}

		m_iEconomyMinutesElapsed++;
		if (m_iEconomyMinutesElapsed % 60 == 0)
			DeliverHourlyHomeOil();
		ProcessRadioRelayUpkeep();
		RefreshAllObjectiveMarkers();
	}

	// Base resource labels are refreshed with the existing one-minute economy
	// cadence. This keeps the displayed balances useful without adding another
	// high-frequency loop or replicating marker changes every frame.
	protected void RefreshAllObjectiveMarkers()
	{
		array<ref CH_StrategicBaseState> states;
		m_pRegistry.GetAll(states);
		foreach (CH_StrategicBaseState state : states)
		{
			if (!state || !state.m_pDefinition)
				continue;
			RefreshObjectiveMarker(state.m_pDefinition.m_sBaseId);
		}
	}

	protected void ProcessRadioRelayUpkeep()
	{
		array<ref CH_StrategicBaseState> states;
		m_pRegistry.GetAll(states);
		foreach (CH_StrategicBaseState state : states)
		{
			if (!state.m_bHasRadioRelay)
				continue;
			if (state.m_bRadioRelayOnline && m_iEconomyMinutesElapsed < state.m_iRadioRelayNextUpkeepMinute)
				continue;

			if (FundRadioRelayForHour(state, "server", "automatic"))
				continue;

			bool wasOnline = state.m_bRadioRelayOnline;
			state.SetRadioRelayOnline(false, m_iEconomyMinutesElapsed + 1);
			if (wasOnline)
			{
				RefreshObjectiveMarker(state.m_pDefinition.m_sBaseId);
				CH_StructuredLog.Info("radio", "relay_offline", string.Format(
					"base_id=%1 faction=%2 reason=oil_unavailable required_oil=%3 next_retry_minutes=1",
					state.m_pDefinition.m_sBaseId, CH_Factions.ToLogString(state.m_eOwner), CH_RadioRelayPolicy.HOURLY_OIL_COST));
			}
		}
	}

	protected void DeliverHourlyHomeOil()
	{
		int usBarrels = DeliverOilToOwnedHome("BLUFOR_HQ", CH_EFaction.BLUFOR, 32);
		int ussrBarrels = DeliverOilToOwnedHome("REDFOR_HQ", CH_EFaction.REDFOR, 32);
		int fiaBarrels = DeliverOilToOwnedHome("FIA_BASE_04", CH_EFaction.FIA, 32);
		CH_StructuredLog.Info("oil", "home_delivery_cycle", string.Format(
			"hour=%1 us=%2 ussr=%3 fia=%4", m_iEconomyMinutesElapsed / 60, usBarrels, ussrBarrels, fiaBarrels));

		CH_FrontlineGameModeComponent adapter = CH_FrontlineGameModeComponent.Cast(m_pGameMode.FindComponent(CH_FrontlineGameModeComponent));
		if (adapter)
			adapter.BroadcastHomeOilDelivery(usBarrels, ussrBarrels, fiaBarrels);
	}

	protected int DeliverOilToOwnedHome(string baseId, CH_EFaction expectedOwner, int requestedBarrels)
	{
		CH_StrategicBaseState state = m_pRegistry.Get(baseId);
		if (!state || state.m_eOwner != expectedOwner)
		{
			CH_StructuredLog.Info("oil", "home_delivery_skipped", string.Format(
				"base_id=%1 expected_owner=%2 reason=home_not_owned", baseId, CH_Factions.ToLogString(expectedOwner)));
			return 0;
		}

		float oilGain = Math.Min(requestedBarrels, state.m_pDefinition.m_fOilCapacity - state.m_fOilBarrels);
		if (oilGain <= 0)
		{
			CH_StructuredLog.Info("oil", "home_delivery_skipped", string.Format("base_id=%1 reason=storage_full", baseId));
			return 0;
		}

		CH_OilTransaction transaction = new CH_OilTransaction();
		transaction.m_sTransactionId = string.Format("home-delivery-%1-%2", baseId, m_iEconomyMinutesElapsed);
		transaction.m_sBaseId = baseId;
		transaction.m_fDeltaBarrels = oilGain;
		transaction.m_eReason = CH_EOilTransactionReason.HOME_DELIVERY;
		transaction.m_sActorIdentityId = "server";
		if (!m_pOilLedger.Apply(m_pRegistry, transaction))
			return 0;
		AddBlockedBaseOil(baseId, Math.Round(oilGain));
		return oilGain;
	}

	protected void EvaluateDomination()
	{
		if (HasActiveCaptureProgress())
		{
			ResetDominationCandidate();
			return;
		}

		CH_EFaction candidate = CH_EFaction.NONE;
		if (m_pRegistry.OwnsAll(CH_EFaction.BLUFOR))
			candidate = CH_EFaction.BLUFOR;
		else if (m_pRegistry.OwnsAll(CH_EFaction.REDFOR))
			candidate = CH_EFaction.REDFOR;

		if (candidate == CH_EFaction.NONE)
		{
			ResetDominationCandidate();
			return;
		}

		float nowSeconds = GetWorldSeconds();
		if (candidate != m_eDominationCandidate)
		{
			m_eDominationCandidate = candidate;
			m_fDominationStartedAt = nowSeconds;
			CH_StructuredLog.Info("frontline", "domination_hold_started", string.Format("faction=%1 hold_seconds=600", CH_Factions.ToLogString(candidate)));
			return;
		}

		if (nowSeconds - m_fDominationStartedAt >= 600)
		{
			m_bGameOver = true;
			CH_StructuredLog.Info("frontline", "total_domination", string.Format("winner=%1 bases=%2", CH_Factions.ToLogString(candidate), m_pRegistry.Count()));
			EndDomination(candidate);
		}
	}

	protected void EndDomination(CH_EFaction winner)
	{
		if (!m_pGameMode)
			return;

		string factionKey;
		if (winner == CH_EFaction.BLUFOR)
			factionKey = CH_Factions.BLUFOR_KEY;
		else if (winner == CH_EFaction.REDFOR)
			factionKey = CH_Factions.REDFOR_KEY;
		else
			return;

		FactionManager factionManager = GetGame().GetFactionManager();
		if (!factionManager)
		{
			CH_StructuredLog.Error("frontline", "domination_end_failed", "reason=faction_manager_missing");
			return;
		}

		Faction winningFaction = factionManager.GetFactionByKey(factionKey);
		if (!winningFaction)
		{
			CH_StructuredLog.Error("frontline", "domination_end_failed", string.Format("reason=faction_missing key=%1", factionKey));
			return;
		}

		int winnerFactionId = factionManager.GetFactionIndex(winningFaction);
		m_pGameMode.EndGameMode(SCR_GameModeEndData.CreateSimple(EGameOverTypes.ENDREASON_SCORELIMIT, -1, winnerFactionId));
	}

	protected void ResetDominationCandidate()
	{
		if (m_eDominationCandidate != CH_EFaction.NONE)
			CH_StructuredLog.Info("frontline", "domination_hold_cancelled", string.Format("faction=%1", CH_Factions.ToLogString(m_eDominationCandidate)));
		m_eDominationCandidate = CH_EFaction.NONE;
		m_fDominationStartedAt = -1;
	}

	protected bool HasActiveCaptureProgress()
	{
		foreach (string baseId, CH_CaptureProgressState progress : m_mCaptureProgress)
		{
			if (progress.m_bContested || progress.m_eCapturingFaction != CH_EFaction.NONE || progress.m_fProgress01 > 0)
				return true;
		}
		return false;
	}

	protected CH_CaptureProgressState GetOrCreateCaptureProgress(string baseId)
	{
		CH_CaptureProgressState state = m_mCaptureProgress.Get(baseId);
		if (state)
			return state;
		state = new CH_CaptureProgressState(baseId);
		m_mCaptureProgress.Insert(baseId, state);
		return state;
	}

	protected void SamplePerformance()
	{
		if (!m_bRunning || !Replication.IsServer())
			return;

		float nowSeconds = GetWorldSeconds();
		if (nowSeconds < m_fPerformanceWarmupEndsAtSeconds)
			return;

		float fps = System.GetFPS();
		m_pFiveMinuteWindow.Insert(nowSeconds, fps);
		m_pFifteenMinuteWindow.Insert(nowSeconds, fps);
		m_fSessionFpsSum += fps;
		m_iSessionSampleCount++;
		if (m_iSessionSampleCount % 12 != 0)
			return;

		int players = -1;
		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (playerManager)
			players = playerManager.GetPlayerCount();

		int activeAi = -1;
		int activeGroups = -1;
		AIWorld aiWorld = GetGame().GetAIWorld();
		if (aiWorld)
		{
			activeAi = aiWorld.GetCurrentNumOfActiveAIs();
			activeGroups = aiWorld.GetActiveGroupIntendedCount();
		}

		CH_StructuredLog.Info("performance", "health", string.Format(
			"fps_current=%1 fps_5m=%2 fps_15m=%3 fps_session=%4 fps_15m_low=%5 players=%6 ai=%7 groups=%8 sectors=%9",
			fps, m_pFiveMinuteWindow.Average(), m_pFifteenMinuteWindow.Average(), m_fSessionFpsSum / m_iSessionSampleCount,
			m_pFifteenMinuteWindow.Minimum(), players, activeAi, activeGroups, m_pRegistry.Count()));
	}

	protected float GetWorldSeconds()
	{
		World world = GetGame().GetWorld();
		if (!world)
			return 0;
		return world.GetWorldTime() * 0.001;
	}

	protected void BuildVerticalSliceRegistry()
	{
		CH_StrategicBaseDefinition blueHq = CreateBase("BLUFOR_HQ", "1 US LAMENTIN COASTAL HQ", CH_EBaseRole.BLUFOR_HOME_HQ, CH_EFaction.BLUFOR, CH_EStrategicSiteType.PORT);
		CH_StrategicBaseDefinition usLeMoule = CreateBase("FIA_BASE_01", "2 US ROUTE 1 - LE MOULE", CH_EBaseRole.FORWARD, CH_EFaction.FIA, CH_EStrategicSiteType.SUPPLY_DEPOT);
		CH_StrategicBaseDefinition usMorton = CreateBase("FIA_US_ROUTE_02", "3 US ROUTE 2 - MORTON WEST", CH_EBaseRole.FORWARD, CH_EFaction.FIA, CH_EStrategicSiteType.RADIO_TOWER);
		CH_StrategicBaseDefinition redNorth = CreateBase("FIA_RED_ROUTE_01", "4 USSR ROUTE 1 - SAINT-PIERRE NORTH", CH_EBaseRole.FORWARD, CH_EFaction.FIA, CH_EStrategicSiteType.SUPPLY_DEPOT);
		CH_StrategicBaseDefinition redMorton = CreateBase("FIA_RED_ROUTE_02", "5 USSR ROUTE 2 - MORTON EAST", CH_EBaseRole.FORWARD, CH_EFaction.FIA, CH_EStrategicSiteType.RADIO_TOWER);
		CH_StrategicBaseDefinition highway = CreateBase("FIA_BASE_02", "6 HIGHWAY CONTROL - MORTON JUNCTION", CH_EBaseRole.FORWARD, CH_EFaction.FIA, CH_EStrategicSiteType.FACTORY);
		CH_StrategicBaseDefinition oil = CreateBase("FIA_BASE_03", "7 CHOTAIN OIL REFINERY", CH_EBaseRole.FORWARD, CH_EFaction.FIA, CH_EStrategicSiteType.ARMOR_YARD);
		CH_StrategicBaseDefinition montignac = CreateBase("FIA_MAIN_ROUTE_01", "8 MONTIGNAC HIGHWAY", CH_EBaseRole.FORWARD, CH_EFaction.FIA, CH_EStrategicSiteType.ARMORY);
		CH_StrategicBaseDefinition airport = CreateBase("FIA_BASE_04", "9 COE AIRPORT MAIN BASE", CH_EBaseRole.FORWARD, CH_EFaction.FIA, CH_EStrategicSiteType.AIRFIELD);
		CH_StrategicBaseDefinition entreDeux = CreateBase("FIA_EAST_01", "10 ENTRE-DEUX EAST OUTLIER", CH_EBaseRole.FORWARD, CH_EFaction.FIA, CH_EStrategicSiteType.SUPPLY_DEPOT);
		CH_StrategicBaseDefinition provins = CreateBase("FIA_EAST_02", "11 PROVINS EAST OUTLIER", CH_EBaseRole.FORWARD, CH_EFaction.FIA, CH_EStrategicSiteType.RADIO_TOWER);
		CH_StrategicBaseDefinition redHq = CreateBase("REDFOR_HQ", "12 USSR SAINT-PIERRE COASTAL HQ", CH_EBaseRole.REDFOR_HOME_HQ, CH_EFaction.REDFOR, CH_EStrategicSiteType.PORT);

		// Exactly seven buildable relay sites. At 7.5 km each, their overlapping
		// footprint covers 99%+ of the operational mainland when all are online.
		blueHq.m_bAllowsRadioRelay = true;
		redHq.m_bAllowsRadioRelay = true;
		highway.m_bAllowsRadioRelay = true;
		oil.m_bAllowsRadioRelay = true;
		montignac.m_bAllowsRadioRelay = true;
		airport.m_bAllowsRadioRelay = true;
		provins.m_bAllowsRadioRelay = true;

		ConfigureSupplyTier(blueHq, 10000, 9000, 500);
		ConfigureSupplyTier(redHq, 10000, 9000, 500);
		ConfigureSupplyTier(usLeMoule, 3000, 2200, 100);
		ConfigureSupplyTier(usMorton, 2400, 1700, 75);
		ConfigureSupplyTier(redNorth, 3000, 2200, 100);
		ConfigureSupplyTier(redMorton, 2400, 1700, 75);
		ConfigureSupplyTier(highway, 4000, 3000, 175);
		ConfigureSupplyTier(oil, 4500, 3400, 200);
		ConfigureSupplyTier(montignac, 3000, 2200, 100);
		ConfigureSupplyTier(airport, 9000, 7000, 450);
		ConfigureSupplyTier(entreDeux, 2400, 1700, 75);
		ConfigureSupplyTier(provins, 2400, 1700, 75);
		oil.m_bProducesOil = true;
		oil.m_fInitialOilBarrels = 20;
		airport.m_fInitialOilBarrels = 32;

		// Each conventional faction follows its own highway lane into Morton.
		// Highway Control then unlocks the oil-to-airport highway and optional
		// eastern FIA outliers.  Outliers never block the main advance.
		Connect(blueHq, usLeMoule);
		Connect(usLeMoule, usMorton);
		Connect(usMorton, highway);
		Connect(redHq, redNorth);
		Connect(redNorth, redMorton);
		Connect(redMorton, highway);
		Connect(highway, oil);
		Connect(oil, montignac);
		Connect(montignac, airport);
		Connect(highway, entreDeux);
		Connect(highway, provins);

		m_pRegistry.Register(blueHq);
		m_pRegistry.Register(usLeMoule);
		m_pRegistry.Register(usMorton);
		m_pRegistry.Register(redNorth);
		m_pRegistry.Register(redMorton);
		m_pRegistry.Register(highway);
		m_pRegistry.Register(oil);
		m_pRegistry.Register(montignac);
		m_pRegistry.Register(airport);
		m_pRegistry.Register(entreDeux);
		m_pRegistry.Register(provins);
		m_pRegistry.Register(redHq);
	}

	protected void ConfigureSupplyTier(notnull CH_StrategicBaseDefinition definition, float capacity, float initialSupply, float supplyPerMinute)
	{
		definition.m_fSupplyCapacity = capacity;
		definition.m_fInitialSupply = initialSupply;
		definition.m_fSupplyPerMinute = supplyPerMinute;
	}

	protected CH_StrategicBaseDefinition CreateBase(string baseId, string displayName, CH_EBaseRole role, CH_EFaction owner, CH_EStrategicSiteType siteType)
	{
		CH_StrategicBaseDefinition definition = new CH_StrategicBaseDefinition(baseId, displayName, role, owner);
		definition.m_eStrategicSiteType = siteType;
		return definition;
	}

	protected void Connect(notnull CH_StrategicBaseDefinition first, notnull CH_StrategicBaseDefinition second)
	{
		first.AddNeighbour(second.m_sBaseId);
		second.AddNeighbour(first.m_sBaseId);
	}
}
