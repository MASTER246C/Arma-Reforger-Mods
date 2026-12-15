enum CH_EOrganizationType
{
	SQUAD = 0,
	MILSIM = 1,
	GANG = 2,
	COMMUNITY = 3
}

enum CH_EOrganizationRole
{
	RECRUIT = 0,
	MEMBER = 1,
	OFFICER = 2,
	LEADER = 3
}

class CH_OrganizationMemberRecord
{
	string m_sIdentityId;
	CH_EOrganizationRole m_eRole;
	int m_iJoinedAtUnix;
}

class CH_OrganizationRecord
{
	static const int CURRENT_SCHEMA = 1;

	int m_iSchemaVersion = CURRENT_SCHEMA;
	string m_sOrganizationId;
	string m_sDisplayName;
	string m_sTag;
	CH_EOrganizationType m_eType;
	CH_EFaction m_eFactionAffinity;
	string m_sCreatorIdentityId;
	int m_iCreatedAtUnix;
	ref array<ref CH_OrganizationMemberRecord> m_aMembers = {};

	bool IsValid()
	{
		return !m_sOrganizationId.IsEmpty() && !m_sDisplayName.IsEmpty() && !m_sCreatorIdentityId.IsEmpty();
	}
}

// Enforce Script has single inheritance and no C#-style interface keyword.
// Adapters inherit this storage-neutral contract and override the methods.
class CH_IOrganizationRepository
{
	bool Load(string organizationId, out CH_OrganizationRecord record)
	{
		record = null;
		return false;
	}

	bool Save(notnull CH_OrganizationRecord record)
	{
		return false;
	}

	bool Delete(string organizationId)
	{
		return false;
	}
}
