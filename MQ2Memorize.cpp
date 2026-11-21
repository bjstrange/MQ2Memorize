// MQ2Memorize: memorize-only extraction inspired by RedGuides MQ2Cast.
// Original: https://github.com/RedGuides/MQ2Cast
// Keeps /memorize, multi-spell requests, spellbook lookup, movement stop,
// asynchronous memorization and completion/timeout handling.
#include <mq/Plugin.h>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

PreSetup("MQ2Memorize");
PLUGIN_VERSION(1.0);

namespace
{
	constexpr uint64_t MEM_TIMEOUT_PER_SPELL = 15000;
	constexpr uint64_t STOP_TIMEOUT = 4000;
	constexpr int DEFAULT_GEM = 5;

	SpellLoadout s_loadout{};
	bool s_pending = false;
	bool s_started = false;
	uint64_t s_deadline = 0;
	int s_spellCount = 0;

	void ClearRequest()
	{
		s_pending = false;
		s_started = false;
		s_deadline = 0;
		s_spellCount = 0;
		s_loadout = {};
		for (int i = 0; i < NUM_SPELL_GEMS; ++i)
			s_loadout.SpellId[i] = -1;
		strcpy_s(s_loadout.Name, "Mem a Spell");
		s_loadout.inuse = true;
	}

	EQ_Spell* FindBookSpell(const char* nameOrId)
	{
		if (!pLocalPC || !nameOrId || !*nameOrId)
			return nullptr;
		char* end = nullptr;
		long id = strtol(nameOrId, &end, 10);
		bool byId = end && *end == '\0' && end != nameOrId;
		for (int i = 0; i < NUM_BOOK_SLOTS; ++i)
		{
			int bookId = pLocalPC->GetSpellBook(i);
			if (bookId <= 0)
				continue;
			EQ_Spell* spell = GetSpellByID(bookId);
			if (spell && ((byId && bookId == id) || (!byId && !_stricmp(nameOrId, spell->Name))))
				return spell;
		}
		return nullptr;
	}

	int ParseGem(const char* token)
	{
		if (!token || !*token)
			return -1;
		if (!_strnicmp(token, "gem", 3))
			token += 3;
		char* end = nullptr;
		long n = strtol(token, &end, 10);
		return end != token && *end == '\0' && n >= 1 && n <= NUM_SPELL_GEMS
			? static_cast<int>(n - 1) : -1;
	}

	void MemorizeCommand(PlayerClient*, const char* line)
	{
		if (!pLocalPC || !pLocalPlayer || !pSpellBookWnd || !line || !*line)
		{
			WriteChatf("[MQ2Memorize] Usage: /mem \"Spell Name\" \"gem#\"");
			return;
		}
		if (s_pending)
		{
			WriteChatf("[MQ2Memorize] A memorization request is already running.");
			return;
		}
		ClearRequest();
		int argument = 1;
		while (true)
		{
			char token[MAX_STRING] = {};
			GetArg(token, line, argument++);
			if (!token[0])
				break;
			char* pipe = strchr(token, '|');
			int gem = -1;
			if (pipe)
			{
				*pipe++ = '\0';
				gem = ParseGem(pipe);
			}
			if (gem < 0)
			{
				char next[MAX_STRING] = {};
				GetArg(next, line, argument);
				gem = ParseGem(next);
				if (gem >= 0)
					++argument;
			}
			if (gem < 0)
				gem = DEFAULT_GEM - 1;

			EQ_Spell* spell = FindBookSpell(token);
			if (!spell)
			{
				WriteChatf("[MQ2Memorize] Spell not in spellbook: %s", token);
				ClearRequest();
				return;
			}
			// A spell cannot occupy two gems in the same request.
			for (int i = 0; i < NUM_SPELL_GEMS; ++i)
				if (s_loadout.SpellId[i] == spell->ID)
					s_loadout.SpellId[i] = -1;
			s_loadout.SpellId[gem] = spell->ID;
		}
		for (int i = 0; i < NUM_SPELL_GEMS; ++i)
			if (s_loadout.SpellId[i] > 0 && s_loadout.SpellId[i] != pLocalPC->GetMemorizedSpell(i))
				++s_spellCount;
		if (!s_spellCount)
		{
			WriteChatf("[MQ2Memorize] Spells already memorized.");
			return;
		}
		s_deadline = GetTickCount64() + STOP_TIMEOUT + MEM_TIMEOUT_PER_SPELL * s_spellCount;
		s_pending = true;
	}
}

PLUGIN_API void InitializePlugin()
{
	ClearRequest();
	AddCommand("/mem", MemorizeCommand);
}

PLUGIN_API void ShutdownPlugin()
{
	RemoveCommand("/mem");
	ClearRequest();
}

PLUGIN_API void OnEndZone()
{
	ClearRequest();
}

PLUGIN_API void OnPulse()
{
	if (!s_pending)
		return;
	if (!pLocalPC || !pLocalPlayer || !pSpellBookWnd || GetTickCount64() > s_deadline)
	{
		WriteChatf("[MQ2Memorize] Memorization aborted or timed out.");
		ClearRequest();
		return;
	}
	bool complete = true;
	for (int i = 0; i < NUM_SPELL_GEMS; ++i)
		if (s_loadout.SpellId[i] != -1 && s_loadout.SpellId[i] != pLocalPC->GetMemorizedSpell(i))
			complete = false;
	if (complete)
	{
		if (pSpellBookWnd->IsVisible())
			DoCommand(pLocalPlayer, "/book");
		ClearRequest();
		return;
	}
	if (s_started)
		return;
	if (gbMoving || pLocalPlayer->SpeedRun != 0.0f)
	{
		DoCommand(pLocalPlayer, "/keypress forward hold");
		DoCommand(pLocalPlayer, "/keypress forward");
		DoCommand(pLocalPlayer, "/keypress back hold");
		DoCommand(pLocalPlayer, "/keypress back");
		return;
	}
	pSpellBookWnd->MemorizeSet(s_loadout.SpellId, NUM_SPELL_GEMS);
	s_started = true;
}
