enum CH_EFaction
{
	NONE = 0,
	BLUFOR = 1,
	REDFOR = 2,
	FIA = 3
}

class CH_Factions
{
	// Vanilla faction keys. Kept in one place so a Workbench validation change is local.
	static const string BLUFOR_KEY = "US";
	static const string REDFOR_KEY = "USSR";
	static const string FIA_KEY = "FIA";

	static bool IsConventional(CH_EFaction faction)
	{
		return faction == CH_EFaction.BLUFOR || faction == CH_EFaction.REDFOR;
	}

	static string ToLogString(CH_EFaction faction)
	{
		switch (faction)
		{
			case CH_EFaction.BLUFOR: return "BLUFOR";
			case CH_EFaction.REDFOR: return "REDFOR";
			case CH_EFaction.FIA: return "FIA";
		}

		return "NONE";
	}
}

