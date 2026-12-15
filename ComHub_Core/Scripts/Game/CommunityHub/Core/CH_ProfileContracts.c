enum CH_EProfileMutationReason
{
	UNKNOWN = 0,
	PLAYTIME = 1,
	ACHIEVEMENT = 2,
	OBJECTIVE = 3,
	ADMIN_CORRECTION = 4,
	PRESTIGE = 5,
	INTELLIGENCE_TURN_IN = 6,
	OIL_SALE = 7
}

class CH_AchievementRecord
{
	string m_sAchievementId;
	int m_iUnlockedAtUnix;
	int m_iProgress;

	void CH_AchievementRecord(string achievementId = "", int unlockedAtUnix = 0, int progress = 0)
	{
		m_sAchievementId = achievementId;
		m_iUnlockedAtUnix = unlockedAtUnix;
		m_iProgress = progress;
	}
}

// Storage-neutral record. A backend adapter can serialize it without changing gameplay code.
class CH_PlayerProfileRecord
{
	static const int CURRENT_SCHEMA = 3;

	int m_iSchemaVersion = CURRENT_SCHEMA;
	string m_sIdentityId;
	string m_sLastKnownName;
	int m_iTotalPlaySeconds;
	int m_iReputationPoints;
	int m_iEarnedCurrency;
	int m_iPrestigeLevel;
	// Lifetime server-persistent total used by the player profile, leaderboard,
	// and future read-only website statistics feed.
	int m_iRecoveredIntelligence;
	int m_iLifetimeOilDelivered;
	int m_iLifetimeOilSold;
	ref array<ref CH_AchievementRecord> m_aAchievements = {};
	ref array<string> m_aPermanentLicenseIds = {};
	// A bounded list makes gameplay mutations idempotent across action retries and
	// dedicated-server restarts without allowing a profile file to grow forever.
	ref array<string> m_aProcessedCorrelationIds = {};

	bool IsValid()
	{
		return !m_sIdentityId.IsEmpty() && m_iSchemaVersion > 0;
	}
}

class CH_IProfileRepository
{
	bool Load(string identityId, out CH_PlayerProfileRecord record)
	{
		record = null;
		return false;
	}

	bool Save(notnull CH_PlayerProfileRecord record)
	{
		return false;
	}
}

class CH_IProfileService
{
	CH_PlayerProfileRecord GetOrCreate(string identityId, string displayName)
	{
		return null;
	}

	bool AddReputation(string identityId, int amount, CH_EProfileMutationReason reason, string correlationId)
	{
		return false;
	}

	bool AddCurrency(string identityId, int amount, CH_EProfileMutationReason reason, string correlationId)
	{
		return false;
	}

	bool AddRecoveredIntelligence(string identityId, int amount, string correlationId)
	{
		return false;
	}

	bool RecordOilSale(string identityId, string displayName, int barrels, int currency, string correlationId, out CH_PlayerProfileRecord record)
	{
		record = null;
		return false;
	}
}

// One JSON file per stable Bohemia player identity keeps the first persistent
// economy slice simple and inspectable. The profile directory is inside the
// server's configured $profile location, not inside a Workshop addon.
class CH_JsonProfileRepository : CH_IProfileRepository
{
	protected static const string PROFILE_ROOT = "$profile:CommunityHub";
	protected static const string PROFILE_DIRECTORY = "$profile:CommunityHub/Profiles";

	override bool Load(string identityId, out CH_PlayerProfileRecord record)
	{
		record = null;
		if (!IsSafeIdentity(identityId))
			return false;

		string path = GetProfilePath(identityId);
		if (!FileIO.FileExists(path))
			return false;

		auto context = new JsonLoadContext();
		if (!context.LoadFromFile(path))
		{
			CH_StructuredLog.Error("profile", "load_failed", string.Format("identity_id=%1 path=%2", identityId, path));
			return false;
		}

		CH_PlayerProfileRecord loaded = new CH_PlayerProfileRecord();
		if (!context.ReadValue("schemaVersion", loaded.m_iSchemaVersion) ||
			!context.ReadValue("identityId", loaded.m_sIdentityId))
		{
			CH_StructuredLog.Error("profile", "load_rejected", string.Format("identity_id=%1 reason=missing_required_fields", identityId));
			return false;
		}

		if (loaded.m_sIdentityId != identityId || loaded.m_iSchemaVersion <= 0 || loaded.m_iSchemaVersion > CH_PlayerProfileRecord.CURRENT_SCHEMA)
		{
			CH_StructuredLog.Error("profile", "load_rejected", string.Format(
				"identity_id=%1 stored_identity_id=%2 schema=%3 current_schema=%4",
				identityId, loaded.m_sIdentityId, loaded.m_iSchemaVersion, CH_PlayerProfileRecord.CURRENT_SCHEMA));
			return false;
		}

		context.ReadValueDefault("lastKnownName", loaded.m_sLastKnownName, string.Empty);
		context.ReadValueDefault("totalPlaySeconds", loaded.m_iTotalPlaySeconds, 0);
		context.ReadValueDefault("reputationPoints", loaded.m_iReputationPoints, 0);
		context.ReadValueDefault("earnedCurrency", loaded.m_iEarnedCurrency, 0);
		context.ReadValueDefault("prestigeLevel", loaded.m_iPrestigeLevel, 0);
		context.ReadValueDefault("recoveredIntelligence", loaded.m_iRecoveredIntelligence, 0);
		context.ReadValueDefault("lifetimeOilDelivered", loaded.m_iLifetimeOilDelivered, 0);
		context.ReadValueDefault("lifetimeOilSold", loaded.m_iLifetimeOilSold, 0);
		context.ReadValue("achievements", loaded.m_aAchievements);
		context.ReadValue("permanentLicenseIds", loaded.m_aPermanentLicenseIds);
		context.ReadValue("processedCorrelationIds", loaded.m_aProcessedCorrelationIds);
		if (!loaded.m_aAchievements) loaded.m_aAchievements = {};
		if (!loaded.m_aPermanentLicenseIds) loaded.m_aPermanentLicenseIds = {};
		if (!loaded.m_aProcessedCorrelationIds) loaded.m_aProcessedCorrelationIds = {};

		// Missing fields from schema 1/2 are already initialized to zero. Saving the
		// next successful mutation upgrades the record to schema 3.
		loaded.m_iSchemaVersion = CH_PlayerProfileRecord.CURRENT_SCHEMA;
		record = loaded;
		CH_StructuredLog.Info("profile", "loaded", string.Format(
			"identity_id=%1 currency=%2 oil_sold=%3 schema=%4", identityId, loaded.m_iEarnedCurrency, loaded.m_iLifetimeOilSold, loaded.m_iSchemaVersion));
		return true;
	}

	override bool Save(notnull CH_PlayerProfileRecord record)
	{
		if (!record.IsValid() || !IsSafeIdentity(record.m_sIdentityId))
			return false;

		if (!FileIO.MakeDirectory(PROFILE_ROOT) || !FileIO.MakeDirectory(PROFILE_DIRECTORY))
		{
			CH_StructuredLog.Error("profile", "save_failed", string.Format("identity_id=%1 reason=directory_unavailable", record.m_sIdentityId));
			return false;
		}

		record.m_iSchemaVersion = CH_PlayerProfileRecord.CURRENT_SCHEMA;
		auto context = new PrettyJsonSaveContext();
		bool packed = true;
		packed &= context.WriteValue("schemaVersion", record.m_iSchemaVersion);
		packed &= context.WriteValue("identityId", record.m_sIdentityId);
		packed &= context.WriteValue("lastKnownName", record.m_sLastKnownName);
		packed &= context.WriteValue("totalPlaySeconds", record.m_iTotalPlaySeconds);
		packed &= context.WriteValue("reputationPoints", record.m_iReputationPoints);
		packed &= context.WriteValue("earnedCurrency", record.m_iEarnedCurrency);
		packed &= context.WriteValue("prestigeLevel", record.m_iPrestigeLevel);
		packed &= context.WriteValue("recoveredIntelligence", record.m_iRecoveredIntelligence);
		packed &= context.WriteValue("lifetimeOilDelivered", record.m_iLifetimeOilDelivered);
		packed &= context.WriteValue("lifetimeOilSold", record.m_iLifetimeOilSold);
		packed &= context.WriteValue("achievements", record.m_aAchievements);
		packed &= context.WriteValue("permanentLicenseIds", record.m_aPermanentLicenseIds);
		packed &= context.WriteValue("processedCorrelationIds", record.m_aProcessedCorrelationIds);
		if (!packed)
		{
			CH_StructuredLog.Error("profile", "save_failed", string.Format("identity_id=%1 reason=serialization_failed", record.m_sIdentityId));
			return false;
		}

		string path = GetProfilePath(record.m_sIdentityId);
		string backupPath = path + ".previous";
		if (FileIO.FileExists(path))
		{
			if (FileIO.FileExists(backupPath))
				FileIO.DeleteFile(backupPath);
			if (!FileIO.CopyFile(path, backupPath))
				CH_StructuredLog.Warning("profile", "backup_failed", string.Format("identity_id=%1 path=%2", record.m_sIdentityId, backupPath));
		}

		if (!context.SaveToFile(path))
		{
			CH_StructuredLog.Error("profile", "save_failed", string.Format("identity_id=%1 path=%2 reason=write_failed", record.m_sIdentityId, path));
			return false;
		}

		CH_StructuredLog.Info("profile", "saved", string.Format(
			"identity_id=%1 currency=%2 oil_delivered=%3 oil_sold=%4 schema=%5",
			record.m_sIdentityId, record.m_iEarnedCurrency, record.m_iLifetimeOilDelivered, record.m_iLifetimeOilSold, record.m_iSchemaVersion));
		return true;
	}

	protected bool IsSafeIdentity(string identityId)
	{
		return !identityId.IsEmpty() && !identityId.Contains("/") && !identityId.Contains("\\") && !identityId.Contains(":") && !identityId.Contains("..");
	}

	protected string GetProfilePath(string identityId)
	{
		return PROFILE_DIRECTORY + "/" + identityId + ".json";
	}
}

class CH_ServerProfileService : CH_IProfileService
{
	protected static const int MAX_CORRELATION_HISTORY = 256;
	protected static ref CH_ServerProfileService s_pInstance;
	protected ref CH_IProfileRepository m_pRepository;
	protected ref map<string, ref CH_PlayerProfileRecord> m_mProfiles = new map<string, ref CH_PlayerProfileRecord>();

	static CH_ServerProfileService GetInstance()
	{
		if (!s_pInstance)
			s_pInstance = new CH_ServerProfileService(new CH_JsonProfileRepository());
		return s_pInstance;
	}

	void CH_ServerProfileService(CH_IProfileRepository repository = null)
	{
		m_pRepository = repository;
		if (!m_pRepository)
			m_pRepository = new CH_JsonProfileRepository();
	}

	override CH_PlayerProfileRecord GetOrCreate(string identityId, string displayName)
	{
		if (identityId.IsEmpty())
			return null;

		CH_PlayerProfileRecord record = m_mProfiles.Get(identityId);
		if (!record)
		{
			if (!m_pRepository.Load(identityId, record))
			{
				record = new CH_PlayerProfileRecord();
				record.m_sIdentityId = identityId;
				record.m_sLastKnownName = displayName;
				m_pRepository.Save(record);
				CH_StructuredLog.Info("profile", "created", string.Format("identity_id=%1 display_name=%2", identityId, displayName));
			}
			m_mProfiles.Insert(identityId, record);
		}

		if (!displayName.IsEmpty())
			record.m_sLastKnownName = displayName;
		return record;
	}

	override bool AddCurrency(string identityId, int amount, CH_EProfileMutationReason reason, string correlationId)
	{
		CH_PlayerProfileRecord record = GetOrCreate(identityId, string.Empty);
		if (!record || correlationId.IsEmpty() || amount == 0)
			return false;
		if (record.m_aProcessedCorrelationIds.Contains(correlationId))
			return true;
		if (record.m_iEarnedCurrency + amount < 0)
			return false;

		record.m_iEarnedCurrency += amount;
		RememberCorrelation(record, correlationId);
		if (m_pRepository.Save(record))
			return true;

		record.m_iEarnedCurrency -= amount;
		ForgetCorrelation(record, correlationId);
		return false;
	}

	override bool RecordOilSale(string identityId, string displayName, int barrels, int currency, string correlationId, out CH_PlayerProfileRecord record)
	{
		record = GetOrCreate(identityId, displayName);
		if (!record || barrels <= 0 || currency <= 0 || correlationId.IsEmpty())
			return false;
		if (record.m_aProcessedCorrelationIds.Contains(correlationId))
			return true;

		record.m_iEarnedCurrency += currency;
		record.m_iLifetimeOilDelivered += barrels;
		record.m_iLifetimeOilSold += barrels;
		RememberCorrelation(record, correlationId);
		if (m_pRepository.Save(record))
			return true;

		record.m_iEarnedCurrency -= currency;
		record.m_iLifetimeOilDelivered -= barrels;
		record.m_iLifetimeOilSold -= barrels;
		ForgetCorrelation(record, correlationId);
		return false;
	}

	protected void RememberCorrelation(notnull CH_PlayerProfileRecord record, string correlationId)
	{
		record.m_aProcessedCorrelationIds.Insert(correlationId);
		while (record.m_aProcessedCorrelationIds.Count() > MAX_CORRELATION_HISTORY)
			record.m_aProcessedCorrelationIds.Remove(0);
	}

	protected void ForgetCorrelation(notnull CH_PlayerProfileRecord record, string correlationId)
	{
		int index = record.m_aProcessedCorrelationIds.Find(correlationId);
		if (index >= 0)
			record.m_aProcessedCorrelationIds.Remove(index);
	}
}
