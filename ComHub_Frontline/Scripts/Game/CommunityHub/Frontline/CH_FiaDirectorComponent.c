[ComponentEditorProps(category: "Community Hub/Frontline", description: "Server-authoritative FIA campaign budget, cells, QRF, recovery, and performance load shedding.")]
class CH_FiaDirectorComponentClass : SCR_BaseGameModeComponentClass
{
}

class CH_FiaDirectorComponent : SCR_BaseGameModeComponent
{
	[Attribute("15", UIWidgets.Slider, "Seconds between FIA director decisions.", "5 120 5")]
	protected float m_fDirectorTickSeconds;

	[Attribute("900", UIWidgets.Slider, "Minimum delay before an eligible FIA recovery attempt.", "120 3600 60")]
	protected float m_fRecoveryCooldownSeconds;

	[Attribute("1", UIWidgets.CheckBox, "Keep at most one FIA QRF active per front.")]
	protected bool m_bOneQrfPerFront;

	protected ref CH_FiaCampaignState m_pState = new CH_FiaCampaignState();
	protected ref map<string, ref CH_FiaCellRecord> m_mCells = new map<string, ref CH_FiaCellRecord>();
	protected ref map<string, ref CH_FiaSiteRecord> m_mCamps = new map<string, ref CH_FiaSiteRecord>();
	protected ref map<string, ref CH_FiaSiteRecord> m_mCaches = new map<string, ref CH_FiaSiteRecord>();
	protected CH_FrontlineGameModeComponent m_pFrontline;
	protected CH_PerformanceSamplerComponent m_pPerformance;
	protected CH_IFiaPhysicalizationAdapter m_pPhysicalization;
	protected bool m_bRunning;

	override void OnGameModeStart()
	{
		if (!Replication.IsServer())
			return;

		m_pFrontline = CH_FrontlineGameModeComponent.Cast(m_pGameMode.FindComponent(CH_FrontlineGameModeComponent));
		m_pPerformance = CH_PerformanceSamplerComponent.Cast(m_pGameMode.FindComponent(CH_PerformanceSamplerComponent));
		if (!m_pFrontline)
		{
			CH_StructuredLog.Error("fia", "director_missing_frontline");
			return;
		}

		m_bRunning = true;
		GetGame().GetCallqueue().CallLater(DirectorTick, Math.Max(m_fDirectorTickSeconds, 5) * 1000, true);
		CH_StructuredLog.Info("fia", "director_started", "heavy_reserve_tanks=2 heavy_reserve_helicopters=2");
	}

	override void OnGameEnd()
	{
		m_bRunning = false;
		GetGame().GetCallqueue().Remove(DirectorTick);
	}

	void SetPhysicalizationAdapter(CH_IFiaPhysicalizationAdapter adapter)
	{
		m_pPhysicalization = adapter;
	}

	CH_FiaCampaignState GetCampaignState()
	{
		return m_pState;
	}

	bool RegisterCell(notnull CH_FiaCellRecord cell)
	{
		if (cell.m_sCellId.IsEmpty() || m_mCells.Contains(cell.m_sCellId))
			return false;
		m_mCells.Insert(cell.m_sCellId, cell);
		return true;
	}

	bool RegisterCamp(notnull CH_FiaSiteRecord camp)
	{
		if (camp.m_sSiteId.IsEmpty() || m_mCamps.Contains(camp.m_sSiteId))
			return false;
		m_mCamps.Insert(camp.m_sSiteId, camp);
		return true;
	}

	bool RegisterCache(notnull CH_FiaSiteRecord cache)
	{
		if (cache.m_sSiteId.IsEmpty() || m_mCaches.Contains(cache.m_sSiteId))
			return false;
		m_mCaches.Insert(cache.m_sSiteId, cache);
		return true;
	}

	void ReportCellState(string cellId, CH_EFiaCellState state)
	{
		CH_FiaCellRecord cell = m_mCells.Get(cellId);
		if (!cell)
			return;
		cell.m_eState = state;
		cell.m_fLastStateChangeAtSeconds = GetGame().GetWorld().GetWorldTime() * 0.001;
	}

	// FIA keeps faction launchers, mines/IEDs, technicals, and infantry while it
	// has supply. Tanks/helicopters are a finite early reserve and never replenish.
	bool CanAuthorizeFiaAsset(CH_EAssetCategory category, string baseId, out string reason)
	{
		RefreshCampaignState();
		CH_StrategicBaseState baseState = m_pFrontline.GetRegistry().Get(baseId);
		if (!baseState || baseState.m_eOwner != CH_EFaction.FIA || baseState.m_fSupply <= 0)
		{
			reason = "fia_base_or_supply_unavailable";
			return false;
		}

		switch (category)
		{
			case CH_EAssetCategory.INFANTRY_KIT:
			case CH_EAssetCategory.FACTION_LAUNCHER:
			case CH_EAssetCategory.LIGHT_TRANSPORT:
			case CH_EAssetCategory.TECHNICAL:
			case CH_EAssetCategory.FORTIFICATION:
			case CH_EAssetCategory.MINE_OR_IED:
				reason = "fia_supply_funded_insurgent_capability";
				return true;

			case CH_EAssetCategory.TANK:
				if (m_pState.m_bHeavyReplacementCutoff || m_pState.m_iTankReserve <= 0)
				{
					reason = "fia_tank_reserve_exhausted_or_cut_off";
					return false;
				}
				reason = "fia_finite_early_tank_reserve";
				return true;

			case CH_EAssetCategory.HELICOPTER:
				if (m_pState.m_bHeavyReplacementCutoff || m_pState.m_iHelicopterReserve <= 0)
				{
					reason = "fia_helicopter_reserve_exhausted_or_cut_off";
					return false;
				}
				reason = "fia_finite_early_helicopter_reserve";
				return true;
		}

		reason = "fia_asset_category_not_supported";
		return false;
	}

	bool TryPurchaseFiaAsset(CH_EAssetCategory category, string baseId, string requestId, out string reason)
	{
		int supplyCost = CH_FiaAssetCostPolicy.GetSupplyCost(category);
		if (!Replication.IsServer() || supplyCost < 0 || requestId.IsEmpty() || !CanAuthorizeFiaAsset(category, baseId, reason))
			return false;

		CH_SupplyTransaction transaction = new CH_SupplyTransaction();
		transaction.m_sTransactionId = requestId;
		transaction.m_sBaseId = baseId;
		transaction.m_fDelta = -supplyCost;
		transaction.m_eReason = CH_ESupplyTransactionReason.ASSET_REQUEST;
		transaction.m_sActorIdentityId = "fia_director";
		if (!m_pFrontline.TryApplySupplyTransaction(transaction))
		{
			reason = "fia_supply_transaction_rejected";
			return false;
		}

		if (category == CH_EAssetCategory.TANK)
			m_pState.m_iTankReserve--;
		else if (category == CH_EAssetCategory.HELICOPTER)
			m_pState.m_iHelicopterReserve--;

		CH_StructuredLog.Info("fia", "asset_authorized", string.Format("request_id=%1 base_id=%2 category=%3 supply_cost=%4 reason=%5", requestId, baseId, typename.EnumToString(CH_EAssetCategory, category), supplyCost, reason));
		return true;
	}

	bool CanRequestQrf(CH_EFaction threatenedFront)
	{
		if (!CH_Factions.IsConventional(threatenedFront) || m_pState.m_ePhase == CH_EFiaCampaignPhase.DEFEATED)
			return false;
		if (m_bOneQrfPerFront && CountActiveQrfsForFront(threatenedFront) >= 1)
			return false;
		return m_pState.m_iOwnedBases > 0 || m_pState.m_iCamps > 0;
	}

	bool TryBeginQrf(notnull CH_FiaOperationRequest request, CH_EFaction threatenedFront)
	{
		if (!CanRequestQrf(threatenedFront) || !m_pPhysicalization)
			return false;

		CH_StrategicBaseState target = m_pFrontline.GetRegistry().Get(request.m_sTargetBaseId);
		if (!target || target.m_eOwner != CH_EFaction.FIA || target.m_fSupply <= 0)
			return false;

		foreach (string cellId, CH_FiaCellRecord cell : m_mCells)
		{
			if (cell.m_eState != CH_EFiaCellState.ABSTRACT)
				continue;

			CH_FiaForcePackage forcePackage = CH_FiaStrengthPolicy.BuildQrfPackage(request.m_iNearbyConventionalPlayers, true);
			if (!m_pPhysicalization.BeginOperation(cell, request, forcePackage))
				return false;

			cell.m_eOperation = CH_EFiaOperationType.QRF;
			cell.m_eFront = threatenedFront;
			cell.m_sAnchorBaseId = request.m_sTargetBaseId;
			cell.m_eState = CH_EFiaCellState.PHYSICAL;
			cell.m_fLastStateChangeAtSeconds = GetGame().GetWorld().GetWorldTime() * 0.001;
			CH_StructuredLog.Info("fia", "qrf_started", string.Format("operation_id=%1 front=%2 target=%3", request.m_sOperationId, CH_Factions.ToLogString(threatenedFront), request.m_sTargetBaseId));
			return true;
		}

		return false;
	}

	void ReportTerritoryLost()
	{
		m_pState.m_fLastTerritoryLossAtSeconds = GetGame().GetWorld().GetWorldTime() * 0.001;
	}

	void RecordRecoveryAttempt(string targetBaseId)
	{
		m_pState.m_fLastRecoveryAttemptAtSeconds = GetGame().GetWorld().GetWorldTime() * 0.001;
		CH_StructuredLog.Info("fia", "recovery_attempt", string.Format("target=%1", targetBaseId));
	}

	bool MarkSiteDestroyed(string siteId)
	{
		CH_FiaSiteRecord site = m_mCamps.Get(siteId);
		if (!site)
			site = m_mCaches.Get(siteId);
		if (!site || !site.m_bAlive)
			return false;
		site.m_bAlive = false;
		return true;
	}

	bool IsRecoveryEligible(float nowSeconds)
	{
		if (m_pState.m_ePhase == CH_EFiaCampaignPhase.DEFEATED || m_pState.m_iLivingCells <= 0)
			return false;
		if (m_pState.m_iOwnedBases <= 0 && m_pState.m_iCamps <= 0 && m_pState.m_iCaches <= 0)
			return false;
		return m_pState.m_fLastRecoveryAttemptAtSeconds < 0 || nowSeconds - m_pState.m_fLastRecoveryAttemptAtSeconds >= Math.Max(m_fRecoveryCooldownSeconds, 120);
	}

	void FillMetrics(notnull CH_PerformanceSnapshot snapshot)
	{
		snapshot.m_iFiaLivingCells = m_pState.m_iLivingCells;
		snapshot.m_iFiaPhysicalCells = m_pState.m_iPhysicalCells;
		snapshot.m_iFiaActiveQrfs = m_pState.m_iActiveQrfs;
	}

	protected void DirectorTick()
	{
		if (!m_bRunning || !Replication.IsServer())
			return;

		RefreshCampaignState();
		ApplyLoadShedding();
		EvaluateDefeat();
	}

	protected void RefreshCampaignState()
	{
		CH_FrontlineRegistry registry = m_pFrontline.GetRegistry();
		m_pState.m_iOwnedBases = registry.CountOwnedBy(CH_EFaction.FIA);
		m_pState.m_iCamps = CountLivingSites(m_mCamps);
		m_pState.m_iCaches = CountLivingSites(m_mCaches);
		m_pState.m_iLivingCells = 0;
		m_pState.m_iPhysicalCells = 0;
		m_pState.m_iActiveQrfs = 0;
		foreach (string cellId, CH_FiaCellRecord cell : m_mCells)
		{
			if (cell.m_eState == CH_EFiaCellState.ELIMINATED)
				continue;
			m_pState.m_iLivingCells++;
			if (cell.m_eState == CH_EFiaCellState.PHYSICAL || cell.m_eState == CH_EFiaCellState.ENGAGED)
				m_pState.m_iPhysicalCells++;
			if (cell.m_eOperation == CH_EFiaOperationType.QRF && cell.m_eState != CH_EFiaCellState.ABSTRACT)
				m_pState.m_iActiveQrfs++;
		}

		bool bothSidesHaveLand = registry.CountOwnedBy(CH_EFaction.BLUFOR) > 1 && registry.CountOwnedBy(CH_EFaction.REDFOR) > 1;
		if (bothSidesHaveLand && !m_pState.m_bHeavyReplacementCutoff)
		{
			m_pState.m_bHeavyReplacementCutoff = true;
			m_pState.m_ePhase = CH_EFiaCampaignPhase.INSURGENT_DEFENSE;
			CH_StructuredLog.Info("fia", "heavy_replacement_cutoff", "existing_heavy_assets_persist_until_lost=true");
		}
	}

	protected void ApplyLoadShedding()
	{
		if (!m_pPhysicalization)
			return;

		CH_PerformanceSnapshot snapshot;
		if (m_pPerformance)
			snapshot = m_pPerformance.GetLatestSnapshot();
		int maximumPhysical = CH_FiaLoadPolicy.GetMaximumPhysicalCells(snapshot);
		if (m_pState.m_iPhysicalCells <= maximumPhysical)
			return;

		foreach (string cellId, CH_FiaCellRecord cell : m_mCells)
		{
			if (m_pState.m_iPhysicalCells <= maximumPhysical)
				break;
			if (cell.m_eState != CH_EFiaCellState.PHYSICAL || cell.m_eOperation == CH_EFiaOperationType.DEFEND_BASE)
				continue;
			if (m_pPhysicalization.AbstractCell(cell))
			{
				cell.m_eState = CH_EFiaCellState.ABSTRACT;
				m_pState.m_iPhysicalCells--;
			}
		}

		// At critical server FPS, non-engaged defense cells may also abstract.
		// Active combat is never despawned by the performance policy.
		if (m_pState.m_iPhysicalCells <= maximumPhysical || !CH_FiaLoadPolicy.IsCritical(snapshot))
			return;
		foreach (string defenseCellId, CH_FiaCellRecord defenseCell : m_mCells)
		{
			if (m_pState.m_iPhysicalCells <= maximumPhysical)
				break;
			if (defenseCell.m_eState != CH_EFiaCellState.PHYSICAL || defenseCell.m_eOperation != CH_EFiaOperationType.DEFEND_BASE)
				continue;
			if (m_pPhysicalization.AbstractCell(defenseCell))
			{
				defenseCell.m_eState = CH_EFiaCellState.ABSTRACT;
				m_pState.m_iPhysicalCells--;
			}
		}
	}

	protected void EvaluateDefeat()
	{
		if (m_pState.m_iOwnedBases > 0 || m_pState.m_iCamps > 0 || m_pState.m_iCaches > 0 || m_pState.m_iLivingCells > 0)
			return;
		if (m_pState.m_ePhase == CH_EFiaCampaignPhase.DEFEATED)
			return;
		m_pState.m_ePhase = CH_EFiaCampaignPhase.DEFEATED;
		CH_StructuredLog.Info("fia", "permanently_defeated");
	}

	protected int CountLivingSites(notnull map<string, ref CH_FiaSiteRecord> sites)
	{
		int count;
		foreach (string siteId, CH_FiaSiteRecord site : sites)
		{
			if (site.m_bAlive)
				count++;
		}
		return count;
	}

	protected int CountActiveQrfsForFront(CH_EFaction front)
	{
		int count;
		foreach (string cellId, CH_FiaCellRecord cell : m_mCells)
		{
			if (cell.m_eOperation == CH_EFiaOperationType.QRF && cell.m_eFront == front && cell.m_eState != CH_EFiaCellState.ABSTRACT)
				count++;
		}
		return count;
	}
}
