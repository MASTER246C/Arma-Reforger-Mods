// Keeps all custom map markers on icon entries that actually exist in the
// active game version's MapMarkerConfig. Scenario-framework enums can contain
// entries that are absent from a particular runtime config, which otherwise
// produces an empty ImageSet and an invisible marker.
class CH_MapMarkerUtilities
{
	static int ResolvePlacedIcon(notnull SCR_MapMarkerManagerComponent markerManager, int preferredIcon, out bool usedFallback)
	{
		usedFallback = false;
		SCR_MapMarkerConfig markerConfig = markerManager.GetMarkerConfig();
		if (!markerConfig)
			return -1;

		SCR_MapMarkerEntryPlaced placedEntry = SCR_MapMarkerEntryPlaced.Cast(
			markerConfig.GetMarkerEntryConfigByType(SCR_EMapMarkerType.PLACED_CUSTOM));
		if (!placedEntry)
			return -1;

		array<int> candidates = {
			preferredIcon,
			SCR_EScenarioFrameworkMarkerCustom.CIRCLE,
			SCR_EScenarioFrameworkMarkerCustom.DOT
		};

		foreach (int candidate : candidates)
		{
			ResourceName imageSet;
			ResourceName imageSetGlow;
			string imageQuad;
			if (!placedEntry.GetIconEntry(candidate, imageSet, imageSetGlow, imageQuad) || imageSet.IsEmpty() || imageQuad.IsEmpty())
				continue;

			usedFallback = candidate != preferredIcon;
			return candidate;
		}

		return -1;
	}
}
