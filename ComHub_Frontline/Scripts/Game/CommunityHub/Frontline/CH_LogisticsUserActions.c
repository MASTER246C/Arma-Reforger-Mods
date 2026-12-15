class CH_BuildFacilityUserAction : ScriptedUserAction
{
	protected CH_EFacilityType GetFacilityType()
	{
		return CH_EFacilityType.ARSENAL;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		CH_LogisticsTerminalComponent terminal = CH_LogisticsTerminalComponent.Cast(pOwnerEntity.FindComponent(CH_LogisticsTerminalComponent));
		if (terminal)
			terminal.RequestBuild(pUserEntity, GetFacilityType());
	}

	override bool CanBeShownScript(IEntity user)
	{
		return true;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		IEntity owner = GetOwner();
		if (!owner)
			return false;

		CH_LogisticsTerminalComponent terminal = CH_LogisticsTerminalComponent.Cast(owner.FindComponent(CH_LogisticsTerminalComponent));
		if (!terminal)
			return false;

		string reason;
		bool allowed = terminal.CanBuildFor(user, GetFacilityType(), reason);
		if (!allowed)
			SetCannotPerformReason(reason);
		return allowed;
	}

	override bool HasLocalEffectOnlyScript()
	{
		return false;
	}

	override bool CanBroadcastScript()
	{
		return false;
	}

	override bool CheckOnServerFirstScript()
	{
		return true;
	}
}

class CH_BuildArsenalUserAction : CH_BuildFacilityUserAction
{
	override protected CH_EFacilityType GetFacilityType()
	{
		return CH_EFacilityType.ARSENAL;
	}
}

class CH_BuildHelipadUserAction : CH_BuildFacilityUserAction
{
	override protected CH_EFacilityType GetFacilityType()
	{
		return CH_EFacilityType.HELIPAD;
	}
}

class CH_BuildRepairWorkshopUserAction : CH_BuildFacilityUserAction
{
	override protected CH_EFacilityType GetFacilityType()
	{
		return CH_EFacilityType.REPAIR_WORKSHOP;
	}
}

class CH_BuildOilStorageUserAction : CH_BuildFacilityUserAction
{
	override protected CH_EFacilityType GetFacilityType()
	{
		return CH_EFacilityType.OIL_STORAGE;
	}
}

class CH_BuildRadioRelayUserAction : CH_BuildFacilityUserAction
{
	override protected CH_EFacilityType GetFacilityType()
	{
		return CH_EFacilityType.RADIO_RELAY;
	}
}

class CH_ServiceRadioRelayUserAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		CH_LogisticsTerminalComponent terminal = CH_LogisticsTerminalComponent.Cast(pOwnerEntity.FindComponent(CH_LogisticsTerminalComponent));
		if (terminal)
			terminal.ServiceRadioRelay(pUserEntity);
	}

	override bool CanBeShownScript(IEntity user) { return true; }
	override bool CanBePerformedScript(IEntity user)
	{
		IEntity owner = GetOwner();
		CH_LogisticsTerminalComponent terminal;
		if (owner) terminal = CH_LogisticsTerminalComponent.Cast(owner.FindComponent(CH_LogisticsTerminalComponent));
		if (!terminal) return false;
		string reason;
		bool allowed = terminal.CanServiceRadioRelay(user, reason);
		if (!allowed) SetCannotPerformReason(reason);
		return allowed;
	}
	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }
	override bool CheckOnServerFirstScript() { return true; }
}

class CH_ShowBaseEconomyStatusUserAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		CH_LogisticsTerminalComponent terminal = CH_LogisticsTerminalComponent.Cast(pOwnerEntity.FindComponent(CH_LogisticsTerminalComponent));
		if (terminal)
			terminal.RequestBaseEconomyStatus(pUserEntity);
	}

	override bool CanBeShownScript(IEntity user) { return true; }
	override bool CanBePerformedScript(IEntity user) { return true; }
	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }
	override bool CheckOnServerFirstScript() { return true; }
}

class CH_CollectOilBarrelUserAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		CH_LogisticsTerminalComponent terminal = CH_LogisticsTerminalComponent.Cast(pOwnerEntity.FindComponent(CH_LogisticsTerminalComponent));
		if (terminal)
			terminal.CollectOil(pUserEntity);
	}

	override bool CanBeShownScript(IEntity user) { return true; }
	override bool CanBePerformedScript(IEntity user)
	{
		IEntity owner = GetOwner();
		CH_LogisticsTerminalComponent terminal;
		if (owner) terminal = CH_LogisticsTerminalComponent.Cast(owner.FindComponent(CH_LogisticsTerminalComponent));
		if (!terminal) return false;
		string reason;
		bool allowed = terminal.CanCollectOil(user, reason);
		if (!allowed) SetCannotPerformReason(reason);
		return allowed;
	}
	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }
	override bool CheckOnServerFirstScript() { return true; }
}

class CH_DepositOilBarrelUserAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		CH_LogisticsTerminalComponent terminal = CH_LogisticsTerminalComponent.Cast(pOwnerEntity.FindComponent(CH_LogisticsTerminalComponent));
		if (terminal)
			terminal.DepositOil(pUserEntity);
	}

	override bool CanBeShownScript(IEntity user) { return true; }
	override bool CanBePerformedScript(IEntity user)
	{
		IEntity owner = GetOwner();
		CH_LogisticsTerminalComponent terminal;
		if (owner) terminal = CH_LogisticsTerminalComponent.Cast(owner.FindComponent(CH_LogisticsTerminalComponent));
		if (!terminal) return false;
		string reason;
		bool allowed = terminal.CanDepositOil(user, reason);
		if (!allowed) SetCannotPerformReason(reason);
		return allowed;
	}
	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }
	override bool CheckOnServerFirstScript() { return true; }
}

class CH_LoadVehicleOilUserAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		CH_LogisticsTerminalComponent terminal = CH_LogisticsTerminalComponent.Cast(pOwnerEntity.FindComponent(CH_LogisticsTerminalComponent));
		if (terminal) terminal.LoadVehicleOil(pUserEntity);
	}

	override bool CanBeShownScript(IEntity user) { return true; }
	override bool CanBePerformedScript(IEntity user)
	{
		IEntity owner = GetOwner();
		CH_LogisticsTerminalComponent terminal;
		if (owner) terminal = CH_LogisticsTerminalComponent.Cast(owner.FindComponent(CH_LogisticsTerminalComponent));
		if (!terminal) return false;
		string reason;
		bool allowed = terminal.CanLoadVehicleOil(user, reason);
		if (!allowed) SetCannotPerformReason(reason);
		return allowed;
	}
	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }
	override bool CheckOnServerFirstScript() { return true; }
}

class CH_UnloadVehicleOilUserAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		CH_LogisticsTerminalComponent terminal = CH_LogisticsTerminalComponent.Cast(pOwnerEntity.FindComponent(CH_LogisticsTerminalComponent));
		if (terminal) terminal.UnloadVehicleOil(pUserEntity);
	}

	override bool CanBeShownScript(IEntity user) { return true; }
	override bool CanBePerformedScript(IEntity user)
	{
		IEntity owner = GetOwner();
		CH_LogisticsTerminalComponent terminal;
		if (owner) terminal = CH_LogisticsTerminalComponent.Cast(owner.FindComponent(CH_LogisticsTerminalComponent));
		if (!terminal) return false;
		string reason;
		bool allowed = terminal.CanUnloadVehicleOil(user, reason);
		if (!allowed) SetCannotPerformReason(reason);
		return allowed;
	}
	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }
	override bool CheckOnServerFirstScript() { return true; }
}

class CH_SellVehicleOilUserAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		CH_LogisticsTerminalComponent terminal = CH_LogisticsTerminalComponent.Cast(pOwnerEntity.FindComponent(CH_LogisticsTerminalComponent));
		if (terminal) terminal.SellVehicleOil(pUserEntity);
	}

	override bool CanBeShownScript(IEntity user) { return true; }
	override bool CanBePerformedScript(IEntity user)
	{
		IEntity owner = GetOwner();
		CH_LogisticsTerminalComponent terminal;
		if (owner) terminal = CH_LogisticsTerminalComponent.Cast(owner.FindComponent(CH_LogisticsTerminalComponent));
		if (!terminal) return false;
		string reason;
		bool allowed = terminal.CanSellVehicleOil(user, reason);
		if (!allowed) SetCannotPerformReason(reason);
		return allowed;
	}
	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }
	override bool CheckOnServerFirstScript() { return true; }
}

class CH_LoadVehicleSuppliesUserAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		CH_LogisticsTerminalComponent terminal = CH_LogisticsTerminalComponent.Cast(pOwnerEntity.FindComponent(CH_LogisticsTerminalComponent));
		if (terminal) terminal.LoadVehicleSupplies(pUserEntity);
	}

	override bool CanBeShownScript(IEntity user) { return true; }
	override bool CanBePerformedScript(IEntity user)
	{
		IEntity owner = GetOwner();
		CH_LogisticsTerminalComponent terminal;
		if (owner) terminal = CH_LogisticsTerminalComponent.Cast(owner.FindComponent(CH_LogisticsTerminalComponent));
		if (!terminal) return false;
		string reason;
		bool allowed = terminal.CanLoadVehicleSupplies(user, reason);
		if (!allowed) SetCannotPerformReason(reason);
		return allowed;
	}
	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }
	override bool CheckOnServerFirstScript() { return true; }
}

class CH_UnloadVehicleSuppliesUserAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		CH_LogisticsTerminalComponent terminal = CH_LogisticsTerminalComponent.Cast(pOwnerEntity.FindComponent(CH_LogisticsTerminalComponent));
		if (terminal) terminal.UnloadVehicleSupplies(pUserEntity);
	}

	override bool CanBeShownScript(IEntity user) { return true; }
	override bool CanBePerformedScript(IEntity user)
	{
		IEntity owner = GetOwner();
		CH_LogisticsTerminalComponent terminal;
		if (owner) terminal = CH_LogisticsTerminalComponent.Cast(owner.FindComponent(CH_LogisticsTerminalComponent));
		if (!terminal) return false;
		string reason;
		bool allowed = terminal.CanUnloadVehicleSupplies(user, reason);
		if (!allowed) SetCannotPerformReason(reason);
		return allowed;
	}
	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }
	override bool CheckOnServerFirstScript() { return true; }
}

class CH_RequestVehicleUserAction : ScriptedUserAction
{
	protected CH_EAssetCategory GetVehicleCategory()
	{
		return CH_EAssetCategory.LIGHT_TRANSPORT;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		CH_LogisticsTerminalComponent terminal = CH_LogisticsTerminalComponent.Cast(pOwnerEntity.FindComponent(CH_LogisticsTerminalComponent));
		if (terminal) terminal.RequestVehicle(pUserEntity, GetVehicleCategory());
	}

	override bool CanBeShownScript(IEntity user) { return true; }
	override bool CanBePerformedScript(IEntity user)
	{
		IEntity owner = GetOwner();
		CH_LogisticsTerminalComponent terminal;
		if (owner) terminal = CH_LogisticsTerminalComponent.Cast(owner.FindComponent(CH_LogisticsTerminalComponent));
		if (!terminal) return false;
		string reason;
		bool allowed = terminal.CanRequestVehicle(user, GetVehicleCategory(), reason);
		if (!allowed) SetCannotPerformReason(reason);
		return allowed;
	}
	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }
	override bool CheckOnServerFirstScript() { return true; }
}

class CH_RequestLightTransportUserAction : CH_RequestVehicleUserAction
{
	override protected CH_EAssetCategory GetVehicleCategory()
	{
		return CH_EAssetCategory.LIGHT_TRANSPORT;
	}
}

class CH_RequestSupplyTruckUserAction : CH_RequestVehicleUserAction
{
	override protected CH_EAssetCategory GetVehicleCategory()
	{
		return CH_EAssetCategory.SUPPLY_TRUCK;
	}
}

class CH_RequestArmoredVehicleUserAction : CH_RequestVehicleUserAction
{
	override protected CH_EAssetCategory GetVehicleCategory()
	{
		return CH_EAssetCategory.APC;
	}
}

class CH_RequestTankUserAction : CH_RequestVehicleUserAction
{
	override protected CH_EAssetCategory GetVehicleCategory()
	{
		return CH_EAssetCategory.TANK;
	}
}
