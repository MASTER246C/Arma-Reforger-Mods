[ComponentEditorProps(category: "Community Hub/Frontline", description: "Replicates a render-only oil barrel's truck attachment to every client.")]
class CH_OilCargoVisualComponentClass : ScriptComponentClass
{
}

class CH_OilCargoVisualComponent : ScriptComponent
{
	protected static const int ATTACH_RETRY_DELAY_MS = 100;
	protected static const int ATTACH_RETRY_LIMIT = 50;

	[RplProp(onRplName: "OnAttachmentStateReplicated")]
	protected RplId m_ParentRplId = RplId.Invalid();

	[RplProp(onRplName: "OnAttachmentStateReplicated")]
	protected vector m_vLocalOffset = vector.Zero;

	protected int m_iAttachAttempts;

	override void OnPostInit(IEntity owner)
	{
		SetEventMask(owner, EntityEvent.INIT);
		super.OnPostInit(owner);
	}

	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);
		ApplyRenderOnly(owner);
		ScheduleAttachAttempt();
	}

	override void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(TryAttach);
		super.OnDelete(owner);
	}

	bool ConfigureAttachment(notnull IEntity parent, vector localOffset)
	{
		if (!Replication.IsServer() || parent.IsDeleted())
			return false;

		RplComponent parentRpl = RplComponent.Cast(parent.FindComponent(RplComponent));
		if (!parentRpl || !parentRpl.Id().IsValid())
			return false;

		m_ParentRplId = parentRpl.Id();
		m_vLocalOffset = localOffset;
		m_iAttachAttempts = 0;

		bool attached = TryAttach();
		Replication.BumpMe();
		return attached;
	}

	protected void OnAttachmentStateReplicated()
	{
		m_iAttachAttempts = 0;
		ScheduleAttachAttempt();
	}

	protected void ScheduleAttachAttempt()
	{
		GetGame().GetCallqueue().Remove(TryAttach);
		GetGame().GetCallqueue().CallLater(TryAttach, ATTACH_RETRY_DELAY_MS, false);
	}

	protected bool TryAttach()
	{
		IEntity barrel = GetOwner();
		if (!barrel || barrel.IsDeleted())
			return false;

		if (!m_ParentRplId.IsValid())
			return RetryAttachment();

		RplComponent parentRpl = RplComponent.Cast(Replication.FindItem(m_ParentRplId));
		IEntity parent;
		if (parentRpl)
			parent = parentRpl.GetEntity();
		if (!parent)
			parent = IEntity.Cast(Replication.FindItem(m_ParentRplId));
		if (!parent || parent.IsDeleted())
			return RetryAttachment();

		RplComponent barrelRpl = RplComponent.Cast(barrel.FindComponent(RplComponent));
		if (barrelRpl && parentRpl && barrelRpl.IsOwner())
			barrelRpl.GetNode().SetParent(parentRpl.GetNode());

		if (barrel.GetParent() != parent)
			parent.AddChild(barrel, -1);

		vector localTransform[4];
		Math3D.MatrixIdentity4(localTransform);
		localTransform[3] = m_vLocalOffset;
		barrel.SetLocalTransform(localTransform);
		barrel.Update();
		ApplyRenderOnly(barrel);
		return true;
	}

	protected bool RetryAttachment()
	{
		m_iAttachAttempts++;
		if (m_iAttachAttempts < ATTACH_RETRY_LIMIT)
			ScheduleAttachAttempt();
		return false;
	}

	protected void ApplyRenderOnly(IEntity entity)
	{
		if (!entity)
			return;

		Physics physics = entity.GetPhysics();
		if (physics)
			physics.Destroy();

		entity.SetFlags(EntityFlags.PROXY);
		entity.ClearFlags(EntityFlags.TRACEABLE);
		entity.ClearFlags(EntityFlags.ACTIVE);
	}
}
