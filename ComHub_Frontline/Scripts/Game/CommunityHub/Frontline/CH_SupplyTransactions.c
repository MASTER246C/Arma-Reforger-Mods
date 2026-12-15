enum CH_ESupplyTransactionReason
{
	UNKNOWN = 0,
	PRODUCTION = 1,
	DEPOSIT = 2,
	WITHDRAWAL = 3,
	ASSET_REQUEST = 4,
	SALVAGE = 5,
	ADMIN_CORRECTION = 6
}

class CH_SupplyTransaction
{
	string m_sTransactionId;
	string m_sBaseId;
	float m_fDelta;
	CH_ESupplyTransactionReason m_eReason;
	string m_sActorIdentityId;
}

class CH_SupplyTransactionLedger
{
	protected ref set<string> m_sProcessedIds = new set<string>();
	protected ref map<string, SCR_ResourceComponent> m_mBaseStorageComponents = new map<string, SCR_ResourceComponent>();

	bool RegisterNativeStorage(notnull CH_FrontlineRegistry registry, string baseId, notnull SCR_ResourceComponent resourceComponent)
	{
		CH_StrategicBaseState state = registry.Get(baseId);
		if (!state || !state.m_pDefinition)
			return false;

		SCR_ResourceContainer container = resourceComponent.GetContainer(EResourceType.SUPPLIES);
		if (!container)
			return false;

		float configuredCapacity = Math.Max(state.m_pDefinition.m_fSupplyCapacity, 1);
		container.SetMaxResourceValue(configuredCapacity, true);
		float nativeCapacity = container.GetMaxResourceValue();
		if (nativeCapacity <= 0)
			return false;

		float initialSupply = Math.Clamp(state.m_pDefinition.m_fInitialSupply, 0, nativeCapacity);
		container.SetResourceValue(initialSupply, true);
		resourceComponent.Replicate();
		m_mBaseStorageComponents.Set(baseId, resourceComponent);
		state.m_fSupply = container.GetResourceValue();
		state.m_pDefinition.m_fSupplyCapacity = nativeCapacity;
		CH_StructuredLog.Info("supply", "native_storage_registered", string.Format(
			"base_id=%1 balance=%2 capacity=%3 authority=vanilla_resource_container", baseId, state.m_fSupply, nativeCapacity));
		return true;
	}

	bool TryGetBalance(notnull CH_FrontlineRegistry registry, string baseId, out float supply, out float capacity)
	{
		supply = 0;
		capacity = 0;
		CH_StrategicBaseState state = registry.Get(baseId);
		SCR_ResourceComponent resourceComponent = m_mBaseStorageComponents.Get(baseId);
		if (!state || !resourceComponent)
			return false;

		SCR_ResourceContainer container = resourceComponent.GetContainer(EResourceType.SUPPLIES);
		if (!container)
			return false;

		supply = container.GetResourceValue();
		capacity = container.GetMaxResourceValue();
		if (capacity <= 0)
			return false;

		// Keep legacy read-only systems synchronized while the vanilla container is
		// the sole source of truth for all supply mutations.
		state.m_fSupply = supply;
		state.m_pDefinition.m_fSupplyCapacity = capacity;
		return true;
	}

	bool Apply(notnull CH_FrontlineRegistry registry, notnull CH_SupplyTransaction transaction)
	{
		if (transaction.m_sTransactionId.IsEmpty() || m_sProcessedIds.Contains(transaction.m_sTransactionId))
			return false;

		CH_StrategicBaseState state = registry.Get(transaction.m_sBaseId);
		if (!state)
			return false;

		float currentSupply;
		float capacity;
		if (!TryGetBalance(registry, transaction.m_sBaseId, currentSupply, capacity))
			return false;

		float newSupply = currentSupply + transaction.m_fDelta;
		if (newSupply < 0 || newSupply > capacity)
			return false;

		SCR_ResourceComponent resourceComponent = m_mBaseStorageComponents.Get(transaction.m_sBaseId);
		SCR_ResourceContainer container = resourceComponent.GetContainer(EResourceType.SUPPLIES);
		container.SetResourceValue(newSupply, true);
		resourceComponent.Replicate();
		float appliedSupply = container.GetResourceValue();
		if (Math.AbsFloat(appliedSupply - newSupply) >= 0.01)
			return false;

		state.m_fSupply = appliedSupply;
		m_sProcessedIds.Insert(transaction.m_sTransactionId);
		CH_StructuredLog.Info("supply", "native_transaction_applied", string.Format("transaction_id=%1 base_id=%2 delta=%3 reason=%4 actor=%5 balance=%6 authority=vanilla_resource_container",
			transaction.m_sTransactionId, transaction.m_sBaseId, transaction.m_fDelta,
			typename.EnumToString(CH_ESupplyTransactionReason, transaction.m_eReason), transaction.m_sActorIdentityId, state.m_fSupply));
		return true;
	}

	bool WasProcessed(string transactionId)
	{
		return m_sProcessedIds.Contains(transactionId);
	}
}

enum CH_ESupplyCargoStatus
{
	IN_WORLD = 0,
	DEPOSITED = 1,
	DESTROYED = 2,
	EXPIRED = 3
}

// Persistent physical cargo uses a server-issued identity. A cargo object can be
// deposited exactly once even if a client retries or reconnects mid-transaction.
class CH_PhysicalSupplyCargoRecord
{
	string m_sCargoId;
	float m_fSupplyAmount;
	CH_ESupplyCargoStatus m_eStatus = CH_ESupplyCargoStatus.IN_WORLD;
	string m_sLastBaseId;
}

class CH_SupplyCargoLedger
{
	protected ref map<string, ref CH_PhysicalSupplyCargoRecord> m_mCargo = new map<string, ref CH_PhysicalSupplyCargoRecord>();

	bool Register(notnull CH_PhysicalSupplyCargoRecord cargo)
	{
		if (cargo.m_sCargoId.IsEmpty() || cargo.m_fSupplyAmount <= 0 || m_mCargo.Contains(cargo.m_sCargoId))
			return false;

		m_mCargo.Insert(cargo.m_sCargoId, cargo);
		return true;
	}

	bool Deposit(string cargoId, string baseId, string actorIdentityId, notnull CH_FrontlineRegistry registry, notnull CH_SupplyTransactionLedger transactions)
	{
		CH_PhysicalSupplyCargoRecord cargo = m_mCargo.Get(cargoId);
		if (!cargo || cargo.m_eStatus != CH_ESupplyCargoStatus.IN_WORLD)
			return false;

		CH_SupplyTransaction transaction = new CH_SupplyTransaction();
		transaction.m_sTransactionId = "cargo-deposit-" + cargoId;
		transaction.m_sBaseId = baseId;
		transaction.m_fDelta = cargo.m_fSupplyAmount;
		transaction.m_eReason = CH_ESupplyTransactionReason.DEPOSIT;
		transaction.m_sActorIdentityId = actorIdentityId;
		if (!transactions.Apply(registry, transaction))
			return false;

		cargo.m_eStatus = CH_ESupplyCargoStatus.DEPOSITED;
		cargo.m_sLastBaseId = baseId;
		return true;
	}

	bool MarkDestroyed(string cargoId)
	{
		CH_PhysicalSupplyCargoRecord cargo = m_mCargo.Get(cargoId);
		if (!cargo || cargo.m_eStatus != CH_ESupplyCargoStatus.IN_WORLD)
			return false;

		cargo.m_eStatus = CH_ESupplyCargoStatus.DESTROYED;
		return true;
	}
}
