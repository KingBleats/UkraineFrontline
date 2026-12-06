//------------------------------------------------------------------------------------------------
// SCR_UkrainePersistenceManager.c
// Persistent JSON career stats & squad requisition tracking per player UID
//------------------------------------------------------------------------------------------------

class SCR_UkrainePlayerCareerRecord : JsonApiStruct
{
    string m_sPlayerUid;
    string m_sLastPlayerName;
    int m_iKills;
    int m_iCasevacExtractions;
    int m_iUavNestsDestroyed;
    int m_iIsrBlackBoxesRecovered;
    int m_iSuppliesDelivered;

    void SCR_UkrainePlayerCareerRecord()
    {
        RegV("m_sPlayerUid");
        RegV("m_sLastPlayerName");
        RegV("m_iKills");
        RegV("m_iCasevacExtractions");
        RegV("m_iUavNestsDestroyed");
        RegV("m_iIsrBlackBoxesRecovered");
        RegV("m_iSuppliesDelivered");
    }
}

[ComponentEditorProps(category: "GameMode/UkraineFrontline", description: "Persistent Player Career JSON Storage")]
class SCR_UkrainePersistenceManagerClass : SCR_BaseGameModeComponentClass {}

class SCR_UkrainePersistenceManager : SCR_BaseGameModeComponent
{
    protected static const string STATS_DIR = "$profile:UkraineFrontline/PlayerStats";
    protected ref map<string, ref SCR_UkrainePlayerCareerRecord> m_mRecords = new map<string, ref SCR_UkrainePlayerCareerRecord>();

    override void OnPostInit(IEntity owner)
    {
        super.OnPostInit(owner);
        if (Replication.IsServer())
            FileIO.MakeDirectory(STATS_DIR);
    }

    SCR_UkrainePlayerCareerRecord GetOrLoadRecord(int playerId)
    {
        string uid = GetGame().GetBackendApi().GetPlayerIdentityId(playerId);
        if (uid == "")
            uid = "LOCAL_" + playerId.ToString();

        SCR_UkrainePlayerCareerRecord rec = m_mRecords.Get(uid);
        if (rec)
            return rec;

        rec = new SCR_UkrainePlayerCareerRecord();
        rec.m_sPlayerUid = uid;
        rec.m_sLastPlayerName = GetGame().GetPlayerManager().GetPlayerName(playerId);

        string path = string.Format("%1/%2.json", STATS_DIR, uid);
        if (FileIO.FileExists(path))
            rec.LoadFromFile(path);

        m_mRecords.Set(uid, rec);
        return rec;
    }

    void SaveRecord(int playerId)
    {
        SCR_UkrainePlayerCareerRecord rec = GetOrLoadRecord(playerId);
        if (!rec)
            return;
        string path = string.Format("%1/%2.json", STATS_DIR, rec.m_sPlayerUid);
        rec.PackToFile(path);
    }
}
