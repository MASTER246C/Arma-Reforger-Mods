class CH_FrontlineRegistry
{
	protected ref map<string, ref CH_StrategicBaseState> m_mBases = new map<string, ref CH_StrategicBaseState>();

	bool Register(notnull CH_StrategicBaseDefinition definition)
	{
		if (definition.m_sBaseId.IsEmpty() || m_mBases.Contains(definition.m_sBaseId))
			return false;

		m_mBases.Insert(definition.m_sBaseId, new CH_StrategicBaseState(definition));
		return true;
	}

	CH_StrategicBaseState Get(string baseId)
	{
		return m_mBases.Get(baseId);
	}

	void GetAll(out array<ref CH_StrategicBaseState> states)
	{
		states = {};
		foreach (string baseId, CH_StrategicBaseState state : m_mBases)
			states.Insert(state);
	}

	int Count()
	{
		return m_mBases.Count();
	}

	int CountOwnedBy(CH_EFaction faction)
	{
		int count;
		foreach (string baseId, CH_StrategicBaseState state : m_mBases)
		{
			if (state.m_eOwner == faction)
				count++;
		}

		return count;
	}

	bool AreAdjacent(string firstBaseId, string secondBaseId)
	{
		CH_StrategicBaseState first = Get(firstBaseId);
		if (!first)
			return false;

		return first.m_pDefinition.m_aNeighbourIds.Contains(secondBaseId);
	}

	bool HasOwnedSite(CH_EFaction faction, CH_EStrategicSiteType siteType)
	{
		foreach (string baseId, CH_StrategicBaseState state : m_mBases)
		{
			if (state.m_eOwner == faction && state.m_pDefinition.m_eStrategicSiteType == siteType)
				return true;
		}

		return false;
	}

	bool IsConnectedToHome(string baseId, CH_EFaction faction)
	{
		if (!CH_Factions.IsConventional(faction))
			return false;

		CH_StrategicBaseState target = Get(baseId);
		if (!target || target.m_eOwner != faction)
			return false;

		string homeId = "BLUFOR_HQ";
		if (faction == CH_EFaction.REDFOR)
			homeId = "REDFOR_HQ";

		array<string> pending = { homeId };
		set<string> visited = new set<string>();
		while (!pending.IsEmpty())
		{
			string currentId = pending[0];
			pending.RemoveOrdered(0);
			if (visited.Contains(currentId))
				continue;

			visited.Insert(currentId);
			if (currentId == baseId)
				return true;

			CH_StrategicBaseState current = Get(currentId);
			if (!current || current.m_eOwner != faction)
				continue;

			foreach (string neighbourId : current.m_pDefinition.m_aNeighbourIds)
			{
				CH_StrategicBaseState neighbour = Get(neighbourId);
				if (neighbour && neighbour.m_eOwner == faction && !visited.Contains(neighbourId))
					pending.Insert(neighbourId);
			}
		}

		return false;
	}

	bool CanAttackFromConnectedTerritory(string targetBaseId, CH_EFaction attacker)
	{
		CH_StrategicBaseState target = Get(targetBaseId);
		if (!target || target.m_eOwner == attacker || !CH_Factions.IsConventional(attacker))
			return false;

		foreach (string neighbourId : target.m_pDefinition.m_aNeighbourIds)
		{
			CH_StrategicBaseState neighbour = Get(neighbourId);
			if (neighbour && neighbour.m_eOwner == attacker && IsConnectedToHome(neighbourId, attacker))
				return true;
		}

		return false;
	}

	bool OwnsAll(CH_EFaction faction)
	{
		if (!CH_Factions.IsConventional(faction) || m_mBases.Count() == 0)
			return false;

		return CountOwnedBy(faction) == m_mBases.Count();
	}
}
