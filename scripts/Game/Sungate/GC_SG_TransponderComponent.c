[ComponentEditorProps(category: "GameScripted/Sungate", description: "Carryable ROC Return Transponder storing a team callsign, valid return code, and duress code.")]
class GC_SG_TransponderItemComponentClass : ScriptComponentClass
{
}

//! Carryable return transponder (issued to RG Team Leaders, 2ICs, Archaeologists, and Command staff).
class GC_SG_TransponderItemComponent : ScriptComponent
{
	[Attribute("RG-1", UIWidgets.EditBox, "Callsign transmitted to ROC Prime Control Room.")]
	protected string m_sTeamCallsign;

	[Attribute("4819", UIWidgets.EditBox, "Valid 4-digit return authorization code.")]
	protected string m_sAuthorizedCode;

	[Attribute("9110", UIWidgets.EditBox, "Silent duress code indicating hostile capture or hot gate.")]
	protected string m_sDuressCode;

	//------------------------------------------------------------------------------------------------
	string GetTeamCallsign()
	{
		return m_sTeamCallsign;
	}

	//------------------------------------------------------------------------------------------------
	string GetAuthorizedCode()
	{
		return m_sAuthorizedCode;
	}

	//------------------------------------------------------------------------------------------------
	string GetDuressCode()
	{
		return m_sDuressCode;
	}

	//------------------------------------------------------------------------------------------------
	//! Finds the first carried ROC Return Transponder inside a character's inventory.
	static GC_SG_TransponderItemComponent FindOnCharacter(IEntity characterEnt)
	{
		if (!characterEnt)
			return null;

		InventoryStorageManagerComponent inv = InventoryStorageManagerComponent.Cast(characterEnt.FindComponent(InventoryStorageManagerComponent));
		if (!inv)
			return null;

		array<IEntity> items = {};
		inv.GetItems(items);
		foreach (IEntity item : items)
		{
			if (!item)
				continue;

			GC_SG_TransponderItemComponent trans = GC_SG_TransponderItemComponent.Cast(item.FindComponent(GC_SG_TransponderItemComponent));
			if (trans)
				return trans;
		}

		return null;
	}
}
