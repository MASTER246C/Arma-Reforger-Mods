// Client-only, dependency-free compass for the Frontline HUD. It reads the
// active camera heading and never replicates state or adds server work.
class CH_TacticalCompassHud
{
	protected static const ResourceName COMPASS_LAYOUT = "{C130000000000001}UI/layouts/Frontline/CH_TacticalCompass.layout";
	protected Widget m_wRoot;
	protected TextWidget m_wTape;
	protected TextWidget m_wBearing;

	bool Create()
	{
		if (m_wRoot)
			return true;

		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!workspace)
			return false;

		m_wRoot = workspace.CreateWidgets(COMPASS_LAYOUT);
		if (!m_wRoot)
		{
			CH_StructuredLog.Error("ui", "tactical_compass_unavailable", string.Format("reason=layout_create_failed layout=%1", COMPASS_LAYOUT));
			return false;
		}

		m_wTape = TextWidget.Cast(m_wRoot.FindAnyWidget("CH_CompassTape"));
		m_wBearing = TextWidget.Cast(m_wRoot.FindAnyWidget("CH_CompassBearing"));
		if (!m_wTape || !m_wBearing)
		{
			Destroy();
			CH_StructuredLog.Error("ui", "tactical_compass_unavailable", "reason=required_widget_missing");
			return false;
		}

		m_wRoot.SetZOrder(20);
		m_wRoot.SetVisible(false);
		CH_StructuredLog.Info("ui", "tactical_compass_ready", "mode=client_only update_ms=100 dependency=none");
		return true;
	}

	void Update()
	{
		if (!m_wRoot && !Create())
			return;

		IEntity playerEntity = SCR_PlayerController.GetLocalControlledEntity();
		SCR_MapEntity mapEntity = SCR_MapEntity.GetMapInstance();
		bool mapOpen = mapEntity && mapEntity.IsOpen();
		bool menuOpen = GetGame().GetMenuManager() && GetGame().GetMenuManager().IsAnyMenuOpen();
		bool visible = playerEntity && !mapOpen && !menuOpen;
		m_wRoot.SetVisible(visible);
		if (!visible)
			return;

		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return;

		vector cameraTransform[4];
		world.GetCurrentCamera(cameraTransform);
		float heading = Math.Repeat(-Math3D.MatrixToAngles(cameraTransform)[0], 360);
		int roundedBearing = Math.Round(heading);
		if (roundedBearing >= 360)
			roundedBearing = 0;

		string direction = GetDirectionLabel(heading);
		m_wBearing.SetText(string.Format("%1  %2", SCR_StringHelper.PadLeft(roundedBearing.ToString(), 3, "0"), direction));
		m_wTape.SetText(GetDirectionTape(heading));
	}

	void Destroy()
	{
		if (m_wRoot)
			m_wRoot.RemoveFromHierarchy();
		m_wRoot = null;
		m_wTape = null;
		m_wBearing = null;
	}

	protected string GetDirectionLabel(float heading)
	{
		int index = Math.Round(heading / 22.5);
		index = Math.Repeat(index, 16);
		array<string> labels = { "N", "NNE", "NE", "ENE", "E", "ESE", "SE", "SSE", "S", "SSW", "SW", "WSW", "W", "WNW", "NW", "NNW" };
		return labels[index];
	}

	protected string GetDirectionTape(float heading)
	{
		int centerIndex = Math.Round(heading / 45.0);
		centerIndex = Math.Repeat(centerIndex, 8);
		array<string> labels = { "N", "NE", "E", "SE", "S", "SW", "W", "NW" };
		string leftFar = labels[Math.Repeat(centerIndex - 2, 8)];
		string left = labels[Math.Repeat(centerIndex - 1, 8)];
		string center = labels[centerIndex];
		string right = labels[Math.Repeat(centerIndex + 1, 8)];
		string rightFar = labels[Math.Repeat(centerIndex + 2, 8)];
		return string.Format("%1  |  %2  |  %3  |  %4  |  %5", leftFar, left, center, right, rightFar);
	}
}
