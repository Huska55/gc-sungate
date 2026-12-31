//! World-scoped registry tracking all active Stargate components for address lookup and UI.
class GC_SG_GateNetworkManager
{
	protected static ref array<GC_SG_StargateComponent> s_aGates = {};

	//------------------------------------------------------------------------------------------------
	static void RegisterGate(GC_SG_StargateComponent gate)
	{
		if (!gate)
			return;

		PruneInvalid();
		if (!s_aGates.Contains(gate))
			s_aGates.Insert(gate);
	}

	//------------------------------------------------------------------------------------------------
	static void UnregisterGate(GC_SG_StargateComponent gate)
	{
		if (!gate || !s_aGates)
			return;

		s_aGates.RemoveItem(gate);
	}

	//------------------------------------------------------------------------------------------------
	static void PruneInvalid()
	{
		if (!s_aGates)
		{
			s_aGates = {};
			return;
		}

		for (int i = s_aGates.Count() - 1; i >= 0; i--)
		{
			GC_SG_StargateComponent gate = s_aGates[i];
			if (!gate || !gate.GetOwner())
				s_aGates.Remove(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	static void GetAllGates(notnull out array<GC_SG_StargateComponent> outGates, bool onlyDiscoverable = false, GC_SG_StargateComponent excludeGate = null)
	{
		outGates.Clear();
		PruneInvalid();

		foreach (GC_SG_StargateComponent gate : s_aGates)
		{
			if (!gate || gate == excludeGate)
				continue;

			if (onlyDiscoverable && !gate.IsDiscoverable())
				continue;

			outGates.Insert(gate);
		}
	}

	//------------------------------------------------------------------------------------------------
	static GC_SG_StargateComponent FindGateByAddress(string rawAddress)
	{
		string normalized = GC_SG_GlyphRegistry.NormalizeAddress(rawAddress);
		if (normalized.IsEmpty())
			return null;

		PruneInvalid();
		foreach (GC_SG_StargateComponent gate : s_aGates)
		{
			if (gate && gate.GetNormalizedAddress() == normalized)
				return gate;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	static GC_SG_StargateComponent FindGateByName(string gateName)
	{
		if (gateName.IsEmpty())
			return null;

		PruneInvalid();
		foreach (GC_SG_StargateComponent gate : s_aGates)
		{
			if (gate && (gate.GetGateName() == gateName || gate.GetOwner().GetName() == gateName))
				return gate;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	static GC_SG_StargateComponent FindNearestGate(vector position, float maxDistance = 30.0)
	{
		PruneInvalid();
		GC_SG_StargateComponent bestGate;
		float bestDistSq = maxDistance * maxDistance;

		foreach (GC_SG_StargateComponent gate : s_aGates)
		{
			if (!gate || !gate.GetOwner())
				continue;

			float distSq = vector.DistanceSq(position, gate.GetOwner().GetOrigin());
			if (distSq <= bestDistSq)
			{
				bestDistSq = distSq;
				bestGate = gate;
			}
		}

		return bestGate;
	}

	//------------------------------------------------------------------------------------------------
	static GC_SG_StargateComponent FindGateByRplId(RplId rplId)
	{
		if (!rplId.IsValid())
			return null;

		RplComponent rplComp = RplComponent.Cast(Replication.FindItem(rplId));
		if (!rplComp)
			return null;

		IEntity entity = rplComp.GetEntity();
		if (!entity)
			return null;

		return GC_SG_StargateComponent.Cast(entity.FindComponent(GC_SG_StargateComponent));
	}
}
