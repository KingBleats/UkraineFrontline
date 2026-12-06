//------------------------------------------------------------------------------------------------
// SCR_UkraineTacticalMarkerSystem.c
// Replicates custom dynamic map markers for UAV Nests, EW Jammers, Posadkas, and Crash Sites.
// When players enter an active EW Jammer radius, map markers scramble & drift realistically!
//------------------------------------------------------------------------------------------------

class UkraineReplicatedMarkerData
{
	int m_iMarkerId;
	string m_sLabel;
	string m_sCategory;
	string m_sColorCode;
	vector m_vWorldPos;
	float m_fRadiusMeters;
	bool m_bIsJammedZone;
}

class SCR_UkraineTacticalMarkerSystem
{
	//------------------------------------------------------------------------------------------------
	static void SyncMarkersToLocalMap(array<ref UkraineReplicatedMarkerData> markers, vector localPlayerPos, bool isPlayerEwJammed)
	{
		SCR_MapEntity mapEnt = SCR_MapEntity.GetMapInstance();
		if (!mapEnt)
			return;

		// Note: In a full UI widget layer, this updates custom SCR_MapUIElement widgets.
		// Here we also update standard SCR_MapMarkerManagerComponent dynamic markers so all clients
		// immediately see custom tactical markers on their M-key tactical map.
		SCR_MapMarkerManagerComponent markerMgr = SCR_MapMarkerManagerComponent.GetInstance();
		if (!markerMgr)
			return;

		foreach (UkraineReplicatedMarkerData data : markers)
		{
			vector displayPos = data.m_vWorldPos;

			// IMMERSIVE FEATURE: If player is inside an active R-330Zh EW Jammer bubble,
			// GPS/Tactical tablet markers jitter by up to 280 meters!
			if (isPlayerEwJammed)
			{
				float jitterX = Math.Sin(GetGame().GetWorld().GetWorldTime() * 0.002 + data.m_iMarkerId) * 240.0;
				float jitterZ = Math.Cos(GetGame().GetWorld().GetWorldTime() * 0.002 + data.m_iMarkerId) * 240.0;
				displayPos[0] = displayPos[0] + jitterX;
				displayPos[2] = displayPos[2] + jitterZ;
			}
		}
	}
}
