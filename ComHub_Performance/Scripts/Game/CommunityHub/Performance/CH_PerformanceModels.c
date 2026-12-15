class CH_TimedFloatSample
{
	float m_fTimestampSeconds;
	float m_fValue;

	void CH_TimedFloatSample(float timestampSeconds = 0, float value = 0)
	{
		m_fTimestampSeconds = timestampSeconds;
		m_fValue = value;
	}
}

class CH_RollingFloatWindow
{
	protected float m_fWindowSeconds;
	protected ref array<ref CH_TimedFloatSample> m_aSamples = {};

	void CH_RollingFloatWindow(float windowSeconds = 60)
	{
		m_fWindowSeconds = Math.Max(windowSeconds, 1);
	}

	void Insert(float timestampSeconds, float value)
	{
		m_aSamples.Insert(new CH_TimedFloatSample(timestampSeconds, value));
		Prune(timestampSeconds);
	}

	void Prune(float nowSeconds)
	{
		float oldestAllowed = nowSeconds - m_fWindowSeconds;
		while (!m_aSamples.IsEmpty() && m_aSamples[0].m_fTimestampSeconds < oldestAllowed)
			m_aSamples.RemoveOrdered(0);
	}

	int Count()
	{
		return m_aSamples.Count();
	}

	float Average()
	{
		if (m_aSamples.IsEmpty())
			return 0;

		float sum;
		foreach (CH_TimedFloatSample sample : m_aSamples)
			sum += sample.m_fValue;

		return sum / m_aSamples.Count();
	}

	float Minimum()
	{
		if (m_aSamples.IsEmpty())
			return 0;

		float result = m_aSamples[0].m_fValue;
		foreach (CH_TimedFloatSample sample : m_aSamples)
			result = Math.Min(result, sample.m_fValue);

		return result;
	}
}

class CH_PerformanceSnapshot
{
	float m_fTimestampSeconds;
	float m_fCurrentFps;
	float m_fFiveMinuteFps;
	float m_fFifteenMinuteFps;
	float m_fSessionFps;
	float m_fFifteenMinuteLow;
	int m_iPlayerCount = -1;
	int m_iActiveAi = -1;
	int m_iActiveGroups = -1;
	int m_iDynamicEntities = -1;
	int m_iActiveSectors = -1;
	int m_iFiaLivingCells = -1;
	int m_iFiaPhysicalCells = -1;
	int m_iFiaActiveQrfs = -1;
	float m_fLastSaveDurationMs = -1;

	string ToLogFields()
	{
		// string.Format supports at most nine substitution parameters.
		string performanceFields = string.Format("fps_current=%1 fps_5m=%2 fps_15m=%3 fps_session=%4 fps_15m_low=%5 players=%6 ai=%7 groups=%8 entities=%9",
			m_fCurrentFps, m_fFiveMinuteFps, m_fFifteenMinuteFps, m_fSessionFps, m_fFifteenMinuteLow,
			m_iPlayerCount, m_iActiveAi, m_iActiveGroups, m_iDynamicEntities);
		string campaignFields = string.Format(" sectors=%1 save_ms=%2 fia_cells=%3 fia_physical=%4 fia_qrfs=%5",
			m_iActiveSectors, m_fLastSaveDurationMs,
			m_iFiaLivingCells, m_iFiaPhysicalCells, m_iFiaActiveQrfs);
		return performanceFields + campaignFields;
	}
}

enum CH_EPerformanceHealth
{
	UNKNOWN = 0,
	EXCELLENT = 1,
	GOOD = 2,
	MODERATE = 3,
	HEAVY_LOAD = 4,
	CRITICAL = 5
}

class CH_PerformanceHealthPolicy
{
	static CH_EPerformanceHealth Classify(float fps)
	{
		if (fps <= 0) return CH_EPerformanceHealth.UNKNOWN;
		if (fps >= 45) return CH_EPerformanceHealth.EXCELLENT;
		if (fps >= 35) return CH_EPerformanceHealth.GOOD;
		if (fps >= 25) return CH_EPerformanceHealth.MODERATE;
		if (fps >= 15) return CH_EPerformanceHealth.HEAVY_LOAD;
		return CH_EPerformanceHealth.CRITICAL;
	}
}
