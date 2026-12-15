[ComponentEditorProps(category: "Community Hub/Performance", description: "Server-authoritative rolling FPS sampler and structured logger.")]
class CH_PerformanceSamplerComponentClass : SCR_BaseGameModeComponentClass
{
}

class CH_PerformanceSamplerComponent : SCR_BaseGameModeComponent
{
	[Attribute("5", UIWidgets.Slider, "Seconds between FPS samples.", "1 60 1")]
	protected float m_fSampleIntervalSeconds;

	[Attribute("60", UIWidgets.Slider, "Seconds between structured health log records.", "10 600 10")]
	protected float m_fLogIntervalSeconds;

	protected ref CH_RollingFloatWindow m_pFiveMinuteWindow;
	protected ref CH_RollingFloatWindow m_pFifteenMinuteWindow;
	protected ref CH_PerformanceSnapshot m_pLatestSnapshot;
	protected float m_fSessionFpsSum;
	protected int m_iSessionSampleCount;
	protected float m_fLastLogTimestamp;
	protected float m_fLastSaveDurationMs = -1;
	protected bool m_bRunning;

	override void OnGameModeStart()
	{
		if (!Replication.IsServer())
			return;

		m_pFiveMinuteWindow = new CH_RollingFloatWindow(300);
		m_pFifteenMinuteWindow = new CH_RollingFloatWindow(900);
		m_pLatestSnapshot = new CH_PerformanceSnapshot();
		m_bRunning = true;

		CH_StructuredLog.Info("performance", "sampler_started", string.Format("sample_seconds=%1 log_seconds=%2", m_fSampleIntervalSeconds, m_fLogIntervalSeconds));
		Sample();
		GetGame().GetCallqueue().CallLater(Sample, Math.Max(m_fSampleIntervalSeconds, 1) * 1000, true);
	}

	override void OnGameEnd()
	{
		if (!m_bRunning)
			return;

		m_bRunning = false;
		GetGame().GetCallqueue().Remove(Sample);
		CH_StructuredLog.Info("performance", "sampler_stopped");
	}

	CH_PerformanceSnapshot GetLatestSnapshot()
	{
		return m_pLatestSnapshot;
	}

	void ReportSaveDuration(float durationMs)
	{
		if (Replication.IsServer())
			m_fLastSaveDurationMs = Math.Max(durationMs, 0);
	}

	protected void Sample()
	{
		if (!m_bRunning || !Replication.IsServer())
			return;

		World world = GetGame().GetWorld();
		if (!world)
			return;

		float nowSeconds = world.GetWorldTime() * 0.001;
		float fps = System.GetFPS();
		m_pFiveMinuteWindow.Insert(nowSeconds, fps);
		m_pFifteenMinuteWindow.Insert(nowSeconds, fps);
		m_fSessionFpsSum += fps;
		m_iSessionSampleCount++;

		CH_PerformanceSnapshot snapshot = new CH_PerformanceSnapshot();
		snapshot.m_fTimestampSeconds = nowSeconds;
		snapshot.m_fCurrentFps = fps;
		snapshot.m_fFiveMinuteFps = m_pFiveMinuteWindow.Average();
		snapshot.m_fFifteenMinuteFps = m_pFifteenMinuteWindow.Average();
		snapshot.m_fFifteenMinuteLow = m_pFifteenMinuteWindow.Minimum();
		snapshot.m_fSessionFps = m_fSessionFpsSum / m_iSessionSampleCount;

		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (playerManager)
			snapshot.m_iPlayerCount = playerManager.GetPlayerCount();

		AIWorld aiWorld = GetGame().GetAIWorld();
		if (aiWorld)
		{
			snapshot.m_iActiveAi = aiWorld.GetCurrentNumOfActiveAIs();
			snapshot.m_iActiveGroups = aiWorld.GetActiveGroupIntendedCount();
		}

		snapshot.m_fLastSaveDurationMs = m_fLastSaveDurationMs;

		m_pLatestSnapshot = snapshot;
		if (nowSeconds - m_fLastLogTimestamp >= Math.Max(m_fLogIntervalSeconds, 10))
		{
			m_fLastLogTimestamp = nowSeconds;
			CH_EPerformanceHealth health = CH_PerformanceHealthPolicy.Classify(snapshot.m_fCurrentFps);
			CH_StructuredLog.Info("performance", "health", snapshot.ToLogFields() + string.Format(" health=%1", typename.EnumToString(CH_EPerformanceHealth, health)));
		}
	}
}
