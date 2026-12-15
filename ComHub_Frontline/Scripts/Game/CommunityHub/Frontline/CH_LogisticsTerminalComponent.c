[ComponentEditorProps(category: "Community Hub/Frontline", description: "Server-authoritative construction request terminal for an owned strategic base.")]
class CH_LogisticsTerminalComponentClass : ScriptComponentClass
{
}

class CH_LogisticsTerminalComponent : ScriptComponent
{
	protected string m_sBaseId;

	void Configure(string baseId)
	{
		if (!Replication.IsServer() || baseId.IsEmpty())
			return;

		m_sBaseId = baseId;
		CH_StructuredLog.Info("construction", "terminal_configured", string.Format("base_id=%1 position=%2", m_sBaseId, GetOwner().GetOrigin()));
	}

	string GetBaseId()
	{
		return m_sBaseId;
	}

	bool CanBuildFor(IEntity user, CH_EFacilityType facilityType, out string reason)
	{
		reason = "server_check_pending";
		if (!user)
			return false;

		// The authoritative availability check is performed after the action is
		// forwarded to the server. Clients do not own the base-state registry or
		// the terminal's server-assigned base ID, so they must not reject the
		// action before CheckOnServerFirstScript can perform the real validation.
		if (!Replication.IsServer())
			return true;

		reason = "terminal_not_ready";
		if (m_sBaseId.IsEmpty())
			return false;

		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		if (!runtime)
			return false;

		CH_EFaction faction = ResolveFaction(user);
		CH_FacilityBuildResult result = runtime.EvaluateFacilityBuild(m_sBaseId, facilityType, faction);
		reason = result.m_sReason;
		return result.m_bAllowed;
	}

	bool RequestBuild(IEntity user, CH_EFacilityType facilityType)
	{
		if (!Replication.IsServer() || !user || m_sBaseId.IsEmpty())
			return false;

		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		if (!runtime)
			return false;

		CH_FacilityBuildResult result;
		CH_EFaction faction = ResolveFaction(user);
		bool built = runtime.TryBuildFacility(m_sBaseId, facilityType, faction, GetOwner().GetOrigin(), "player", result);
		if (!built)
			CH_StructuredLog.Info("construction", "facility_build_denied", string.Format("base_id=%1 facility=%2 faction=%3 reason=%4", m_sBaseId, facilityType, CH_Factions.ToLogString(faction), result.m_sReason));
		return built;
	}

	bool CanServiceRadioRelay(IEntity user, out string reason)
	{
		if (!Replication.IsServer())
		{
			reason = "server_check_pending";
			return true;
		}

		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		return runtime && runtime.CanServiceRadioRelay(m_sBaseId, ResolveFaction(user), reason);
	}

	bool ServiceRadioRelay(IEntity user)
	{
		if (!Replication.IsServer() || !user || m_sBaseId.IsEmpty())
			return false;

		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		if (!runtime)
			return false;

		string reason;
		int playerId = GetPlayerId(user);
		bool serviced = runtime.TryServiceRadioRelay(m_sBaseId, ResolveFaction(user), playerId.ToString(), reason);
		if (serviced)
			Rpc(RpcDo_ShowTerminalMessage, playerId, "Radio relay is online and paid for 60 minutes.", "RADIO RELAY ONLINE");
		else
			CH_StructuredLog.Info("radio", "relay_service_denied", string.Format("base_id=%1 player_id=%2 reason=%3", m_sBaseId, playerId, reason));
		return serviced;
	}

	void RequestBaseEconomyStatus(IEntity user)
	{
		if (!Replication.IsServer() || !user || m_sBaseId.IsEmpty())
			return;

		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		CH_BaseEconomyStatus status;
		if (runtime)
			status = runtime.GetBaseEconomyStatus(m_sBaseId);
		if (!status)
			return;

		string relayText = "Relay: this is not one of the seven approved relay sites.";
		if (status.m_bRelaySite && !status.m_bRelayBuilt)
			relayText = "Relay: approved site, not built. Build cost 300 supplies plus 1 oil for its first hour.";
		else if (status.m_bRelayBuilt && status.m_bRelayOnline)
			relayText = string.Format("Relay: ONLINE, next 1-oil upkeep in %1 minute(s).", status.m_iRelayMinutesUntilUpkeep);
		else if (status.m_bRelayBuilt)
			relayText = "Relay: OFFLINE. Add oil here, then use Restart / Prepay Radio Relay.";

		string message = string.Format("Vanilla supply storage: %1 / %2\nOil: %3 / %4\n%5", status.m_fSupply, status.m_fSupplyCapacity, status.m_fOil, status.m_fOilCapacity, relayText);
		Rpc(RpcDo_ShowTerminalMessage, GetPlayerId(user), message, status.m_sBaseName);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_ShowTerminalMessage(int recipientPlayerId, string message, string title)
	{
		if (recipientPlayerId != SCR_PlayerController.GetLocalPlayerId())
			return;
		SCR_HintManagerComponent.ShowCustomHint(message, title, 12, false);
	}

	bool CanCollectOil(IEntity user, out string reason)
	{
		if (!Replication.IsServer())
		{
			reason = "server_check_pending";
			return true;
		}

		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		return runtime && runtime.CanCollectOil(m_sBaseId, user, reason);
	}

	bool CollectOil(IEntity user)
	{
		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		return Replication.IsServer() && runtime && runtime.TryCollectOil(m_sBaseId, user);
	}

	bool CanDepositOil(IEntity user, out string reason)
	{
		if (!Replication.IsServer())
		{
			reason = "server_check_pending";
			return true;
		}

		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		return runtime && runtime.CanDepositOil(m_sBaseId, user, reason);
	}

	bool DepositOil(IEntity user)
	{
		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		return Replication.IsServer() && runtime && runtime.TryDepositOil(m_sBaseId, user);
	}

	bool CanLoadVehicleOil(IEntity user, out string reason)
	{
		if (!Replication.IsServer())
		{
			reason = "server_check_pending";
			return true;
		}

		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		CH_VehicleOilTransferResult result;
		bool allowed = runtime && runtime.CanLoadVehicleOil(m_sBaseId, user, GetOwner().GetOrigin(), result);
		if (result) reason = result.m_sReason;
		else reason = "runtime_not_ready";
		return allowed;
	}

	bool LoadVehicleOil(IEntity user)
	{
		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		CH_VehicleOilTransferResult result;
		bool loaded = Replication.IsServer() && runtime && runtime.TryLoadVehicleOil(m_sBaseId, user, GetOwner().GetOrigin(), result);
		int playerId = GetPlayerId(user);
		if (loaded)
		{
			Rpc(RpcDo_ShowTerminalMessage, playerId, string.Format(
				"Loaded 1 oil barrel. Truck: %1 / %2. Base oil: %3.", result.m_iVehicleBarrels, result.m_iVehicleCapacity, result.m_fBaseOil), "OIL CARGO LOADED");
		}
		else
		{
			string reason = "runtime_not_ready";
			if (result) reason = result.m_sReason;
			CH_StructuredLog.Info("oil", "vehicle_barrel_load_denied", string.Format("base_id=%1 player_id=%2 reason=%3", m_sBaseId, playerId, reason));
		}
		return loaded;
	}

	bool CanUnloadVehicleOil(IEntity user, out string reason)
	{
		if (!Replication.IsServer())
		{
			reason = "server_check_pending";
			return true;
		}

		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		CH_VehicleOilTransferResult result;
		bool allowed = runtime && runtime.CanUnloadVehicleOil(m_sBaseId, user, GetOwner().GetOrigin(), result);
		if (result) reason = result.m_sReason;
		else reason = "runtime_not_ready";
		return allowed;
	}

	bool UnloadVehicleOil(IEntity user)
	{
		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		CH_VehicleOilTransferResult result;
		bool unloaded = Replication.IsServer() && runtime && runtime.TryUnloadVehicleOil(m_sBaseId, user, GetOwner().GetOrigin(), result);
		int playerId = GetPlayerId(user);
		if (unloaded)
		{
			Rpc(RpcDo_ShowTerminalMessage, playerId, string.Format(
				"Unloaded 1 oil barrel. Truck: %1 / %2. Base oil: %3.", result.m_iVehicleBarrels, result.m_iVehicleCapacity, result.m_fBaseOil), "OIL CARGO UNLOADED");
		}
		else
		{
			string reason = "runtime_not_ready";
			if (result) reason = result.m_sReason;
			CH_StructuredLog.Info("oil", "vehicle_barrel_unload_denied", string.Format("base_id=%1 player_id=%2 reason=%3", m_sBaseId, playerId, reason));
		}
		return unloaded;
	}

	bool CanSellVehicleOil(IEntity user, out string reason)
	{
		if (!Replication.IsServer())
		{
			reason = "server_check_pending";
			return true;
		}

		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		CH_OilSaleResult result;
		bool allowed = runtime && runtime.CanSellVehicleOil(m_sBaseId, user, GetOwner().GetOrigin(), result);
		if (result) reason = result.m_sReason;
		else reason = "runtime_not_ready";
		return allowed;
	}

	bool SellVehicleOil(IEntity user)
	{
		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		CH_OilSaleResult result;
		bool sold = Replication.IsServer() && runtime && runtime.TrySellVehicleOil(m_sBaseId, user, GetOwner().GetOrigin(), result);
		int playerId = GetPlayerId(user);
		if (sold)
		{
			Rpc(RpcDo_ShowTerminalMessage, playerId, string.Format(
				"Sold 1 transported oil barrel for %1 credits. Wallet: %2. Truck: %3 barrel(s).",
				result.m_iCurrencyAwarded, result.m_iPlayerCurrency, result.m_iVehicleBarrels), "OIL SOLD");
		}
		else
		{
			string reason = "runtime_not_ready";
			if (result) reason = result.m_sReason;
			CH_StructuredLog.Info("oil", "vehicle_barrel_sale_denied", string.Format(
				"base_id=%1 player_id=%2 reason=%3", m_sBaseId, playerId, reason));
		}
		return sold;
	}

	bool CanLoadVehicleSupplies(IEntity user, out string reason)
	{
		if (!Replication.IsServer())
		{
			reason = "server_check_pending";
			return true;
		}

		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		CH_VehicleSupplyTransferResult result;
		bool allowed = runtime && runtime.CanLoadVehicleSupplies(m_sBaseId, user, GetOwner().GetOrigin(), result);
		if (result) reason = result.m_sReason;
		else reason = "runtime_not_ready";
		return allowed;
	}

	bool LoadVehicleSupplies(IEntity user)
	{
		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		CH_VehicleSupplyTransferResult result;
		bool loaded = Replication.IsServer() && runtime && runtime.TryLoadVehicleSupplies(m_sBaseId, user, GetOwner().GetOrigin(), result);
		if (!loaded)
		{
			string reason = "runtime_not_ready";
			if (result) reason = result.m_sReason;
			CH_StructuredLog.Info("logistics", "vehicle_supply_load_denied", string.Format("base_id=%1 reason=%2", m_sBaseId, reason));
		}
		return loaded;
	}

	bool CanUnloadVehicleSupplies(IEntity user, out string reason)
	{
		if (!Replication.IsServer())
		{
			reason = "server_check_pending";
			return true;
		}

		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		CH_VehicleSupplyTransferResult result;
		bool allowed = runtime && runtime.CanUnloadVehicleSupplies(m_sBaseId, user, GetOwner().GetOrigin(), result);
		if (result) reason = result.m_sReason;
		else reason = "runtime_not_ready";
		return allowed;
	}

	bool UnloadVehicleSupplies(IEntity user)
	{
		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		CH_VehicleSupplyTransferResult result;
		bool unloaded = Replication.IsServer() && runtime && runtime.TryUnloadVehicleSupplies(m_sBaseId, user, GetOwner().GetOrigin(), result);
		if (!unloaded)
		{
			string reason = "runtime_not_ready";
			if (result) reason = result.m_sReason;
			CH_StructuredLog.Info("logistics", "vehicle_supply_unload_denied", string.Format("base_id=%1 reason=%2", m_sBaseId, reason));
		}
		return unloaded;
	}

	bool CanRequestVehicle(IEntity user, CH_EAssetCategory category, out string reason)
	{
		reason = "server_check_pending";
		if (!user)
			return false;
		if (!Replication.IsServer())
			return true;
		if (m_sBaseId.IsEmpty())
		{
			reason = "terminal_not_ready";
			return false;
		}

		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		if (!runtime)
		{
			reason = "runtime_not_ready";
			return false;
		}

		CH_VehicleRequestResult result = runtime.EvaluateVehicleRequest(m_sBaseId, category, ResolveFaction(user), GetOwner().GetOrigin());
		reason = result.m_sReason;
		return result.m_bAllowed;
	}

	bool RequestVehicle(IEntity user, CH_EAssetCategory category)
	{
		if (!Replication.IsServer() || !user || m_sBaseId.IsEmpty())
			return false;

		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		CH_VehicleRequestResult result;
		bool requested = runtime && runtime.TryRequestVehicle(m_sBaseId, category, ResolveFaction(user), GetOwner().GetOrigin(), user, result);
		if (!requested)
		{
			string reason = "runtime_not_ready";
			if (result) reason = result.m_sReason;
			CH_StructuredLog.Info("logistics", "vehicle_request_denied", string.Format(
				"base_id=%1 category=%2 reason=%3", m_sBaseId, typename.EnumToString(CH_EAssetCategory, category), reason));
		}
		return requested;
	}

	protected CH_EFaction ResolveFaction(IEntity entity)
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

	protected int GetPlayerId(IEntity user)
	{
		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (!playerManager)
			return 0;
		return playerManager.GetPlayerIdFromControlledEntity(user);
	}
}
