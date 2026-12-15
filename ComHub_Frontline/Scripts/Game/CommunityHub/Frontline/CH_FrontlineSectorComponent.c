[ComponentEditorProps(category: "Community Hub/Frontline", description: "Standalone authoritative capture sector; no Conflict dependency.")]
class CH_FrontlineSectorComponentClass : ScriptComponentClass
{
}

class CH_FrontlineSectorComponent : ScriptComponent
{
	protected static const int BIND_RETRY_LIMIT = 40;

	[Attribute("FIA_BASE_01", UIWidgets.EditBox, "Registry ID for this sector.")]
	protected string m_sBaseId;

	[Attribute("75", UIWidgets.Slider, "Capture radius in metres.", "10 250 5")]
	protected float m_fCaptureRadius;

	[Attribute("2", UIWidgets.Slider, "Seconds between authoritative presence scans.", "1 10 1")]
	protected float m_fScanIntervalSeconds;

	protected ref CH_CapturePresence m_pPresence = new CH_CapturePresence();
	protected int m_iBindAttempts;
	protected int m_iScansUntilDiagnostics = 15;
	protected int m_iQueryCandidateCount;
	protected int m_iLivingCharacterCount;
	protected bool m_bBound;

	override void OnPostInit(IEntity owner)
	{
		SetEventMask(owner, EntityEvent.INIT);
		super.OnPostInit(owner);
	}

	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);
		if (!GetGame().InPlayMode() || !Replication.IsServer())
			return;

		GetGame().GetCallqueue().CallLater(TryBind, 250, false);
	}

	override void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(TryBind);
		GetGame().GetCallqueue().Remove(ScanPresence);
		super.OnDelete(owner);
	}

	protected void TryBind()
	{
		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		if (!runtime || !runtime.IsRunning())
		{
			m_iBindAttempts++;
			if (m_iBindAttempts >= BIND_RETRY_LIMIT)
			{
				CH_StructuredLog.Error("frontline", "sector_bind_timeout", string.Format("base_id=%1 attempts=%2", m_sBaseId, m_iBindAttempts));
				return;
			}

			GetGame().GetCallqueue().CallLater(TryBind, 250, false);
			return;
		}

		IEntity owner = GetOwner();
		if (!owner || m_sBaseId.IsEmpty())
		{
			CH_StructuredLog.Error("frontline", "sector_component_invalid", string.Format("base_id=%1 owner_present=%2", m_sBaseId, owner != null));
			return;
		}

		// Layer-authored Y values are only construction hints. Anchor capture volumes to
		// the live terrain so a grounded character cannot be vertically outside a node.
		vector authoredPosition = owner.GetOrigin();
		vector terrainPosition = authoredPosition;
		terrainPosition[1] = owner.GetWorld().GetSurfaceY(authoredPosition[0], authoredPosition[2]) + 1;
		owner.SetOrigin(terrainPosition);

		runtime.BindSector(m_sBaseId, terrainPosition, Math.Max(m_fCaptureRadius, 10));
		CH_StructuredLog.Info("frontline", "sector_terrain_anchored", string.Format(
			"base_id=%1 authored_y=%2 terrain_y=%3", m_sBaseId, authoredPosition[1], terrainPosition[1]));
		m_bBound = true;
		GetGame().GetCallqueue().CallLater(ScanPresence, Math.Max(m_fScanIntervalSeconds, 1) * 1000, true);
	}

	protected void ScanPresence()
	{
		if (!m_bBound || !Replication.IsServer())
			return;

		CH_FrontlineRuntimeBootstrap runtime = CH_FrontlineRuntimeBootstrap.GetInstance();
		IEntity owner = GetOwner();
		if (!runtime || !runtime.IsRunning() || !owner)
			return;

		m_pPresence.m_iBlufor = 0;
		m_pPresence.m_iRedfor = 0;
		m_pPresence.m_iFia = 0;
		m_iQueryCandidateCount = 0;
		m_iLivingCharacterCount = 0;
		owner.GetWorld().QueryEntitiesBySphere(owner.GetOrigin(), Math.Max(m_fCaptureRadius, 10), CountCharacter, null,
			EQueryEntitiesFlags.DYNAMIC | EQueryEntitiesFlags.WITH_OBJECT);

		m_iScansUntilDiagnostics--;
		if (m_iScansUntilDiagnostics <= 0)
		{
			CH_StructuredLog.Info("frontline", "sector_presence_scan", string.Format(
				"base_id=%1 candidates=%2 living_characters=%3 blufor=%4 redfor=%5 fia=%6",
				m_sBaseId, m_iQueryCandidateCount, m_iLivingCharacterCount,
				m_pPresence.m_iBlufor, m_pPresence.m_iRedfor, m_pPresence.m_iFia));
			m_iScansUntilDiagnostics = 15;
		}

		runtime.SubmitCapturePresence(m_sBaseId, m_pPresence, Math.Max(m_fScanIntervalSeconds, 1));
	}

	// Query callback counts each living character once; vehicles themselves never add capture weight.
	protected bool CountCharacter(IEntity entity)
	{
		m_iQueryCandidateCount++;
		ChimeraCharacter character = ChimeraCharacter.Cast(entity);
		if (!character)
			return true;

		CharacterControllerComponent controller = character.GetCharacterController();
		if (!controller || controller.GetLifeState() != ECharacterLifeState.ALIVE)
			return true;
		m_iLivingCharacterCount++;

		FactionAffiliationComponent factionComponent = FactionAffiliationComponent.Cast(character.FindComponent(FactionAffiliationComponent));
		if (!factionComponent)
			return true;

		Faction faction = factionComponent.GetAffiliatedFaction();
		if (!faction)
			return true;

		string factionKey = faction.GetFactionKey();
		if (factionKey == CH_Factions.BLUFOR_KEY)
			m_pPresence.m_iBlufor++;
		else if (factionKey == CH_Factions.REDFOR_KEY)
			m_pPresence.m_iRedfor++;
		else if (factionKey == CH_Factions.FIA_KEY)
			m_pPresence.m_iFia++;
		return true;
	}
}
