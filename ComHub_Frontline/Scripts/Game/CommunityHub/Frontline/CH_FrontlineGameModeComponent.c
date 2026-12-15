[ComponentEditorProps(category: "Community Hub/Frontline", description: "Adapter exposing the standalone Frontline runtime to game-mode components.")]
class CH_FrontlineGameModeComponentClass : SCR_BaseGameModeComponentClass
{
}

class CH_FrontlineGameModeComponent : SCR_BaseGameModeComponent
{
	protected static const int CAPTURE_POPUP_PRIORITY = 998;
	// Keep this synchronized with the authoritative 333-second server capture timer.
	protected static const int CAPTURE_DURATION_MS = 333000;
	protected bool m_bBriefingQueued;
	protected bool m_bFactionGuideQueued;
	protected bool m_bLocalTrackingStarted;
	protected bool m_bMegagroupPolicyConfigured;
	protected bool m_bRoleSelectionClosedAfterSpawn;
	protected bool m_bSelfMarkerWidgetReadyLogged;
	protected bool m_bDefaultLoadoutRequestPending;
	protected string m_sDefaultLoadoutFaction;
	protected ref SCR_MapMarkerBase m_pSelfMarker;
	protected ref CH_TacticalCompassHud m_pTacticalCompassHud;
	protected string m_sActiveCaptureBaseId;
	protected vector m_vActiveCapturePosition;
	protected float m_fActiveCaptureRadius;
	protected int m_iUsMegagroupId = -1;
	protected int m_iUssrMegagroupId = -1;
	protected int m_iFiaMegagroupId = -1;

	override void OnGameModeStart()
	{
		if (!Replication.IsServer())
		{
			StartLocalPlayerFeatures();
			return;
		}

		SCR_BaseGameMode gameMode = GetGameMode();
		if (!gameMode)
		{
			CH_StructuredLog.Error("frontline", "component_adapter_failed", "reason=game_mode_not_available");
			return;
		}

		CH_FrontlineRuntimeBootstrap.Start(gameMode);
		CH_StructuredLog.Info("frontline", "component_adapter_ready", "runtime=standalone");
		GetGame().GetCallqueue().CallLater(EnsureFactionMegagroups, 5000, true);
	}

	override void OnGameModeEnd(SCR_GameModeEndData data)
	{
		StopLocalPlayerFeatures();
		if (Replication.IsServer())
		{
			GetGame().GetCallqueue().Remove(EnsureFactionMegagroups);
			CH_FrontlineRuntimeBootstrap.Stop();
		}
	}

	override void OnGameEnd()
	{
		StopLocalPlayerFeatures();
		if (Replication.IsServer())
		{
			GetGame().GetCallqueue().Remove(EnsureFactionMegagroups);
			CH_FrontlineRuntimeBootstrap.Stop();
		}
	}

	override void OnPlayerRegistered(int playerId)
	{
		if (Replication.IsServer())
		{
			Rpc(RpcDo_StartLocalPlayerFeatures, playerId);
			// A listen-server player does not receive its own broadcast RPC on every
			// Workbench/runtime path. Start the same client-only features directly
			// for the local authority player; the guards keep this idempotent.
			if (playerId == SCR_PlayerController.GetLocalPlayerId())
				StartLocalPlayerFeatures();
			return;
		}

		if (playerId == SCR_PlayerController.GetLocalPlayerId())
			StartLocalPlayerFeatures();
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_StartLocalPlayerFeatures(int playerId)
	{
		if (playerId == SCR_PlayerController.GetLocalPlayerId())
			StartLocalPlayerFeatures();
	}

	protected void StartLocalPlayerFeatures()
	{
		if (!m_bBriefingQueued)
		{
			m_bBriefingQueued = true;
			GetGame().GetCallqueue().CallLater(ShowFrontlineBriefing, 5000, false);
		}

		if (!m_bLocalTrackingStarted)
		{
			m_bLocalTrackingStarted = true;
			GetGame().GetCallqueue().CallLater(UpdateLocalPlayerFeatures, 1000, true);
			GetGame().GetCallqueue().CallLater(UpdateTacticalCompass, 100, true);
		}
	}

	protected void UpdateTacticalCompass()
	{
		if (!m_pTacticalCompassHud)
			m_pTacticalCompassHud = new CH_TacticalCompassHud();
		m_pTacticalCompassHud.Update();
	}

	protected void ShowFrontlineBriefing()
	{
		SCR_HintManagerComponent.ShowCustomHint(
			"Oil has been discovered on Everon. Choose US (58 slots) at Lamentin, USSR (58 slots) at Saint-Pierre, or COE (12 slots) at Airport Command. Hold J for the Task List and use its objectives on the map; the blue YOU ARE HERE marker tracks you. Clear an objective and hold it for 333 seconds. At an owned request tent, use Show Shared Base Balance, build facilities with supplies, and request empty transport vehicles. Load supplies into nearby vehicles with the terminal actions. APCs cost 10 oil, require local oil storage, and share each faction's armor cap: US 2, USSR 2, COE 1. US and USSR must first establish territory and capture industry. Seven approved sites can build radio relays for 300 supplies; each relay consumes 1 oil immediately and every hour. Unarmed vehicles use supplies; armed vehicles, armor, artillery, and aircraft use oil. New to Reforger? Use Main Menu > Play > Tutorial, or Main/Pause Menu > Field Manual.",
			"COMMUNITY HUB FRONTLINE - START HERE",
			22,
			false
		);
	}

	protected void UpdateLocalPlayerFeatures()
	{
		EnsureLocalDefaultLoadout();

		IEntity playerEntity = SCR_PlayerController.GetLocalControlledEntity();
		if (!playerEntity)
			return;

		UpdateSelfMarker(playerEntity);
		CheckCaptureHudRange(playerEntity);
		CloseDuplicateRoleSelectionAfterSpawn();
		if (!m_bFactionGuideQueued && SCR_FactionManager.SGetLocalPlayerFaction())
		{
			m_bFactionGuideQueued = true;
			GetGame().GetCallqueue().CallLater(ShowFactionGuide, 12000, false);
		}
	}

	// The test factions each expose one baseline rifleman loadout. Assign it as
	// soon as a faction is chosen so the vanilla Role Selection menu can enable
	// Continue. This also prevents players spawning without a kit when the
	// server-side megagroup policy moves them before the menu completes.
	protected void EnsureLocalDefaultLoadout()
	{
		Faction faction = SCR_FactionManager.SGetLocalPlayerFaction();
		if (!faction)
			return;

		string factionKey = faction.GetFactionKey();
		if (m_sDefaultLoadoutFaction != factionKey)
		{
			m_sDefaultLoadoutFaction = factionKey;
			m_bDefaultLoadoutRequestPending = false;
		}

		PlayerController playerController = GetGame().GetPlayerController();
		if (!playerController)
			return;

		SCR_PlayerLoadoutComponent loadoutComponent = SCR_PlayerLoadoutComponent.Cast(playerController.FindComponent(SCR_PlayerLoadoutComponent));
		if (!loadoutComponent)
			return;

		SCR_BasePlayerLoadout currentLoadout = loadoutComponent.GetLoadout();
		if (currentLoadout)
		{
			m_bDefaultLoadoutRequestPending = false;
			return;
		}

		if (m_bDefaultLoadoutRequestPending)
			return;

		SCR_LoadoutManager loadoutManager = GetGame().GetLoadoutManager();
		if (!loadoutManager)
			return;

		array<ref SCR_BasePlayerLoadout> availableLoadouts = {};
		loadoutManager.GetPlayerLoadoutsByFaction(faction, availableLoadouts);
		foreach (SCR_BasePlayerLoadout loadout : availableLoadouts)
		{
			if (!loadout || !loadout.IsLoadoutAvailableClient())
				continue;

			m_bDefaultLoadoutRequestPending = loadoutComponent.RequestLoadout(loadout);
			CH_StructuredLog.Info("loadouts", "default_loadout_requested", string.Format("player_id=%1 faction=%2 loadout=%3 request_sent=%4", SCR_PlayerController.GetLocalPlayerId(), factionKey, loadout.GetLoadoutName(), m_bDefaultLoadoutRequestPending));
			if (m_bDefaultLoadoutRequestPending)
				GetGame().GetCallqueue().CallLater(ClearDefaultLoadoutRequestPending, 2500, false, factionKey);
			return;
		}

		CH_StructuredLog.Error("loadouts", "default_loadout_unavailable", string.Format("player_id=%1 faction=%2 available=%3", SCR_PlayerController.GetLocalPlayerId(), factionKey, availableLoadouts.Count()));
	}

	protected void ClearDefaultLoadoutRequestPending(string requestedFaction)
	{
		if (m_sDefaultLoadoutFaction == requestedFaction)
			m_bDefaultLoadoutRequestPending = false;
	}

	protected void CloseDuplicateRoleSelectionAfterSpawn()
	{
		if (m_bRoleSelectionClosedAfterSpawn || !SCR_FactionManager.SGetLocalPlayerFaction())
			return;

		SCR_RoleSelectionMenu roleMenu = SCR_RoleSelectionMenu.GetRoleSelectionMenu();
		if (roleMenu)
			SCR_RoleSelectionMenu.CloseRoleSelectionMenu();
		m_bRoleSelectionClosedAfterSpawn = true;
		CH_StructuredLog.Info("factions", "role_selection_normalized", "initial_selection_complete duplicate_menu_closed=true faction_switch_after_spawn=false");
	}

	protected void UpdateSelfMarker(notnull IEntity playerEntity)
	{
		SCR_MapMarkerManagerComponent markerManager = SCR_MapMarkerManagerComponent.GetInstance();
		if (!markerManager)
			return;

		if (!m_pSelfMarker)
		{
			bool usedFallback;
			int iconEntry = CH_MapMarkerUtilities.ResolvePlacedIcon(markerManager, SCR_EScenarioFrameworkMarkerCustom.OBJECTIVE_MARKER2, usedFallback);
			if (iconEntry < 0)
				return;

			vector position = playerEntity.GetOrigin();
			m_pSelfMarker = new SCR_MapMarkerBase();
			m_pSelfMarker.SetType(SCR_EMapMarkerType.PLACED_CUSTOM);
			m_pSelfMarker.SetIconEntry(iconEntry);
			m_pSelfMarker.SetColorEntry(SCR_EScenarioFrameworkMarkerCustomColor.BLUE);
			m_pSelfMarker.SetCustomText("YOU");
			m_pSelfMarker.SetCanBeRemovedByOwner(false);
			m_pSelfMarker.SetUpdateDisabled(false);
			m_pSelfMarker.SetWorldPos(position[0], position[2]);
			m_pSelfMarker.SetVisible(true);
			markerManager.InsertStaticMarker(m_pSelfMarker, true, false);
			CH_StructuredLog.Info("map", "self_marker_started", string.Format("player_id=%1 position=%2 icon=%3 fallback=%4", SCR_PlayerController.GetLocalPlayerId(), position, iconEntry, usedFallback));
		}

		vector position = playerEntity.GetOrigin();
		m_pSelfMarker.SetWorldPos(position[0], position[2]);
		m_pSelfMarker.SetRotation(Math.Round(playerEntity.GetAngles()[1]));
		m_pSelfMarker.SetVisible(true);

		// A local marker inserted while the map is closed has no widget. Retrying
		// OnCreateMarker when the map opens makes the marker visible and keeps the
		// normal manager lifecycle intact after every close/reopen.
		if (!m_pSelfMarker.GetRootWidget())
			m_pSelfMarker.OnCreateMarker(true);
		else if (!m_bSelfMarkerWidgetReadyLogged)
		{
			m_bSelfMarkerWidgetReadyLogged = true;
			CH_StructuredLog.Info("map", "self_marker_widget_ready", string.Format("player_id=%1 position=%2", SCR_PlayerController.GetLocalPlayerId(), position));
		}
	}

	void BroadcastCaptureState(string objectiveName, vector objectivePosition, float captureRadius, CH_ECaptureHudState hudState, float progress01, int bluforPresence, int redforPresence, int fiaPresence)
	{
		if (Replication.IsServer())
			Rpc(RpcDo_ShowCaptureState, objectiveName, objectivePosition, captureRadius, hudState, progress01, bluforPresence, redforPresence, fiaPresence);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_ShowCaptureState(string objectiveName, vector objectivePosition, float captureRadius, CH_ECaptureHudState hudState, float progress01, int bluforPresence, int redforPresence, int fiaPresence)
	{
		IEntity playerEntity = SCR_PlayerController.GetLocalControlledEntity();
		if (!playerEntity)
			return;

		float visibleRadius = captureRadius + 15;
		if (vector.DistanceSq(playerEntity.GetOrigin(), objectivePosition) > visibleRadius * visibleRadius)
		{
			if (m_sActiveCaptureBaseId == objectiveName)
				ClearCapturePopup();
			return;
		}

		if (hudState == CH_ECaptureHudState.IDLE)
		{
			if (m_sActiveCaptureBaseId == objectiveName)
				ClearCapturePopup();
			return;
		}

		SCR_PopUpNotification popup = SCR_PopUpNotification.GetInstance();
		if (!popup)
			return;

		string title;
		string subtitle = string.Format("US %1 | USSR %2 | COE %3", bluforPresence, redforPresence, fiaPresence);
		if (hudState == CH_ECaptureHudState.CONTESTED)
		{
			title = "CONTESTED - CLEAR ENEMY PRESENCE";
			ShowFixedCapturePopup(popup, objectiveName, objectivePosition, captureRadius, title, subtitle);
			return;
		}

		if (hudState == CH_ECaptureHudState.LOCKED)
		{
			title = "ROUTE LOCKED - CAPTURE CONNECTED OBJECTIVE FIRST";
			ShowFixedCapturePopup(popup, objectiveName, objectivePosition, captureRadius, title, subtitle);
			return;
		}

		int percent = Math.Round(Math.Clamp(progress01, 0.0, 1.0) * 100.0);
		title = string.Format("CAPTURING %1 - %2%%", objectiveName, percent);
		subtitle = string.Format("Hold the sector | US %1 | USSR %2 | COE %3", bluforPresence, redforPresence, fiaPresence);

		ChimeraWorld world = GetGame().GetWorld();
		if (!world)
			return;
		WorldTimestamp now = world.GetServerTimestamp();
		int elapsedMs = Math.Round(Math.Clamp(progress01, 0.0, 1.0) * CAPTURE_DURATION_MS);
		WorldTimestamp progressStart = now.PlusMilliseconds(-elapsedMs);
		WorldTimestamp progressEnd = now.PlusMilliseconds(CAPTURE_DURATION_MS - elapsedMs);

		if (m_sActiveCaptureBaseId == objectiveName && IsCapturePopupCurrent(popup))
		{
			// ChangeProgressBarFinish updates only the timer. Refresh the title as
			// well so the numeric percentage follows authoritative server progress.
			popup.SetTitleText(title);
			popup.ChangeProgressBarFinish(progressEnd);
		}
		else
		{
			ClearCapturePopup();
			popup.PopupMsg(title, -1, subtitle, prio: CAPTURE_POPUP_PRIORITY, progressStart: progressStart, progressEnd: progressEnd, category: SCR_EPopupMsgFilter.ALL);
		}

		m_sActiveCaptureBaseId = objectiveName;
		m_vActiveCapturePosition = objectivePosition;
		m_fActiveCaptureRadius = captureRadius;
	}

	protected void ShowFixedCapturePopup(notnull SCR_PopUpNotification popup, string objectiveName, vector objectivePosition, float captureRadius, string title, string subtitle)
	{
		if (m_sActiveCaptureBaseId != objectiveName || !IsCapturePopupCurrent(popup))
		{
			ClearCapturePopup();
			popup.PopupMsg(string.Format("%1: %2", title, objectiveName), -1, subtitle, prio: CAPTURE_POPUP_PRIORITY, category: SCR_EPopupMsgFilter.ALL);
		}

		m_sActiveCaptureBaseId = objectiveName;
		m_vActiveCapturePosition = objectivePosition;
		m_fActiveCaptureRadius = captureRadius;
	}

	protected void CheckCaptureHudRange(notnull IEntity playerEntity)
	{
		if (m_sActiveCaptureBaseId.IsEmpty())
			return;

		float visibleRadius = m_fActiveCaptureRadius + 15;
		if (vector.DistanceSq(playerEntity.GetOrigin(), m_vActiveCapturePosition) > visibleRadius * visibleRadius)
			ClearCapturePopup();
	}

	protected bool IsCapturePopupCurrent(notnull SCR_PopUpNotification popup)
	{
		return popup.GetCurrentMsg() && popup.GetCurrentMsg().m_iPriority == CAPTURE_POPUP_PRIORITY;
	}

	protected void ClearCapturePopup()
	{
		SCR_PopUpNotification popup = SCR_PopUpNotification.GetInstance();
		if (popup && IsCapturePopupCurrent(popup))
			popup.HideCurrentMsg();
		m_sActiveCaptureBaseId = string.Empty;
		m_vActiveCapturePosition = vector.Zero;
		m_fActiveCaptureRadius = 0;
	}

	protected void ShowFactionGuide()
	{
		Faction faction = SCR_FactionManager.SGetLocalPlayerFaction();
		if (!faction)
			return;

		string factionKey = faction.GetFactionKey();
		string title;
		string text;
		if (factionKey == CH_Factions.BLUFOR_KEY)
		{
			title = "US OBJECTIVES - PRESIDENT MASTER246C";
			text = "Advance Lamentin > Le Moule > Morton West > Highway Control. From Morton, seize Chotain Oil, Montignac Highway, and COE Airport Command. Entre-Deux and Provins are optional eastern targets. Your faction shares one large test group. Defend captured ground and keep supplies moving.";
		}
		else if (factionKey == CH_Factions.REDFOR_KEY)
		{
			title = "USSR OBJECTIVES - MOTHER RUSSIA";
			text = "Advance Saint-Pierre > Saint-Pierre North > Morton East > Highway Control. From Morton, seize Chotain Oil, Montignac Highway, and COE Airport Command. Entre-Deux and Provins are optional eastern targets. Your faction shares one large test group. Defend captured ground and keep supplies moving.";
		}
		else if (factionKey == CH_Factions.FIA_KEY)
		{
			title = "COE OBJECTIVE - STOP RUSSIA AND AMERICA";
			text = "Intel says they favor highways. Defend the route towns, Highway Control, Chotain, Montignac, and Airport Command. Use cheap mines and IEDs, ambushes, refillable COE supplies, and your AI defenders. COE creates chaos and delays both armies; total domination belongs to US or USSR. Your faction shares one large test group.";
		}
		else
		{
			return;
		}

		SCR_HintManagerComponent.ShowCustomHint(text, title, 28, false);
	}

	void BroadcastCaptureUpdate(string objectiveName, CH_EFaction newOwner)
	{
		if (Replication.IsServer())
			Rpc(RpcDo_ShowCaptureUpdate, objectiveName, newOwner);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_ShowCaptureUpdate(string objectiveName, CH_EFaction newOwner)
	{
		ClearCapturePopup();
		Faction faction = SCR_FactionManager.SGetLocalPlayerFaction();
		if (!faction)
			return;

		CH_EFaction localFaction = ResolveFaction(faction.GetFactionKey());
		string text;
		if (localFaction == newOwner)
			text = string.Format("%1 captured. Open the map and follow your next numbered route objective.", objectiveName);
		else if (localFaction == CH_EFaction.FIA)
			text = string.Format("%1 fell to %2. Stop Russia and America; intel says they favor highways.", objectiveName, CH_Factions.ToLogString(newOwner));
		else
			text = string.Format("%1 is now controlled by %2. Check the map and defend your route.", objectiveName, CH_Factions.ToLogString(newOwner));

		SCR_HintManagerComponent.ShowCustomHint(text, "FRONTLINE OBJECTIVE UPDATE", 12, false);
	}

	void BroadcastHomeOilDelivery(int usBarrels, int ussrBarrels, int fiaBarrels)
	{
		if (Replication.IsServer())
			Rpc(RpcDo_ShowHomeOilDelivery, usBarrels, ussrBarrels, fiaBarrels);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_ShowHomeOilDelivery(int usBarrels, int ussrBarrels, int fiaBarrels)
	{
		Faction faction = SCR_FactionManager.SGetLocalPlayerFaction();
		if (!faction)
			return;

		string factionKey = faction.GetFactionKey();
		string text;
		if (factionKey == CH_Factions.BLUFOR_KEY)
			text = string.Format("President MASTER246C sent an oil delivery: %1 barrels reached Lamentin HQ.", usBarrels);
		else if (factionKey == CH_Factions.REDFOR_KEY)
			text = string.Format("Mother Russia sent an oil delivery: %1 barrels reached Saint-Pierre HQ.", ussrBarrels);
		else if (factionKey == CH_Factions.FIA_KEY)
			text = string.Format("The government oil workers delivered %1 barrels to COE Airport Command.", fiaBarrels);
		else
			return;

		SCR_HintManagerComponent.ShowCustomHint(text, "HOURLY HOME OIL DELIVERY", 12, false);
	}

	protected void EnsureFactionMegagroups()
	{
		if (!Replication.IsServer())
			return;

		SCR_GroupsManagerComponent groupsManager = SCR_GroupsManagerComponent.GetInstance();
		FactionManager factionManager = GetGame().GetFactionManager();
		if (!groupsManager || !factionManager)
			return;

		SCR_AIGroup usGroup = GetOrCreateMegagroup(groupsManager, factionManager.GetFactionByKey(CH_Factions.BLUFOR_KEY), 58, "US FRONTLINE COMMAND", m_iUsMegagroupId);
		SCR_AIGroup ussrGroup = GetOrCreateMegagroup(groupsManager, factionManager.GetFactionByKey(CH_Factions.REDFOR_KEY), 58, "USSR FRONTLINE COMMAND", m_iUssrMegagroupId);
		SCR_AIGroup fiaGroup = GetOrCreateMegagroup(groupsManager, factionManager.GetFactionByKey(CH_Factions.FIA_KEY), 12, "COE RESISTANCE NETWORK", m_iFiaMegagroupId);
		if (!usGroup || !ussrGroup || !fiaGroup)
			return;

		if (!m_bMegagroupPolicyConfigured)
		{
			groupsManager.SetNewGroupsAllowed(false);
			groupsManager.SetCanPlayersChangeAttributes(false);
			m_bMegagroupPolicyConfigured = true;
			CH_StructuredLog.Info("groups", "megagroup_policy_ready", "groups=3 us_capacity=58 ussr_capacity=58 fia_capacity=12 player_created_groups=false");
		}

		array<int> playerIds = {};
		GetGame().GetPlayerManager().GetPlayers(playerIds);
		foreach (int playerId : playerIds)
		{
			Faction playerFaction = SCR_FactionManager.SGetPlayerFaction(playerId);
			if (!playerFaction)
				continue;

			SCR_AIGroup targetGroup;
			string factionKey = playerFaction.GetFactionKey();
			if (factionKey == CH_Factions.BLUFOR_KEY)
				targetGroup = usGroup;
			else if (factionKey == CH_Factions.REDFOR_KEY)
				targetGroup = ussrGroup;
			else if (factionKey == CH_Factions.FIA_KEY)
				targetGroup = fiaGroup;
			else
				continue;

			EnsurePlayerDefaultLoadout(playerId, playerFaction);

			PlayerController playerController = GetGame().GetPlayerManager().GetPlayerController(playerId);
			if (!playerController)
				continue;

			SCR_PlayerControllerGroupComponent playerGroupComponent = SCR_PlayerControllerGroupComponent.Cast(playerController.FindComponent(SCR_PlayerControllerGroupComponent));
			if (!playerGroupComponent || playerGroupComponent.GetGroupID() == targetGroup.GetGroupID())
				continue;

			// Use the player controller's vanilla request path. It updates the
			// authority group and sends RPC_DoChangeGroupID to the owner, which is
			// required for Role Selection to recognize the group and enable Continue.
			playerGroupComponent.SetSelectedGroupID(targetGroup.GetGroupID());
			playerGroupComponent.RequestJoinGroup(targetGroup.GetGroupID());
			CH_StructuredLog.Info("groups", "player_group_join_requested", string.Format("player_id=%1 faction=%2 target_group_id=%3 previous_group_id=%4", playerId, factionKey, targetGroup.GetGroupID(), playerGroupComponent.GetGroupID()));
		}
	}

	// Role Selection cannot close until the authority has accepted a loadout.
	// Keep the vanilla request/validation path, but initiate the single baseline
	// faction loadout on behalf of players who have not selected one yet.
	protected void EnsurePlayerDefaultLoadout(int playerId, notnull Faction playerFaction)
	{
		// Workbench listen-server sessions can retain the authority value while the
		// owning menu still has no local copy. Run the normal owner request here as
		// well; the local helper exits immediately once the loadout is present.
		if (playerId == SCR_PlayerController.GetLocalPlayerId())
			EnsureLocalDefaultLoadout();

		PlayerController playerController = GetGame().GetPlayerManager().GetPlayerController(playerId);
		if (!playerController)
			return;

		SCR_PlayerLoadoutComponent loadoutComponent = SCR_PlayerLoadoutComponent.Cast(playerController.FindComponent(SCR_PlayerLoadoutComponent));
		if (!loadoutComponent || loadoutComponent.GetAssignedLoadout())
			return;

		SCR_LoadoutManager loadoutManager = GetGame().GetLoadoutManager();
		if (!loadoutManager)
			return;

		array<ref SCR_BasePlayerLoadout> availableLoadouts = {};
		loadoutManager.GetPlayerLoadoutsByFaction(playerFaction, availableLoadouts);
		foreach (SCR_BasePlayerLoadout loadout : availableLoadouts)
		{
			if (!loadout)
				continue;

			bool sent = loadoutComponent.RequestLoadout(loadout);
			CH_StructuredLog.Info("loadouts", "authority_default_loadout_requested", string.Format("player_id=%1 faction=%2 loadout=%3 request_sent=%4", playerId, playerFaction.GetFactionKey(), loadout.GetLoadoutName(), sent));
			return;
		}

		CH_StructuredLog.Error("loadouts", "authority_default_loadout_unavailable", string.Format("player_id=%1 faction=%2 available=%3", playerId, playerFaction.GetFactionKey(), availableLoadouts.Count()));
	}

	protected SCR_AIGroup GetOrCreateMegagroup(notnull SCR_GroupsManagerComponent groupsManager, Faction faction, int capacity, string name, inout int groupId)
	{
		if (!faction)
			return null;

		SCR_AIGroup group;
		if (groupId >= 0)
			group = groupsManager.FindGroup(groupId);

		if (!group)
		{
			array<SCR_AIGroup> existingGroups = groupsManager.GetPlayableGroupsByFaction(faction);
			if (existingGroups && !existingGroups.IsEmpty())
				group = existingGroups[0];
			else
				group = groupsManager.CreateNewPlayableGroup(faction);
		}

		if (!group)
			return null;

		groupId = group.GetGroupID();
		group.SetMaxMembers(capacity);
		group.SetCustomName(name, 0);
		group.SetCustomDescription("Temporary test-wide faction group. The RP organization menu will later split this into permanent squads, mercenary companies, PMCs, and traditional units.", 0);
		group.SetPrivate(false);
		group.SetPrivacyChangeable(false);
		return group;
	}

	protected CH_EFaction ResolveFaction(string factionKey)
	{
		if (factionKey == CH_Factions.BLUFOR_KEY) return CH_EFaction.BLUFOR;
		if (factionKey == CH_Factions.REDFOR_KEY) return CH_EFaction.REDFOR;
		if (factionKey == CH_Factions.FIA_KEY) return CH_EFaction.FIA;
		return CH_EFaction.NONE;
	}

	protected void StopLocalPlayerFeatures()
	{
		if (!GetGame())
			return;

		GetGame().GetCallqueue().Remove(UpdateLocalPlayerFeatures);
		GetGame().GetCallqueue().Remove(UpdateTacticalCompass);
		if (m_pTacticalCompassHud)
			m_pTacticalCompassHud.Destroy();
		m_pTacticalCompassHud = null;
		SCR_MapMarkerManagerComponent markerManager = SCR_MapMarkerManagerComponent.GetInstance();
		if (markerManager && m_pSelfMarker)
			markerManager.RemoveStaticMarker(m_pSelfMarker);
		m_pSelfMarker = null;
		m_bSelfMarkerWidgetReadyLogged = false;
		m_bDefaultLoadoutRequestPending = false;
		m_sDefaultLoadoutFaction = string.Empty;
		ClearCapturePopup();
		m_bRoleSelectionClosedAfterSpawn = false;
	}

	CH_FrontlineRegistry GetRegistry()
	{
		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		if (!runtime)
			return null;
		return runtime.GetRegistry();
	}

	bool CommitCapture(string baseId, CH_EFaction newOwner, string reason, string correlationId)
	{
		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		return runtime && runtime.CommitCapture(baseId, newOwner, reason, correlationId);
	}

	void SubmitCapturePresence(string baseId, notnull CH_CapturePresence presence, float elapsedSeconds)
	{
		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		if (runtime)
			runtime.SubmitCapturePresence(baseId, presence, elapsedSeconds);
	}

	CH_AssetAccessResult EvaluateAssetAccess(notnull CH_AssetAccessRequest request)
	{
		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		if (runtime)
			return runtime.EvaluateAssetAccess(request);

		CH_AssetAccessResult denied = new CH_AssetAccessResult();
		denied.m_sReason = "runtime_not_ready";
		return denied;
	}

	bool TryPurchaseAsset(notnull CH_AssetAccessRequest request, string actorIdentityId, out CH_AssetAccessResult result)
	{
		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		if (runtime)
			return runtime.TryPurchaseAsset(request, actorIdentityId, result);

		result = new CH_AssetAccessResult();
		result.m_sReason = "runtime_not_ready";
		return false;
	}

	bool TryApplySupplyTransaction(notnull CH_SupplyTransaction transaction)
	{
		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		return runtime && runtime.TryApplySupplyTransaction(transaction);
	}

	void FillMetrics(notnull CH_PerformanceSnapshot snapshot)
	{
		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		if (runtime)
			runtime.FillMetrics(snapshot);
	}
}
