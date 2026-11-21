# MQ2Memorize

MQ2Memorize is a MacroQuest plugin for EverQuest that loads one or more spells from your spellbook into specific spell gems with a single `/memorize` command.

## Quick start

Build the plugin against the MacroQuest checkout that matches your client, or use a compatible `MQ2Memorize.dll`. Place the DLL in your MacroQuest plugins directory and run the following commands in game. Substitute a spell from your character's spellbook if needed.

```text
/plugin MQ2Memorize
/memorize "Spirit of Wolf|gem1"
```

## Command examples

| Command | Action |
| --- | --- |
| `/memorize "Spirit of Wolf\|gem1"` | Memorize a spell by name in gem 1. |
| `/memorize "Spirit of Wolf" gem1` | Specify the gem as a separate argument. |
| `/memorize "Spirit of Wolf" 1` | Specify the gem as a bare number. |
| `/memorize "Spirit of Wolf"` | Use the default slot, gem 5. |
| `/memorize "Spirit of Wolf\|gem1" "Gate\|2"` | Load two spells into gems 1 and 2 in one request. |
| `/memorize "1234\|gem3"` | Look up spell ID 1234 in your spellbook and load it into gem 3. Substitute the ID of a spell you have scribed. |

Spell names must match the full name in your spellbook, including any rank suffix. Name matching is case-insensitive. Quote spell names with spaces and any argument that combines a spell and gem with a pipe.

Gem numbers are 1-based. If the parser finds no valid gem for a spell, it uses gem 5. Give each spell an explicit gem when sending several at once. If two spells target the same gem, the last one wins. If the same spell appears more than once, its last assignment wins. A spell missing from your spellbook causes the entire request to be rejected before any gems are changed.

## How requests run

The plugin attempts to stop movement before starting memorization and checks the requested gems for completion. If the spells are already in their requested slots, it reports that immediately. Otherwise, it reports completion once the gems match and closes the spellbook window if it is open.

The command runs asynchronously and accepts one request at a time. If a macro or Lua script needs to cast a spell immediately afterward, have it wait for the expected spell to appear in its gem. The timeout is 4 seconds plus 15 seconds for each requested gem that needs a change. Zoning clears the pending request.

## Credits

Inspired by [RedGuides MQ2Cast](https://github.com/RedGuides/MQ2Cast).
