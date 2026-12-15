enum CH_ECaptureResolution
{
	IDLE = 0,
	CONTESTED = 1,
	BLUFOR_PROGRESS = 2,
	REDFOR_PROGRESS = 3
}

class CH_CaptureResolver
{
	static CH_ECaptureResolution Resolve(notnull CH_CapturePresence presence)
	{
		bool bluforPresent = presence.m_iBlufor > 0;
		bool redforPresent = presence.m_iRedfor > 0;
		bool fiaPresent = presence.m_iFia > 0;

		if (!bluforPresent && !redforPresent)
			return CH_ECaptureResolution.IDLE;
		if (bluforPresent && redforPresent)
			return CH_ECaptureResolution.CONTESTED;
		if (fiaPresent)
			return CH_ECaptureResolution.CONTESTED;
		if (bluforPresent)
			return CH_ECaptureResolution.BLUFOR_PROGRESS;
		return CH_ECaptureResolution.REDFOR_PROGRESS;
	}
}

