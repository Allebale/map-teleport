# Notes for Claude working on Map Teleport

- Allebale's mod (see the fork's CLAUDE.md in Allebale/sms-pc-port-remastered for the house rules: commit author,
  settings text, no variables named far or near, ask before releases).
- A release is made by the workflow when `mod/mod.ini`'s version has none yet: raise the version and update
  `RELEASE_NOTES.md`.
- Pictures: `mod/pictures/<name>.png`, 480x270, named after `game->area_name` (lower case, spaces as dashes).
  Super Mario Eclipse levels with none of their own show `eclipse.png`.

- **Languages (1.5.0, Dec 24):** src/lang.h + lang/<code>.json -> src/translations.h (tools/lang/make.py); T() for every
  line shown, N_() for table lines translated where used. Setting "language" (0 the game's). Places are matched by
  englishKey() (a Sunshine world's English name, the Swedish Eclipse names put back), never by the shown name.
  1.5.1 (Dec 26): Danish and Norwegian too (lang.h DA, NB; "no" as nb), and their Eclipse names in englishKey().
  1.5.2 (Dec 26): the fr, de, es, it, pl, pt-br Eclipse packs' names in englishKey() too (Sunshine places as each
  language's Sunshine pack names them), with and without their marks.

  1.7.0 (Dec 29): fi, uk, ru, ko, hi, ar. The last five's letters are the mod's own (the game's font for mods is Latin only):
  tools/lang/letters.py (run by make.py; needs uharfbuzz, freetype-py, Pillow) makes mod/letters/<code>.png and
  src/letter_tables.h from tools/lang/fonts (OFL), Hindi and Arabic words shaped to private characters; src/letters.h draws them
  (Arabic lines laid out from the right). say(), wide(), sayIn() in place of draw->text; TM() for the Mods menu's text (English
  in those five). The game gives a mod ASCII names only, so in those languages areaName() is the English name by area
  (kEclipseNames, englishName) and shownName() its translation. tests/languages_test.cpp + tools/lang/preview.py make pictures of it all.
  Also ja (Dec 29): its lines have U+200B between phrases (budoux, letters.py), where wrapText breaks them (letters::pieces); TM()-only
  lines need no translation in the six (make.py).
  And zh (Dec 29, simplified): names as sms-languages' zh pack has them (tools/world/text/zh.txt); U+200B between words by jieba.

- **Mods per level (1.6.0, Dec 29):** the Custom levels page, right: drawMods. Setting "level_mods.<level id without its
  version>" = "<mod>:off,<mod>:on"; modDefault() has the built-in ones (Christmas Mountain: brutal-mario off). switchMods()
  asks core->set_mod_on for each difference (`switched` keeps what was before), at the level's enter and at
  STAGE_START (in it or out of it), never while a stage loads: Brutal Mario loaded then crashed the game on Windows (1.6.0:
  one of the game's loading threads returned to null; the exact write not found). tests/level_mods_test.cpp runs it in a made-up game.

## Later (Allebale: "maybe later, not now")

- **Keep achievements on.** `game->warp` turns them off (`port_play_unchecked`, until the next file select). A
  mod changing a normal exit's destination (`SMS_EV_STAGE_LEAVING`) does not: the map could set the destination and
  the player then uses the pause menu's Exit Area. The other way (a game change in the fork so mod warps don't
  count) goes against Chase's rule and is mod-specific code in the game: warn first.

## Planned fixes (Allebale, Nov 26)

- **Custom levels in Super Mario Eclipse:** going to one from the Custom levels page works, but its Shine was saved
  as a regular Shine (the game's ext/levels flag sandbox doesn't hold in the Eclipse build). Make them fully work there.
- **Episode select in Super Mario Eclipse:** a custom level with episodes (the Arcade 2 levels, Christmas Mountain)
  crashes Eclipse on its episode select: the Better Sunshine Engine's constructExPaneForSelectScreen (bse/src/area.cpp
  211) panics for an area with no pane ID (area 11). Give area 11 one in the game's Eclipse glue, or keep BSE's
  select-screen hook out of extension areas (Nov 27 log).
- **PlayStation prompts:** "Triangle custom levels" should show the symbol (△), as X and O are drawn.

## Languages, 1.8.0 (Dec 30)

el, fa, tr, cs, vi, th (letters of their own; tr, cs and vi lines drawn whole in Nunito, Set.latin), id and is (the game's letters).
Icelandic too since Allebale's picture ("Bianco-hae?ir": the game's font for mods lacks ð and þ). ownText(): a custom level's name and
description from its level.ini in those languages (the game gives them in its fonts' codes). New ones go last in lang.h's enum: the setting "language" keeps their number. lang::ownLetters() in place of `>= UK`. Thai words by pythainlp, U+200B between.
