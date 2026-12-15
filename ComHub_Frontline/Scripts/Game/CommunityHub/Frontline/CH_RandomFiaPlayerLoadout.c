[BaseContainerProps(configRoot: true), BaseContainerCustomTitleField("m_sLoadoutName")]
class CH_RandomFiaPlayerLoadout : SCR_FactionPlayerLoadout
{
	[Attribute("{066644E57BA1E26E}Prefabs/Characters/Factions/INDFOR/FIA/Character_FIA_Sapper.et", UIWidgets.ResourceNamePicker, params: "et")]
	protected ResourceName m_sSapperLoadoutResource;

	[Attribute("0.35", UIWidgets.Slider, params: "0 1 0.05")]
	protected float m_fSapperChance;

	override ResourceName GetLoadoutResource()
	{
		if (m_sSapperLoadoutResource && Math.RandomFloat01() < Math.Clamp(m_fSapperChance, 0.0, 1.0))
			return SCR_EditableEntityComponentClass.GetRandomVariant(m_sSapperLoadoutResource);

		return SCR_EditableEntityComponentClass.GetRandomVariant(m_sLoadoutResource);
	}
}
