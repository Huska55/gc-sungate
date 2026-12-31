//! Registry of the 39 Galactic Riftgate glyphs and address formatting helpers.
class GC_SG_GlyphRegistry
{
	static const int GLYPH_COUNT = 39;
	static const int ADDRESS_LENGTH = 6;
	static const float DEGREES_PER_GLYPH = 360.0 / 39.0;

	protected static const ref array<string> s_aGlyphCodes = {
		"TER", "CRT", "ARI", "LIB", "SER", "AQR", "PSC", "CET", "TAU",
		"ORI", "AUR", "PER", "CAM", "GEM", "CAN", "LEO", "VIR", "BOO",
		"COR", "SGP", "SCO", "SAG", "CAP", "AQL", "CYG", "PEG", "AND",
		"TRI", "LAC", "CEP", "CAS", "DRA", "UMJ", "UMN", "LYR", "DEL",
		"EQU", "CEN", "HYD"
	};

	//------------------------------------------------------------------------------------------------
	static string GetGlyphCode(int index)
	{
		if (index < 0 || index >= s_aGlyphCodes.Count())
			return "???";

		return s_aGlyphCodes[index];
	}

	//------------------------------------------------------------------------------------------------
	static string FormatGlyphLabel(int index)
	{
		string num;
		if (index < 10)
			num = string.Format("0%1", index);
		else
			num = index.ToString();

		return string.Format("%1 %2", num, GetGlyphCode(index));
	}

	//------------------------------------------------------------------------------------------------
	//! Returns ring Z rotation in degrees that aligns glyph index under top Chevron_0 (12 o'clock).
	static float GetRingAngleForGlyph(int index)
	{
		int wrapped = index % GLYPH_COUNT;
		if (wrapped < 0)
			wrapped += GLYPH_COUNT;

		// Glyph 0 is placed at U=0 (+X), so rotate +90 deg minus glyph offset to bring it to top (+Y).
		float angle = 90.0 - (wrapped * DEGREES_PER_GLYPH);
		while (angle < 0.0)
			angle += 360.0;
		while (angle >= 360.0)
			angle -= 360.0;

		return angle;
	}

	//------------------------------------------------------------------------------------------------
	//! Parses a 6-symbol address such as "26-06-14-31-11-29" into unique glyph indices (0..38).
	static bool ParseAddress(string raw, out array<int> outGlyphs)
	{
		if (!outGlyphs)
			outGlyphs = {};
		else
			outGlyphs.Clear();

		raw.TrimInPlace();
		if (raw.IsEmpty())
			return false;

		array<string> parts = {};
		raw.Split("-", parts, true);
		if (parts.Count() != ADDRESS_LENGTH)
			return false;

		for (int i = 0; i < ADDRESS_LENGTH; i++)
		{
			string token = parts[i];
			token.TrimInPlace();
			if (token.IsEmpty())
				return false;

			int value = token.ToInt();
			if (value == 0 && token != "0" && token != "00")
				return false;

			if (value < 0 || value >= GLYPH_COUNT)
				return false;

			if (outGlyphs.Contains(value))
				return false;

			outGlyphs.Insert(value);
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	static string FormatAddress(array<int> glyphs)
	{
		if (!glyphs || glyphs.IsEmpty())
			return "";

		string result;
		for (int i = 0; i < glyphs.Count(); i++)
		{
			if (i > 0)
				result += "-";

			int val = glyphs[i];
			if (val < 10)
				result += string.Format("0%1", val);
			else
				result += val.ToString();
		}

		return result;
	}

	//------------------------------------------------------------------------------------------------
	static string NormalizeAddress(string raw)
	{
		array<int> glyphs = {};
		if (!ParseAddress(raw, glyphs))
			return "";

		return FormatAddress(glyphs);
	}
}
