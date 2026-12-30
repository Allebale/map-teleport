// Map Teleport: a map of Isle Delfino, opened in a stage (N, or a controller button), with every
// level the save file has reached on it; choose one and Mario is taken there, as a warp pipe would.
// No episodes to choose: a Super Mario Sunshine world goes to the one its episode select offers
// first, the plaza as the story has it, other levels to where they were first been to.
//
// Which levels: the ones this save file has been to since the mod was on (the mod's own file for
// each save file of each game, written at once), and in Super Mario Sunshine also every world the
// file has a Shine of. Super Mario Eclipse numbers its stages its own way, so there only the levels
// been to. A setting opens every level.
//
// The map is the mod's own: Isle Delfino drawn from circles, each level's place on it found by its
// name (game->area_name); a level whose name is not known goes in a list at the map's side. The
// panel at its side shows the level's picture (pictures/<name>.png, the player's own screenshots),
// whether it is reached, and in Super Mario Sunshine its Shines, coin record and a few words.
#include <cstddef>
#include <sms_mod.hpp>

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#undef near
#undef far
#else
#include <dirent.h>
#endif

#include "lang.h"
#include "translations.h"
#include "letter_tables.h"

namespace {

// text in the player's language (lang.h)
const char* T(const char* en) { return lang::tr(kTranslations, sizeof kTranslations / sizeof *kTranslations, en); }
// the same for the game's own menus (the Mods menu's settings): in English in a language whose letters the game's
// font for mods lacks (letters.h: those are drawn by this mod, on its own pages)
const char* TM(const char* en) { return lang::ownLetters(lang::now()) ? en : T(en); }
const letters::Set* letterSet()
{
	switch (lang::now()) {
	case lang::UK: return &letters::kSet_uk;
	case lang::RU: return &letters::kSet_ru;
	case lang::KO: return &letters::kSet_ko;
	case lang::HI: return &letters::kSet_hi;
	case lang::AR: return &letters::kSet_ar;
	case lang::JA: return &letters::kSet_ja;
	case lang::ZH: return &letters::kSet_zh;
	case lang::EL: return &letters::kSet_el;
	case lang::FA: return &letters::kSet_fa;
	case lang::TR: return &letters::kSet_tr;
	case lang::CS: return &letters::kSet_cs;
	case lang::VI: return &letters::kSet_vi;
	case lang::TH: return &letters::kSet_th;
	case lang::IS: return &letters::kSet_is;
	}
	return nullptr;
}

// Christmas Mountain's name and description on the Custom levels page (ownText)
static const char* const kLevelTexts[] = {N_("Santas Village"),
                                          N_("Help Santa save Christmas from Browser Jr. Visit a snowy Christmas village and Santa's Workshop.")};

// Places' names, for the languages whose packs' names the game can't give a mod (it gives ASCII only): Super Mario
// Eclipse's levels by area (its src/stage.cpp), Super Mario Sunshine's by englishName(), then T().
struct AreaName {
	unsigned char area;
	const char* name;
};
const AreaName kEclipseNames[] = {
    {61, N_("Erto Rock")}, {81, N_("Erto Rock")}, {62, N_("Lighthouse Island")}, {79, N_("Lighthouse Island")}, {82, N_("Lighthouse Island")},
    {63, N_("Warship Island")}, {83, N_("Warship Island")}, {64, N_("Hotel Lacrima")}, {65, N_("Hotel Lacrima")}, {66, N_("Hotel Lacrima")},
    {84, N_("Hotel Lacrima")}, {89, N_("Hotel Lacrima")}, {67, N_("Pianta Pit")}, {68, N_("Daisy Cruiser")}, {85, N_("Daisy Cruiser")},
    {69, N_("Mario's Dream")}, {70, N_("Lancia Fredda Peaks")}, {86, N_("Lancia Fredda Peaks")}, {71, N_("Vaporwave")}, {87, N_("Vaporwave")},
    {72, N_("Yoshi Village")}, {88, N_("Yoshi Village")}, {74, N_("Red Lily City")}, {90, N_("Red Lily City")}, {75, N_("Peach Beach")},
    {91, N_("Peach Beach")}, {76, N_("Spettro Casino")}, {92, N_("Spettro Casino")}, {77, N_("Peach's Castle")}, {78, N_("Isle Delfino")},
    {80, N_("Tutorial")},
};

// Where each level is on the map (the place of its name, a part of it in lower case), in the map's
// own picture: 1460 x 1095, from its top left
struct Spot {
	const char* key;
	float x, y;
};
// (more particular names first: "pianta pit" before "pianta")
const Spot kSpots[] = {
    // Super Mario Sunshine's
    {"airstrip", 1165, 530}, {"plaza", 1015, 632}, {"bianco", 848, 497}, {"ricco station", 850, 650}, {"ricco", 795, 610},
    {"gelato", 678, 483}, {"pinna", 503, 783}, {"sirena", 468, 560}, {"pianta pit", 760, 415}, {"pianta", 780, 362},
    {"noki", 532, 362}, {"corona", 947, 442},
    // Super Mario Eclipse's island
    {"lacrima", 710, 289}, {"rugiv", 797, 271}, {"warship", 882, 298}, {"arido", 995, 353}, {"erto", 1044, 463},
    {"crypt", 912, 537}, {"fire shrine", 985, 553}, {"giovane", 740, 522}, {"sonnolento", 642, 347},
    {"arcobaleno", 454, 443}, {"marea", 638, 655}, {"lighthouse", 657, 747}, {"delfino express", 1090, 600},
    {"peach beach", 770, 905}, {"peach", 1250, 640},
    // and the worlds the Daisy Cruiser sails to, round it
    {"daisy", 925, 872}, {"dream", 830, 985}, {"spettro", 920, 1015}, {"vaporwave", 1015, 1000}, {"lancia", 1095, 950},
    {"red lily", 1110, 860}, {"redlily", 1110, 860}, {"yoshi village", 1040, 800},
};
const float kPicW = 1460.0f, kPicH = 1095.0f;

// The island, as circles (x, y, radius in the picture's units): the dolphin's body, its fin, its tail
// and the small islands
const float kLand[][3] = {
    // the back, tail to head
    {425, 705, 30},  {420, 640, 40},  {440, 560, 50},  {480, 480, 58},  {545, 410, 64},  {625, 360, 68},
    {715, 330, 70},  {800, 320, 70},  {880, 335, 66},  {955, 370, 62},  {1010, 420, 58}, {1045, 480, 54},
    {1055, 545, 48}, {1040, 605, 40}, {1015, 640, 30}, {950, 445, 60},
    // the fin
    {745, 260, 40},  {720, 215, 30},  {705, 180, 18},
    // the belly
    {520, 560, 56},  {600, 520, 62},  {690, 500, 66},  {780, 520, 68},  {870, 520, 66},  {950, 520, 58},
    {600, 610, 48},  {700, 600, 56},  {790, 600, 60},  {880, 600, 56},  {960, 610, 48},  {520, 640, 40},
    {750, 660, 40},  {830, 655, 40},  {990, 640, 36},
    // the tail's fluke and Pinna Park
    {455, 790, 40},  {505, 805, 46},  {555, 790, 34},  {470, 845, 28},
    // Lighthouse Island, Marea Reef, the Airstrip
    {657, 747, 22},  {638, 655, 14},  {1165, 530, 30}, {1200, 560, 18},
    // the cruiser's harbour and Peach's Castle
    {900, 870, 16},  {925, 872, 18},  {950, 875, 16},  {1250, 640, 22},
};

// The game's choice of episode as it would (the plaza, Hotel Delfino, Pinna Park's park, Casino
// Delfino: their episode follows the story)
const int kStoryEpisode = 255;

// Super Mario Sunshine's own tables (the decomp's System/StageUtil.cpp and GC2D/ShineTable.hpp), kept
// here: the game's api->world answers only when no code mod is on, and this works with one on too.
// An area's world (0 the Airstrip, 1 the plaza, 2 to 8 the seven worlds, 9 Corona Mountain).
const unsigned char kShineStage[61] = {
    0, 1, 2, 3, 4, 5, 6, 6, 7, 8, 9, 1, 1, 5, 6, 1, 8, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 1, 3,
    8, 4, 4, 5, 5, 5, 5, 5, 5, 6, 5, 7, 7, 8, 8, 2, 2, 3, 3, 5, 6, 9, 1, 1, 2, 6, 8, 5, 3, 9,
};
const int kWorldArea[10] = {0, 1, 2, 3, 4, 5, 6, 8, 9, 52}; // the area each world is entered by
// each world's eight episodes' Shines (worlds 2 to 8)
const unsigned char kEpisodeShines[7][8] = {
    {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07}, // Bianco Hills
    {0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11}, // Ricco Harbor
    {0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B}, // Gelato Beach
    {0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25}, // Pinna Park
    {0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F}, // Sirena Beach
    {0x3C, 0x41, 0x3E, 0x3D, 0x40, 0x3F, 0x42, 0x43}, // Pianta Village
    {0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39}, // Noki Bay
};
// each world's other three Shines (the 100 coins' and the blue coins')
const unsigned char kEtcShines[7][3] = {
    {0x64, 0x08, 0x09}, {0x65, 0x12, 0x13}, {0x66, 0x1C, 0x1D}, {0x67, 0x26, 0x27},
    {0x68, 0x30, 0x31}, {0x6A, 0x44, 0x45}, {0x69, 0x3A, 0x3B},
};
int shineStage(int area) { return area >= 0 && area < 61 ? kShineStage[area] : -1; }
// SMS_AREA_*, as api->world's area_kind
int areaKind(int area)
{
	const int w = shineStage(area);
	if (w < 0)
		return SMS_AREA_NONE;
	if (area == 15)
		return SMS_AREA_TITLE;
	if (w == 0)
		return SMS_AREA_AIRSTRIP;
	if (w == 9)
		return SMS_AREA_FINAL;
	if (area > 0x14 && area < 0x35)
		return SMS_AREA_SECRET;
	if (w == 1)
		return SMS_AREA_PLAZA;
	const bool entry = area == 2 || area == 3 || area == 4 || area == 5 || area == 6 || area == 8 || area == 9;
	return entry ? SMS_AREA_WORLD : SMS_AREA_WORLD_PART;
}
int worldOf(int area)
{
	const int w = shineStage(area);
	return w >= 0 && w <= 9 && area != 15 ? kWorldArea[w] : -1;
}
// a world's episode Shines (by the area it is entered by), or null
const unsigned char* episodeShines(int area)
{
	const int w = shineStage(area);
	return w >= 2 && w <= 8 && area != 15 ? kEpisodeShines[w - 2] : nullptr;
}

// Super Mario Eclipse's own levels (its src/stage.cpp, initializeStageInfo, v1.1): their areas (not the
// secret courses: they are places of their own on the map), their
// Shines (the episodes', then the 100 coins' and the others its episode select shows) and their coin
// record (src/stage/record.cpp: flag 0x20005 + it; -1 none kept: Pianta Pit, the Daisy Cruiser)
struct EclipseLevel {
	unsigned char areas[6];  // 0 ends
	unsigned char first, n;  // Shines first .. first + n - 1
	unsigned char coins;     // its 100 coins' Shine
	signed char record;
};
const EclipseLevel kEclipseLevels[] = {
    {{61}, 120, 10, 207, 9},              // Erto Rock
    {{62, 79}, 130, 10, 208, 10},         // Lighthouse Island
    {{63}, 140, 10, 209, 11},             // Warship Island
    {{64, 65, 66}, 150, 10, 210, 12}, // Hotel Lacrima
    {{67}, 160, 6, 211, -1},                  // Pianta Pit
    {{68}, 166, 5, 212, -1},              // the Daisy Cruiser
    {{69}, 171, 4, 213, 16},                  // Mario's Dream
    {{70}, 175, 4, 214, 17},              // Lancia Fredda
    {{71}, 179, 4, 215, 18},              // Vaporwave
    {{72}, 183, 4, 216, 19},              // Yoshi Village
    {{74}, 187, 4, 217, 20},              // Red Lily City
    {{75}, 191, 4, 218, 21},              // Peach Beach
    {{76}, 195, 4, 219, 22},              // Spettro Casino
};
const EclipseLevel* eclipseLevel(int area)
{
	for (size_t i = 0; i < sizeof kEclipseLevels / sizeof *kEclipseLevels; i++)
		for (int j = 0; j < 6 && kEclipseLevels[i].areas[j]; j++)
			if (kEclipseLevels[i].areas[j] == area)
				return &kEclipseLevels[i];
	return nullptr;
}
// a Shine's flag: Better Sunshine Engine keeps those past the game's 120 elsewhere (its
// shine/extendcount.cpp, shineGetClamper)
uint32_t shineFlag(int shine)
{
	return shine < 0x78 ? 0x10000u + (uint32_t)shine : 0x60040u + (uint32_t)(shine - 0x78);
}

std::string lower(const std::string& s)
{
	std::string o = s;
	for (size_t i = 0; i < o.size(); i++)
		o[i] = (char)tolower((unsigned char)o[i]);
	return o;
}

struct Entry {
	std::string label;
	int area, episode;
};

struct Place {
	std::string name;
	std::vector<int> areas; // the main one first
	int world = -1;         // Super Mario Sunshine's world (api->world), or -1
	float x = 0, y = 0;     // on the map, 0..1
	bool onMap = false;     // its name is known (else in the side list)
	bool open  = false;     // reached
	std::vector<Entry> entries;
};

// A custom level's own music: a GameCube disc stream (DTK ADPCM, .adp: 32-byte blocks of 28 stereo samples, 48,000 a
// second), as level hacks bring them, made 16-bit stereo PCM. Empty when it can't be read.
const int kStreamRate = 48000;
std::vector<int16_t> readStream(const std::string& path)
{
	std::vector<int16_t> out;
	FILE* f = fopen(path.c_str(), "rb");
	if (!f)
		return out;
	static const int kFilter[4][2] = {{0, 0}, {60, 0}, {115, -52}, {98, -55}};
	unsigned char block[32];
	int last[2][2] = {{0, 0}, {0, 0}}; // each side's two samples before, in 26.6
	const size_t kMost = (size_t)kStreamRate * 2 * 599; // (the game takes ten minutes)
	while (out.size() < kMost && fread(block, 1, 32, f) == 32)
		for (int i = 0; i < 28; i++)
			for (int side = 0; side < 2; side++) {
				const int head = block[side], byte = block[4 + i], shift = head & 15;
				int sample = side ? byte >> 4 : byte & 15;
				sample = (sample >= 8 ? sample - 16 : sample) * 4096;
				int before = (last[side][0] * kFilter[head >> 4 & 3][0] + last[side][1] * kFilter[head >> 4 & 3][1] + 32) >> 6;
				before = before > 0x1fffff ? 0x1fffff : before < -0x200000 ? -0x200000 : before;
				const int now = (sample >> shift) * 64 + before;
				last[side][1] = last[side][0], last[side][0] = now;
				const int pcm = now >> 6;
				out.push_back((int16_t)(pcm > 32767 ? 32767 : pcm < -32768 ? -32768 : pcm));
			}
	fclose(f);
	return out;
}
// The game's audio->play_music (Allebale's game; its place is right after this SDK's SmsAudioApi): music of a mod's own.
struct AudioWithMusic {
	SmsAudioApi audio;
	int (*play_music)(const int16_t* lr, int frames, int rate, int loop_from, float volume);
};
const uint32_t kMusicShineGet = 0x8001000Au, kMusicMiss = 0x8001000Cu, kMusicGameOver = 0x80010028u; // MSD_BGM_*

} // namespace

struct MapTeleport : sms::Mod {
	using sms::Mod::Mod;

	int openKey = -1;
	int kUp = -1, kDown = -1, kLeft = -1, kRight = -1;
	int teleportKey = -1, closeKey = -1;
	double guideFrom = -1; // the keyboard guide shown since (the Mods menu's "How to set the keyboard keys")
	bool waitRelease = false; // closed: the game sees nothing until every button is let go

	bool shown   = false; // the map is up
	bool leaving = false; // a teleport asked: the controls kept until the stage changes
	double leftAt = 0;
	// Going back from an episode select a teleport opened: the stage it left, while the select may still
	// be up (backArmed); B pressed there (goingBack): the game has no way back, so the select is closed
	// with A (the episode on its cursor) and, the moment that episode loads, a teleport back is asked
	int backArea = -1, backEpisode = -1;
	bool backArmed = false, goingBack = false, bHeld = true;
	int pressFrames = 0;
	// going back: the openings of the episode passed through and of the stage gone back to are skipped
	// (B pressed for the player, as skipping one by hand, until the stage starts); returning: on the way
	bool skipping = false, returning = false;
	double skipFrom = 0;
	int sel = 0;
	// the Custom levels page (the game's api->levels): the levels installed, the one chosen
	int page = 0; // 0 the map, 1 custom levels
	std::vector<SmsLevelInfo> levels;
	std::vector<std::pair<float, int> > levelRating; // each level's players' rating (average, votes; 0 votes: none), rating.txt the launcher writes
	// what each level needs and the player lacks: "Christmas Additions 1.8.1" (none: it can be entered)
	std::vector<std::vector<std::string> > levelMissing;
	// The mods a level needs that are installed but switched off (each its id and name): switched on as Mario goes there
	// and off again once he is out of it (core->set_mod_on, for this session only; Allebale, Dec 17)
	std::vector<std::vector<std::pair<std::string, std::string> > > levelOff;
	// The player's own choice of mods for a level (the Custom levels page, right; Allebale, Dec 29): the setting
	// "level_mods.<level>" = "<mod>:off,<mod>:on", the others as the Mods menu has them. For this session's stay only:
	// `switched` is each mod changed for the level Mario is in, and whether it was on before.
	struct InstalledMod {
		std::string id, name;
	};
	std::vector<InstalledMod> installed; // beside this mod's folder, by name (this mod left out)
	std::map<std::string, bool> switched;
	bool modsOpen = false;               // the page's list of mods up, for the level chosen
	int modSel = 0, modTop = 0;
	enum { AS_MENU, ALWAYS_OFF, ALWAYS_ON };
	bool canSwitchMods() const
	{
		return core().size >= offsetof(SmsCoreApi, set_mod_on) + sizeof(void*) && core().set_mod_on;
	}
	bool isOn(const std::string& id) const { return core().is_loaded && core().is_loaded(id.c_str()); }
	// a level's name for its setting: its id without the World editor file's version ("christmas-mountain-177")
	static std::string levelKey(const SmsLevelInfo& l)
	{
		std::string k = lower(l.id);
		size_t end = k.size();
		while (end > 0 && isdigit((unsigned char)k[end - 1]))
			end--;
		if (k.size() - end >= 3 && end > 1 && k[end - 1] == '-')
			k.erase(end - 1);
		return k;
	}
	// what a level's mods start as: Christmas Mountain without Brutal Mario's gore
	static int modDefault(const SmsLevelInfo& l, const std::string& id)
	{
		const std::string k = lower(l.id) + " " + lower(l.name);
		const bool mountain = k.find("christmas-mountain") != std::string::npos || k.find("christmas mountain") != std::string::npos ||
		                      k.find("santas-village") != std::string::npos || k.find("santas village") != std::string::npos;
		return mountain && id == "brutal-mario" ? ALWAYS_OFF : AS_MENU;
	}
	// "<mod>:off,<mod>:on" as saved for a level
	std::map<std::string, int> modChoices(const SmsLevelInfo& l) const
	{
		std::map<std::string, int> out;
		const char* saved = config().get_string(handle(), ("level_mods." + levelKey(l)).c_str(), "");
		std::string one;
		for (const char* c = saved ? saved : ""; ; c++) {
			if (*c && *c != ',') {
				one += *c;
				continue;
			}
			const size_t cut = one.find(':');
			if (cut != std::string::npos) {
				const std::string v = one.substr(cut + 1);
				out[one.substr(0, cut)] = v == "off" ? ALWAYS_OFF : v == "on" ? ALWAYS_ON : AS_MENU;
			}
			one.clear();
			if (!*c)
				return out;
		}
	}
	int modChoice(const SmsLevelInfo& l, const std::string& id) const
	{
		const std::map<std::string, int> all = modChoices(l);
		const std::map<std::string, int>::const_iterator it = all.find(id);
		return it == all.end() ? modDefault(l, id) : it->second;
	}
	void setModChoice(const SmsLevelInfo& l, const std::string& id, int choice)
	{
		std::map<std::string, int> all = modChoices(l);
		all[id] = choice;
		if (choice == modDefault(l, id))
			all.erase(id);
		std::string text;
		for (std::map<std::string, int>::const_iterator it = all.begin(); it != all.end(); ++it)
			text += (text.empty() ? "" : ",") + it->first + (it->second == ALWAYS_OFF ? ":off" : it->second == ALWAYS_ON ? ":on" : ":menu");
		config().set_string(handle(), ("level_mods." + levelKey(l)).c_str(), text.c_str());
		if (config().save)
			config().save(handle());
	}
	// whether a mod is on outside the level (as the Mods menu has it)
	bool onBefore(const std::string& id) const
	{
		const std::map<std::string, bool>::const_iterator it = switched.find(id);
		return it == switched.end() ? isOn(id) : it->second;
	}
	bool levelNeeds(int level, const std::string& id) const
	{
		return level >= 0 && level < (int)levelNeed.size() && levelNeed[level].count(id) != 0;
	}
	// The mods as the level (-1: none, as the Mods menu has them) wants them, at the next frame. `entering`: going there
	// from the map, so what it needs is switched on too. (Once a frame: is_loaded says so only from the next.)
	void switchMods(int level, bool entering = false)
	{
		if (!canSwitchMods() || (level < 0 && switched.empty()))
			return;
		if (installed.empty())
			readInstalled();
		std::map<std::string, bool> now;
		for (size_t i = 0; i < installed.size(); i++) {
			const std::string& id = installed[i].id;
			const bool on = isOn(id), before = onBefore(id);
			bool want = before;
			if (level >= 0 && level < (int)levels.size()) {
				if (levelNeeds(level, id))
					want = before || entering || switched.count(id) != 0;
				else {
					const int c = modChoice(levels[level], id);
					want = c == ALWAYS_OFF ? false : c == ALWAYS_ON ? true : before;
				}
			}
			if (want != on && core().set_mod_on(handle(), id.c_str(), want ? 1 : 0))
				info("%s switched %s %s", id.c_str(), want ? "on" : "off", level >= 0 ? "for the level" : "again, out of the level");
			if (want != before)
				now[id] = before;
		}
		switched = now;
	}
	// the mods installed: the folders beside this mod's with a mod.ini, by name
	void readInstalled()
	{
		installed.clear();
		const std::string own = core().mod_dir ? core().mod_dir(handle()) : "";
		const size_t cut = own.find_last_of("/\\");
		if (cut == std::string::npos)
			return;
		const std::string dir = own.substr(0, cut), self = own.substr(cut + 1);
		std::vector<std::string> folders;
#ifdef _WIN32
		WIN32_FIND_DATAA f;
		HANDLE h = FindFirstFileA((dir + "/*").c_str(), &f);
		if (h != INVALID_HANDLE_VALUE) {
			do
				folders.push_back(f.cFileName);
			while (FindNextFileA(h, &f));
			FindClose(h);
		}
#else
		if (DIR* d = opendir(dir.c_str())) {
			while (const dirent* e = readdir(d))
				folders.push_back(e->d_name);
			closedir(d);
		}
#endif
		for (size_t i = 0; i < folders.size(); i++) {
			if (folders[i].empty() || folders[i][0] == '.' || folders[i] == self || !fileThere(dir + "/" + folders[i] + "/mod.ini"))
				continue;
			InstalledMod m;
			m.id   = modInfo(folders[i], "id");
			m.name = modInfo(folders[i], "name");
			if (m.id.empty())
				m.id = folders[i];
			if (m.name.empty())
				m.name = m.id;
			const char* me = core().mod_id ? core().mod_id(handle()) : "map-teleport";
			if (m.id != (me ? me : ""))
				installed.push_back(m);
		}
		std::sort(installed.begin(), installed.end(), [](const InstalledMod& a, const InstalledMod& b) { return lower(a.name) < lower(b.name); });
	}
	static bool fileThere(const std::string& path)
	{
		FILE* f = fopen(path.c_str(), "r");
		if (f)
			fclose(f);
		return f != nullptr;
	}
	std::vector<std::set<std::string> > levelNeed; // the ids of the mods each level needs
	int levelSel = 0, levelTop = 0;
	int levelsKey = -1;
	int afterShineKey = -1; // the keyboard's key for After a Shine (key.after_shine; the port's Q is X too)
	std::map<std::string, SmsImage> pictures; // each level's picture (0: none), loaded once
	// The custom level Mario is in, as its level.ini asks (the launcher writes these for level hacks): stageN_music, the
	// track in its folder that stage plays in place of the game's music, stageN_music_volume (percent), stageN_music_loop
	// (the sample it goes back to at its end, its start if not said), and yoshi_egg = 1,
	// Yoshi's eggs there whatever Shines the level's own save has. Looked up once a stage, when first asked for.
	int stageEpisode = -1;    // the stage of the level loading or playing
	bool stageLooked = false; // looked up for it
	std::string stageTrack;
	float stageVolume = 1;
	int stageLoop = 0;        // the sample the track goes back to at its end (stageN_music_loop)
	bool stageEgg = false, trackOn = false;
	uint32_t stageMusic = 0;  // the game's own music for the stage, left out while the track plays
	const AudioWithMusic* musicApi() const
	{
		const SmsApi* a = &api();
		if (!SMS_API_HAS(a, audio) || !a->audio || a->audio->size < offsetof(AudioWithMusic, play_music) + sizeof(void*))
			return nullptr;
		const AudioWithMusic* m = reinterpret_cast<const AudioWithMusic*>(a->audio);
		return m->play_music ? m : nullptr;
	}
	void stageLook()
	{
		if (stageLooked)
			return;
		stageLooked = true, stageTrack.clear(), stageVolume = 1, stageLoop = 0, stageEgg = false;
		const SmsLevelsApi* lv = levelsApi();
		if (!lv || stageEpisode < 0 || lv->count() <= 0) // (count: the game's list read again, for current)
			return;
		SmsLevelInfo l = SmsLevelInfo();
		l.size = sizeof l;
		const int index = lv->current();
		if (index < 0 || !lv->info(index, &l) || !l.folder[0])
			return;
		FILE* f = fopen((std::string(l.folder) + "/level.ini").c_str(), "r");
		if (!f)
			return;
		char line[512], track[32], volume[40], loop[40];
		snprintf(track, sizeof track, "stage%d_music", stageEpisode);
		snprintf(volume, sizeof volume, "stage%d_music_volume", stageEpisode);
		snprintf(loop, sizeof loop, "stage%d_music_loop", stageEpisode);
		while (fgets(line, sizeof line, f)) {
			char key[64], value[256];
			if (sscanf(line, " %63[^= ] = %255[^\r\n]", key, value) != 2)
				continue;
			if (!strcmp(key, track) && !strpbrk(value, "/\\:")) // (a file in its own folder)
				stageTrack = std::string(l.folder) + "/" + value;
			else if (!strcmp(key, volume))
				stageVolume = fminf(fmaxf((float)atof(value) / 100.0f, 0.0f), 1.0f);
			else if (!strcmp(key, loop))
				stageLoop = atoi(value) > 0 ? atoi(value) : 0;
			else if (!strcmp(key, "yoshi_egg"))
				stageEgg = atoi(value) != 0;
		}
		fclose(f);
		if (!stageTrack.empty() && !musicApi())
			stageTrack.clear(), info("%s has music of its own, but this game can't play it", l.name);
	}
	void trackStart()
	{
		stageLook();
		if (trackOn || stageTrack.empty())
			return;
		const std::vector<int16_t> pcm = readStream(stageTrack); // (the game keeps a copy)
		trackOn = pcm.size() >= 4 && musicApi()->play_music(&pcm[0], (int)(pcm.size() / 2), kStreamRate, stageLoop < (int)(pcm.size() / 2) ? stageLoop : 0, stageVolume) != 0;
		if (trackOn)
			info("music: %s, %d s", stageTrack.c_str(), (int)(pcm.size() / 2 / kStreamRate));
		else
			info("music: could not play %s", stageTrack.c_str()), stageTrack.clear();
	}
	void trackStop()
	{
		if (trackOn && musicApi())
			musicApi()->play_music(nullptr, 0, 0, 0, 0);
		trackOn = false;
	}
	void stageForget(int episode) { trackStop(), stageEpisode = episode, stageLooked = false, stageTrack.clear(), stageEgg = false, stageMusic = 0; }

	int lastDir = 0;
	double nextRepeat = 0;
	uint16_t prevHeld = 0;
	std::vector<Place> places;
	std::set<std::pair<int, int> > visited; // (area, episode) this save file has been to
	int fileLoaded = -2;
	// Super Mario Eclipse's levels it keeps no coin record of (Pianta Pit, the Daisy Cruiser; Corona
	// Mountain's is Erto Rock's there): the mod's own, by the level's main area
	std::map<int, int> ownRecords;

	// ---------------------------------------------------------- the game

	const SmsWorldApi* world() const
	{
		const SmsApi* a = &api();
		return SMS_API_HAS(a, world) ? a->world : nullptr;
	}
	const SmsFilesApi* files() const
	{
		const SmsApi* a = &api();
		return SMS_API_HAS(a, files) ? a->files : nullptr;
	}
	// the game's custom levels (World editor levels installed), or null: api->levels, its magic checked
	const SmsLevelsApi* levelsApi() const
	{
		const SmsApi* a = &api();
		return SMS_API_HAS(a, levels) && a->levels && a->levels->magic == SMS_LEVELS_MAGIC ? a->levels : nullptr;
	}
	// After a Shine in a custom level with episodes: its next episode, or back to Delfino Plaza (the game's
	// api->levels set_after_shine; a game without it: none, and the page doesn't offer it)
	const SmsLevelsApi* afterShineApi() const
	{
		const SmsLevelsApi* lv = levelsApi();
		return lv && lv->size >= offsetof(SmsLevelsApi, after_shine) + sizeof lv->after_shine && lv->set_after_shine ? lv : nullptr;
	}
	bool afterShineNext() const { return setting("after_shine", 1) != 0; }
	void applyAfterShine() const
	{
		if (const SmsLevelsApi* lv = afterShineApi())
			lv->set_after_shine(afterShineNext() ? 1 : 0);
	}
	// the button that changes it (the game's X: Xbox's and GameCube's X, PlayStation's Square, Switch's Y)
	std::string afterShineButtonName() const
	{
		switch (setting("prompts", 0)) {
		case 1: return T("Square");
		case 2: return "Y";
		case 4: return afterShineKey > 0 ? keyLabel(afterShineKey) : std::string("Q");
		default: return "X";
		}
	}

	// A level's name and description for the page in a language with letters of the mod's own: the game gives them in its
	// own fonts' codes there. From its level.ini: the English, translated when the mod knows it (Christmas Mountain's),
	// else the level's own in the language when the mod has every letter of it.
	static bool canShow(const std::string& s)
	{
		const letters::Set* set = letterSet();
		for (const char* t = s.c_str(); *t;) {
			const uint32_t cp = letters::next(t);
			if (cp >= 0x80 && !(set && letters::find(*set, cp)))
				return false;
		}
		return !s.empty();
	}
	void ownText(SmsLevelInfo& l, std::string& description) const
	{
		if (!lang::ownLetters(lang::now()) || !l.folder[0])
			return;
		FILE* f = fopen((std::string(l.folder) + "/level.ini").c_str(), "r");
		if (!f)
			return;
		std::string en[2], own[2];
		char line[1024];
		while (fgets(line, sizeof line, f)) {
			const std::string t = line;
			const size_t eq = t.find('=');
			if (eq == std::string::npos)
				continue;
			const size_t a = t.find_first_not_of(" \t", eq + 1), b = t.find_last_not_of(" \t\r\n"), e = t.find_last_not_of(" \t", eq - 1);
			if (a == std::string::npos || b < a || eq == 0 || e == std::string::npos)
				continue;
			const std::string k = t.substr(0, e + 1), v = t.substr(a, b - a + 1);
			for (int i = 0; i < 2; i++) {
				const std::string key = i ? "description" : "name";
				if (k == key)
					en[i] = v;
				else if (k.size() == key.size() + 3 && k.compare(0, key.size(), key) == 0 && (k[key.size()] == '_' || k[key.size()] == '.') &&
				         lang::fromCode(k.c_str() + key.size() + 1) == lang::now())
					own[i] = v;
			}
		}
		fclose(f);
		for (int i = 0; i < 2; i++) {
			const std::string known = en[i] == kLevelTexts[i] ? std::string(T(kLevelTexts[i])) : en[i];
			const std::string& use  = known != en[i] ? known : canShow(own[i]) ? own[i] : en[i];
			if (use.empty() || !canShow(use))
				continue;
			if (i)
				description = use;
			else if (use.size() < sizeof l.name)
				strcpy(l.name, use.c_str());
		}
	}
	std::vector<std::string> levelText; // each level's description, as the page shows it
	void readLevels()
	{
		applyAfterShine();
		levels.clear(), levelText.clear();
		const SmsLevelsApi* lv = levelsApi();
		if (!lv)
			return;
		const int n = lv->count();
		for (int i = 0; i < n; i++) {
			SmsLevelInfo info = SmsLevelInfo();
			info.size = sizeof info;
			if (lv->info(i, &info)) {
				levelText.push_back(info.description);
				ownText(info, levelText.back());
				levels.push_back(info);
			}
		}
		if (levelSel >= (int)levels.size())
			levelSel = levels.empty() ? 0 : (int)levels.size() - 1;
		levelMissing.clear(), levelOff.clear(), levelRating.clear(), levelNeed.clear();
		readInstalled();
		for (size_t i = 0; i < levels.size(); i++) {
			float avg = 0;
			int votes = 0;
			if (FILE* f = fopen((std::string(levels[i].folder) + "/rating.txt").c_str(), "r")) {
				char word[16];
				float v;
				while (fscanf(f, "%15s %f", word, &v) == 2) {
					if (!strcmp(word, "average")) avg = v;
					else if (!strcmp(word, "count")) votes = (int)v;
				}
				fclose(f);
			}
			levelRating.push_back(std::make_pair(avg, avg > 0 ? votes : 0));
			levelOff.push_back(std::vector<std::pair<std::string, std::string> >());
			levelNeed.push_back(std::set<std::string>());
			levelMissing.push_back(missingMods(levels[i], &levelOff.back(), &levelNeed.back()));
		}
	}
	// a dotted version's parts, compared: "1.10.0" is newer than "1.9.2"
	static bool olderThan(const std::string& have, const std::string& need)
	{
		int a[4] = {0, 0, 0, 0}, b[4] = {0, 0, 0, 0};
		sscanf(have.c_str(), "%d.%d.%d.%d", &a[0], &a[1], &a[2], &a[3]);
		sscanf(need.c_str(), "%d.%d.%d.%d", &b[0], &b[1], &b[2], &b[3]);
		for (int i = 0; i < 4; i++)
			if (a[i] != b[i])
				return a[i] < b[i];
		return false;
	}
	// a mod's version, from its mod.ini beside this mod's folder (the launcher keeps them together); "" not known
	std::string modVersion(const std::string& id) { return modInfo(id, "version"); }
	// a line of a mod's mod.ini (the mod's folder)
	std::string modInfo(const std::string& id, const char* what)
	{
		std::string dir = core().mod_dir ? core().mod_dir(handle()) : "";
		const size_t cut = dir.find_last_of("/\\");
		if (cut == std::string::npos)
			return "";
		FILE* f = fopen((dir.substr(0, cut) + "/" + id + "/mod.ini").c_str(), "r");
		if (!f)
			return "";
		char line[256];
		std::string version;
		while (fgets(line, sizeof line, f)) {
			std::string t = line;
			const size_t eq = t.find('=');
			if (eq == std::string::npos)
				continue;
			std::string k = t.substr(0, eq), v = t.substr(eq + 1);
			while (!k.empty() && (k[k.size() - 1] == ' ' || k[k.size() - 1] == '\t'))
				k.erase(k.size() - 1);
			while (!v.empty() && (v[0] == ' ' || v[0] == '\t'))
				v.erase(0, 1);
			while (!v.empty() && (v[v.size() - 1] == '\n' || v[v.size() - 1] == '\r' || v[v.size() - 1] == ' '))
				v.erase(v.size() - 1);
			if (k == what)
				version = v;
		}
		fclose(f);
		return version;
	}
	// The mods a level needs (its level.ini's modN = id|oldest version|name, the World editor's) that
	// aren't on, or are older: each as "Name 1.8.1"
	std::vector<std::string> missingMods(const SmsLevelInfo& l, std::vector<std::pair<std::string, std::string> >* off = nullptr, std::set<std::string>* needs = nullptr)
	{
		std::vector<std::string> out;
		FILE* f = l.folder[0] ? fopen((std::string(l.folder) + "/level.ini").c_str(), "r") : nullptr;
		if (!f)
			return out;
		char line[512];
		while (fgets(line, sizeof line, f)) {
			std::string t = line;
			if (t.compare(0, 3, "mod") != 0 || t.size() < 5 || t[3] < '0' || t[3] > '9')
				continue;
			const size_t eq = t.find('=');
			if (eq == std::string::npos)
				continue;
			std::string v = t.substr(eq + 1);
			while (!v.empty() && (v[0] == ' ' || v[0] == '\t'))
				v.erase(0, 1);
			while (!v.empty() && (v[v.size() - 1] == '\n' || v[v.size() - 1] == '\r' || v[v.size() - 1] == ' '))
				v.erase(v.size() - 1);
			const size_t a = v.find('|'), b = a == std::string::npos ? a : v.find('|', a + 1);
			if (b == std::string::npos)
				continue;
			const std::string id = v.substr(0, a), need = v.substr(a + 1, b - a - 1), name = v.substr(b + 1);
			if (needs)
				needs->insert(id);
			bool ok = core().is_loaded && core().is_loaded(id.c_str());
			if (ok && !need.empty()) {
				const std::string have = modVersion(id);
				ok = have.empty() || !olderThan(have, need); // (a version it can't read: let it be)
			}
			if (!ok && off && canSwitchMods() && !(core().is_loaded && core().is_loaded(id.c_str()))) {
				// installed (its mod.ini beside this mod's) and new enough, only switched off: switched on to go there
				const std::string have = modVersion(id);
				if (!have.empty() && (need.empty() || !olderThan(have, need))) {
					off->push_back(std::make_pair(id, name.empty() ? id : name));
					continue;
				}
			}
			if (!ok) {
				// installed and new enough, only switched off (and a game that can't switch it on for us)
				const std::string have = modVersion(id);
				const bool off = !(core().is_loaded && core().is_loaded(id.c_str())) && !have.empty() && (need.empty() || !olderThan(have, need));
				out.push_back((name.empty() ? id : name) + (off ? std::string(" (switched off)") : need.empty() ? std::string() : " " + need));
			}
		}
		fclose(f);
		return out;
	}
	// Super Mario Sunshine's map of its worlds (none in Super Mario Eclipse)
	bool sunshineWorlds() const
	{
		return !state().eclipse;
	}
	std::string areaName(int area) const
	{
		const char* n = game().area_name ? game().area_name(area) : "";
		if (!n || !*n || !packNamesLost() || (area == 11 && levelsApi() && levelsApi()->current() >= 0)) // (a custom level's own name)
			return n ? n : "";
		const char* en = englishName(worldOf(area));
		for (size_t i = 0; state().eclipse && i < sizeof kEclipseNames / sizeof *kEclipseNames; i++)
			if (kEclipseNames[i].area == area)
				en = kEclipseNames[i].name;
		return en ? en : n;
	}
	// the game plays in a language whose places' names come here without most of their letters (Finnish, Ukrainian,
	// Russian, Korean, Hindi, Arabic, Japanese)
	bool packNamesLost() const
	{
		const char* code = SMS_API_HAS(&game(), language) && game().language ? game().language() : getenv("SMS_LANGUAGE");
		return lang::fromCode(code) >= lang::FI;
	}
	// a place's name as shown
	std::string shownName(const Place& pl) const { return lang::now() >= lang::FI ? std::string(T(englishKey(pl).c_str())) : pl.name; }

	// ---------------------------------------------------------- text, in the game's font or the language's own letters

	mutable std::map<const letters::Set*, SmsImage> letterImages;
	SmsImage lettersFor(const letters::Set* set) const
	{
		std::map<const letters::Set*, SmsImage>::iterator it = letterImages.find(set);
		if (it == letterImages.end()) {
			it = letterImages.insert(std::make_pair(set, draw().image_load ? draw().image_load(handle(), set->file) : 0)).first;
			if (!it->second)
				core().log(handle(), SMS_LOG_WARN, "%s could not be read: the map is in English", set->file);
		}
		if (!it->second)
			lang::state().now = lang::EN;
		return it->second;
	}
	void say(float x, float y, float size, SmsColor c, int flags, const char* text) const
	{
		const letters::Set* set = letterSet();
		const SmsImage im       = set && letters::own(*set, text) ? lettersFor(set) : 0;
		if (im)
			letters::text(draw(), *set, im, x, y, size, c, flags, text);
		else
			draw().text(x, y, size, c, flags, text);
	}
	float wide(float size, const char* text) const
	{
		const letters::Set* set = letterSet();
		return set && letters::own(*set, text) ? letters::width(*set, size, text) : draw().text_width(size, text);
	}
	// text in a panel w wide: from its right side in Arabic; smaller if it would not fit
	void sayIn(float x, float w, float y, float size, SmsColor c, int flags, const char* text) const
	{
		const float is = wide(size, text);
		if (is > w && lang::now() >= lang::FI)
			size *= w / is;
		const bool fromRight = letterSet() && letterSet()->fromRight && letters::own(*letterSet(), text);
		say(fromRight ? x + w : x, y, size, c, flags | (fromRight ? SMS_TEXT_RIGHT : 0), text);
	}

	// ---------------------------------------------------------- the save file's levels

	// the list's file: the mod's own (written at once, so a level counts even when the game is not
	// saved), one for each save file of each game
	std::string listName(int file) const
	{
		char n[48];
		snprintf(n, sizeof n, "visited-%s-%c.txt", state().eclipse ? "eclipse" : "sunshine", 'a' + (file & 3));
		return n;
	}
	std::string recordsName(int file) const
	{
		char n[48];
		snprintf(n, sizeof n, "coin-records-eclipse-%c.txt", 'a' + (file & 3));
		return n;
	}
	void loadRecords(int file)
	{
		ownRecords.clear();
		const SmsFilesApi* f = files();
		if (!f || file < 0 || file > 2 || !state().eclipse)
			return;
		char buf[1024];
		int n = f->read(handle(), SMS_FILES_MOD, recordsName(file).c_str(), buf, sizeof buf - 1);
		if (n <= 0)
			return;
		if (n > (int)sizeof buf - 1)
			n = sizeof buf - 1;
		buf[n] = 0;
		const char* p = buf;
		int a, c, used;
		while (sscanf(p, "%d %d%n", &a, &c, &used) == 2) {
			if (a >= 0 && a < 255 && c >= 0 && c < 1000)
				ownRecords[a] = c;
			p += used;
		}
	}
	void saveRecords()
	{
		const SmsFilesApi* f = files();
		if (!f || fileLoaded < 0 || fileLoaded > 2)
			return;
		std::string s;
		char line[32];
		for (std::map<int, int>::const_iterator i = ownRecords.begin(); i != ownRecords.end(); ++i) {
			snprintf(line, sizeof line, "%d %d\n", i->first, i->second);
			s += line;
		}
		f->write(handle(), SMS_FILES_MOD, recordsName(fileLoaded).c_str(), s.data(), (uint32_t)s.size());
	}
	// the level an area is part of, when the mod keeps its coin record (-1 the game keeps it, or none)
	int ownRecordArea(int area) const
	{
		if (!state().eclipse)
			return -1;
		if (areaKind(area) == SMS_AREA_FINAL)
			return 52;
		const EclipseLevel* lv = eclipseLevel(area);
		return lv && lv->record < 0 ? lv->areas[0] : -1;
	}
	// in a level whose record the mod keeps: the coins of this visit, a new record kept
	void trackCoins(const SmsGameState& st)
	{
		const int key = st.stage_ready && st.save_file >= 0 && game().coins ? ownRecordArea(st.area) : -1;
		if (key < 0)
			return;
		const int coins = game().coins();
		std::map<int, int>::iterator it = ownRecords.find(key);
		if (it != ownRecords.end() && coins <= it->second)
			return;
		if (fileLoaded != st.save_file)
			loadVisited(st.save_file);
		ownRecords[key] = coins;
		saveRecords();
	}

	void loadVisited(int file)
	{
		loadRecords(file);
		visited.clear();
		fileLoaded = file;
		const SmsFilesApi* f = files();
		if (!f || file < 0 || file > 2)
			return;
		static char buf[64 * 1024];
		int n = f->read(handle(), SMS_FILES_MOD, listName(file).c_str(), buf, sizeof buf - 1);
		if (n <= 0)
			return;
		if (n > (int)sizeof buf - 1)
			n = sizeof buf - 1;
		buf[n] = 0;
		const char* p = buf;
		int a, e, used;
		while (sscanf(p, "%d %d%n", &a, &e, &used) == 2) {
			if (a >= 0 && a < 255 && e >= 0 && e < 256)
				visited.insert(std::make_pair(a, e));
			p += used;
		}
	}
	void saveVisited()
	{
		const SmsFilesApi* f = files();
		if (!f)
			return;
		std::string s;
		char line[32];
		for (std::set<std::pair<int, int> >::const_iterator i = visited.begin(); i != visited.end(); ++i) {
			snprintf(line, sizeof line, "%d %d\n", i->first, i->second);
			s += line;
		}
		if (fileLoaded >= 0 && fileLoaded <= 2)
			f->write(handle(), SMS_FILES_MOD, listName(fileLoaded).c_str(), s.data(), (uint32_t)s.size());
	}
	bool areaVisited(int area) const
	{
		std::set<std::pair<int, int> >::const_iterator i = visited.lower_bound(std::make_pair(area, 0));
		return i != visited.end() && i->first == area;
	}

	// ---------------------------------------------------------- the places on the map

	void placeOnMap(Place& p) const
	{
		const std::string n = lower(englishKey(p));
		// Super Mario Eclipse's bonus levels that are old versions of these ("Beta Bianco Hills"): the list
		static const char* const kOld[] = {"beta", "e3 ", "spaceworld", "old ", " v1"};
		for (size_t i = 0; i < sizeof kOld / sizeof *kOld; i++)
			if (n.find(kOld[i]) != std::string::npos)
				return;
		for (size_t i = 0; i < sizeof kSpots / sizeof *kSpots; i++)
			if (n.find(kSpots[i].key) != std::string::npos) {
				p.x = kSpots[i].x / kPicW, p.y = kSpots[i].y / kPicH;
				p.onMap = true;
				return;
			}
	}

	static std::string partLabel(int n)
	{
		char out[200];
		snprintf(out, sizeof out, T("Part %d"), n);
		return out;
	}

	std::string episodeName(int area, int episode) const
	{
		const SmsWorldApi* w = world();
		char name[96] = "";
		if (w && SMS_API_HAS(w, episode_name) && w->episode_name(area, episode, name, sizeof name) > 0) {
			char out[128];
			snprintf(out, sizeof out, "%d  %s", episode + 1, name);
			return out;
		}
		char out[200];
		snprintf(out, sizeof out, T("Episode %d"), episode + 1);
		return out;
	}

	// a Sunshine area that is not a world's own episodes: its name in the list
	std::string partName(int area, int kind) const
	{
		switch (area) {
		case 7: return T("Hotel Delfino");
		case 13: return T("The park");
		case 58: return T("Casino Delfino");
		}
		if (kind == SMS_AREA_SECRET)
			return T("Secret course");
		if (kind == SMS_AREA_PLAZA)
			return areaName(area);
		return T("Another part");
	}

	void buildSunshine(std::map<std::string, Place>& by)
	{
		const SmsGameApi& g  = game();
		const int shines     = g.shines ? g.shines() : 0;
		const bool all       = setting("all_levels", 0) != 0;
		for (int a = 0; a < 255; a++) {
			const int kind = areaKind(a);
			if (kind == SMS_AREA_NONE || kind == SMS_AREA_TITLE || areaName(a).empty())
				continue;
			const int wo = worldOf(a);
			const int id = wo >= 0 ? wo : a;
			char key[16];
			snprintf(key, sizeof key, "%03d", id);
			Place& p = by[key];
			if (p.areas.empty()) {
				p.world = id;
				p.name  = areaName(id).empty() ? areaName(a) : areaName(id);
			}
			p.areas.push_back(a);
		}
		for (std::map<std::string, Place>::iterator it = by.begin(); it != by.end(); ++it) {
			Place& p = it->second;
			std::sort(p.areas.begin(), p.areas.end());
			const int wid = p.world;
			// reached: been there, or a Shine of its episodes had (the plaza and the Airstrip: any Shine)
			for (size_t i = 0; i < p.areas.size(); i++)
				p.open = p.open || areaVisited(p.areas[i]);
			const unsigned char* shines8 = episodeShines(wid);
			const int episodes = shines8 ? 8 : 0;
			for (int e = 0; e < episodes && !p.open; e++)
				p.open = g.has_shine && g.has_shine(shines8[e]);
			if ((wid == 1 && shines > 0) || all)
				p.open = true;
			if (!p.open)
				continue;
			// a world's episodes, as its episode select offers them
			if (episodes > 0) {
				// the one after the newest whose Shine is had (TSelectMenu::initData)
				int next = 0;
				for (int e = 0; e < 8; e++)
					if (g.has_shine && g.has_shine(shines8[e]))
						next = e + 1;
				next = next > 7 || all ? 7 : next;
				for (int e = 0; e <= next; e++) {
					Entry en = {episodeName(wid, e), wid, e};
					p.entries.push_back(en);
				}
			}
			for (size_t i = 0; i < p.areas.size(); i++) {
				const int a    = p.areas[i];
				const int kind = areaKind(a);
				if (a == wid && episodes > 0)
					continue; // its episodes, above
				if (a == 1 || a == 7 || a == 13 || a == 58) { // the game picks its episode
					if (a == 1 || all || areaVisited(a)) {
						Entry en = {a == 1 ? p.name : partName(a, kind), a, kStoryEpisode};
						p.entries.push_back(en);
					}
					continue;
				}
				if (all && !areaVisited(a)) {
					Entry en = {a == wid ? p.name : partName(a, kind), a, 0};
					p.entries.push_back(en);
				}
				for (std::set<std::pair<int, int> >::const_iterator v = visited.lower_bound(std::make_pair(a, 0));
				     v != visited.end() && v->first == a; ++v) {
					std::string label = a == wid ? p.name : partName(a, kind);
					char ep[200];
					snprintf(ep, sizeof ep, T(" (episode %d)"), v->second + 1);
					Entry en = {label + ep, a, v->second};
					p.entries.push_back(en);
				}
			}
			p.open = !p.entries.empty();
		}
	}

	// Super Mario Eclipse (or a build without api->world): the levels by name, as visited
	void buildByName(std::map<std::string, Place>& by)
	{
		for (int a = 0; a < 255; a++) {
			const std::string n = areaName(a);
			if (n.empty())
				continue;
			Place& p = by[lower(n)];
			if (p.areas.empty())
				p.name = n;
			p.areas.push_back(a);
		}
		const bool all = setting("all_levels", 0) != 0;
		for (std::map<std::string, Place>::iterator it = by.begin(); it != by.end(); ++it) {
			Place& p = it->second;
			int part = 0;
			for (size_t i = 0; i < p.areas.size(); i++) {
				const int a = p.areas[i];
				if (!areaVisited(a)) {
					if (all) { // never been: its first episode
						std::string label = p.areas.size() > 1 ? partLabel((int)i + 1) : p.name;
						Entry en = {label, a, 0};
						p.entries.push_back(en);
						part++;
					}
					continue;
				}
				part++;
				for (std::set<std::pair<int, int> >::const_iterator v = visited.lower_bound(std::make_pair(a, 0));
				     v != visited.end() && v->first == a; ++v) {
					std::string label = episodeName(a, v->second);
					if (p.areas.size() > 1) {
						label = partLabel((int)i + 1) + ", " + label;
					}
					Entry en = {label, a, v->second};
					p.entries.push_back(en);
				}
			}
			p.open = part > 0;
		}
	}

	void build()
	{
		std::map<std::string, Place> by;
		if (sunshineWorlds())
			buildSunshine(by);
		else
			buildByName(by);
		// one place to go for each level, no episodes to choose: a Sunshine world's the one its episode
		// select offers first (the newest with no Shine), the plaza as the story has it, else the first
		// part and episode been to
		for (std::map<std::string, Place>::iterator it = by.begin(); it != by.end(); ++it) {
			Place& p = it->second;
			if (p.entries.empty())
				continue;
			Entry go = p.entries[0];
			if (sunshineWorlds() && episodeShines(p.world))
				for (size_t i = 0; i < p.entries.size(); i++)
					if (p.entries[i].area == p.world && p.entries[i].episode >= go.episode)
						go = p.entries[i];
			// no episode named: the game opens a world's episode select (TMarDirector::moveStage), picks the
			// plaza's, the hotel's and the park's by the story, and takes any other level's first
			const int ownEpisode = go.episode;
			go.episode = kStoryEpisode;
			// Super Mario Eclipse's places whose episode select has no pane in its screen (select.szs's
			// scenario_select_1.blo has none for dc_0, pc_0, ij_0): the select the game would open for one crashed the
			// game. The Daisy Cruiser (area 68) is entered at episode 0, Peach's Castle (77) at episode 2, as Eclipse's
			// Exit Area from its paintings leads (assignExitAreaDestination), the island's junction rooms (78, an
			// episode a room) at the room been to
			if (!sunshineWorlds() && go.area == 68)
				go.episode = 0;
			if (!sunshineWorlds() && go.area == 77)
				go.episode = 2;
			if (!sunshineWorlds() && go.area == 78)
				go.episode = ownEpisode >= 0 && ownEpisode < kStoryEpisode ? ownEpisode : 0;
			p.entries.assign(1, go);
		}
		places.clear();
		int side = 0;
		for (std::map<std::string, Place>::iterator it = by.begin(); it != by.end(); ++it) {
			Place p = it->second;
			// one way in for each place (no episodes to choose: a warp's episode is not always kept,
			// Eclipse picks its own): a Sunshine world's newest episode (as its episode select
			// offers first), else the first one listed
			if (p.entries.size() > 1) {
				size_t keep = 0;
				for (size_t i = 0; i < p.entries.size(); i++)
					if (p.world >= 0 && p.entries[i].area == p.world && episodeShines(p.world) &&
					    p.entries[i].episode >= p.entries[keep].episode && p.entries[keep].area == p.world)
						keep = i;
				Entry e = p.entries[keep];
				p.entries.clear();
				p.entries.push_back(e);
			}
			if (!p.entries.empty())
				p.entries[0].label = p.name;
			placeOnMap(p);
			if (!p.onMap) {
				if (!p.open)
					continue; // an unknown name not reached: left out
				const int row = side % 12, col = side / 12;
				side++;
				p.x = 0.04f + 0.22f * (float)col, p.y = 0.12f + 0.07f * (float)row;
			}
			places.push_back(p);
		}
		int reached = 0;
		for (size_t i = 0; i < places.size(); i++)
			reached += places[i].open ? 1 : 0;
		info("map: %s, %d places, %d reached, %d Shines", sunshineWorlds() ? "Super Mario Sunshine" : "Super Mario Eclipse",
		     (int)places.size(), reached, game().shines ? game().shines() : 0);
		if (game().flag_get)
			info("Shadow Mario in the plaza: %s (nozzle at 25 Shines %d, at 30 %d, story %d %d %d)", shadowMarioWaits() ? "waits" : "no",
			     (int)game().flag_get(0x10367u), (int)game().flag_get(0x10366u), (int)game().flag_get(0x10389u),
			     (int)game().flag_get(0x1038Fu), (int)game().flag_get(0x103AEu));
		// start on where Mario is
		sel = 0;
		const int here = state().area;
		for (size_t i = 0; i < places.size(); i++)
			for (size_t k = 0; k < places[i].areas.size(); k++)
				if (places[i].areas[k] == here)
					sel = (int)i;
		if (places.empty())
			sel = -1;
	}

	// ---------------------------------------------------------- opening and closing

	bool canOpen(const SmsGameState& st) const
	{
		if (st.mode != SMS_MODE_STAGE || !st.stage_ready || st.paused || st.save_file < 0)
			return false;
		const SmsWorldApi* w = world();
		if (w && SMS_API_HAS(w, cutscene_playing) && w->cutscene_playing())
			return false;
		if (sunshineWorlds() && areaKind(st.area) == SMS_AREA_TITLE)
			return false;
		const char* by = input().captured_by ? input().captured_by() : nullptr;
		return !by && !waitRelease;
	}

	void sound(uint32_t id) const
	{
		if (api().audio && api().audio->play_system_sound)
			audio().play_system_sound(id);
	}

	// In a custom level only Delfino Plaza (area 1) and Super Mario Eclipse's Peach's Castle (77) can be gone to:
	// from a custom level the game's other places showed the custom level's Shines and opened at their first episode
	// (Allebale, Dec 23). The Custom levels page is as ever.
	bool inLevel = false;
	bool closedHere(const Place& pl) const
	{
		if (!inLevel)
			return false;
		for (size_t i = 0; i < pl.areas.size(); i++)
			if (pl.areas[i] == 1 || (!sunshineWorlds() && pl.areas[i] == 77))
				return false;
		return true;
	}
	bool goes(const Place& pl) const { return pl.open && !closedHere(pl); }

	void openMap()
	{
		build();
		readLevels();
		const SmsLevelsApi* lv = levelsApi();
		inLevel = lv && lv->count() >= 0 && lv->current() >= 0; // (count: the game's list read again, for current)
		page = 0, modsOpen = false;
		shown   = true;
		lastDir = 0;
		prevHeld = 0xFFFF; // the button that opened it: let go first
		sound(SMS_SOUND_DECIDE);
	}
	void closeMap(bool quiet = false)
	{
		shown       = false;
		waitRelease = true;
		if (!quiet)
			sound(SMS_SOUND_CANCEL);
	}
	// Super Mario Sunshine: Shadow Mario waits in Delfino Plaza for a chase (TMarDirector::setupObjects,
	// the plaza's story at its episode 8 as decideNextScenario picks it: Yoshi's Egg after Shine 33 (Pinna
	// Park's episode 4), then the Turbo Nozzle's at 25 Shines and the Rocket Nozzle's at 30, which opens
	// Pianta Village). Super Mario Eclipse keeps the nozzle chases at 25 and 30 Shines but has its own plaza
	// story and Shines: only the nozzles and the Shine count are read there.
	bool shadowMarioWaits() const
	{
		const SmsGameApi& g = game();
		if (!g.flag_get || !g.has_shine)
			return false;
		if (!sunshineWorlds()) {
			const int shines = (int)g.flag_get(0x40000u);
			const bool turbo = g.flag_get(0x10367u) != 0, rocket = g.flag_get(0x10366u) != 0;
			return (!turbo && shines >= 25) || (turbo && !rocket && shines >= 30);
		}
		if (g.flag_get(0x103AEu) || !g.flag_get(0x10389u))
			return false; // the plaza's story is past them, or not there yet
		static const int kChases[7] = {0x06, 0x10, 0x1A, 0x24, 0x2E, 0x38, 0x42};
		bool allBeaten = true;
		for (int i = 0; i < 7; i++)
			allBeaten = allBeaten && g.has_shine(kChases[i]);
		if (allBeaten)
			return false;
		const int shines = (int)g.flag_get(0x40000u);
		const bool yoshi = g.flag_get(0x1038Fu) != 0, turbo = g.flag_get(0x10367u) != 0, rocket = g.flag_get(0x10366u) != 0;
		return (!yoshi && g.has_shine(33)) || (!turbo && yoshi && shines >= 25) || (!rocket && turbo && shines >= 30);
	}
	// Super Mario Eclipse: Mario's vacation over without all 240 Shines (setting vacation_over). With all of them the game
	// makes Delfino Plaza its episode 3 (getScenarioForLateDolpic): Peach and the Toads gather there to take Mario home to
	// Peach's Castle, and it stays the plaza's episode after, so Isle Delfino can still be gone back to
	bool vacationOver() const { return !sunshineWorlds() && setting("vacation_over", 0) != 0; }
	static const int kPlazaHome = 3;
	// The airstrip the plaza's boatman then takes Mario to (dolpic_ex0, area 20): its script (airplane.sun) takes the plane
	// and its warp home away under 240 Shines, reading the count with getSystemFlag(0x40000) once as the stage starts.
	// For its first frames each getSystemFlag a script calls there reads 240, put back before the next call or frame,
	// so nothing else sees it and the save keeps its own count.
	static const int kAirstrip = 20;
	int airstripFrames = 0;       // frames left in which the count reads 240
	int32_t airstripShines = -1;  // the real count while it reads 240
	bool airstripTold = false;    // said so in the log, this stage
	void airstripRestore()
	{
		if (airstripShines >= 0 && game().flag_set)
			game().flag_set(0x40000u, airstripShines);
		airstripShines = -1;
	}
	bool shadowMarioFirst() const { return setting("shadow_mario", 1) != 0 && !vacationOver() && shadowMarioWaits(); }

	void teleport(Entry e)
	{
		// Shadow Mario waits in the plaza: there first, so his chase isn't missed
		if (shadowMarioFirst() && e.area != 1) {
			if (state().area == 1) {
				sound(SMS_SOUND_DAMAGE);
				return;
			}
			info("Shadow Mario waits in Delfino Plaza: going there instead of area %d", e.area);
			e = Entry{"Delfino Plaza", 1, kStoryEpisode};
		}
		if (!game().warp || !game().warp(e.area, e.episode)) {
			sound(SMS_SOUND_DAMAGE);
			return;
		}
		info("teleport to area %d, episode %d (%s)", e.area, e.episode, e.label.c_str());
		const SmsGameState here = state();
		backArea = here.area, backEpisode = here.episode;
		backArmed = setting("go_back", 1) != 0 && backArea >= 0 && backEpisode >= 0 && backArea != e.area;
		goingBack = false, bHeld = true;
		sound(SMS_SOUND_DECIDE);
		shown   = false;
		leaving = true; // the controls stay ours until the stage changes (no jump from the A held)
		leftAt  = core().time();
	}
	void endLeaving()
	{
		if (leaving)
			waitRelease = true;
		leaving = false;
	}

	// ---------------------------------------------------------- moving about

	// the place nearest the way pushed (dx, dy: the screen's), from the one chosen
	void move(float dx, float dy)
	{
		if (sel < 0 || places.empty())
			return;
		const Place& from = places[sel];
		int best = -1;
		float bestScore = 1e9f;
		for (size_t i = 0; i < places.size(); i++) {
			if ((int)i == sel)
				continue;
			const float vx = places[i].x - from.x, vy = (places[i].y - from.y) * 0.75f;
			const float d  = sqrtf(vx * vx + vy * vy);
			if (d < 1e-4f)
				continue;
			const float c = (vx * dx + vy * dy) / d;
			if (c < 0.35f)
				continue;
			const float score = d * (1.0f + 2.5f * (1.0f - c));
			if (score < bestScore)
				bestScore = score, best = (int)i;
		}
		if (best >= 0) {
			sel = best;
			sound(SMS_SOUND_CURSOR);
		}
	}

	bool key(int k) const { return k > 0 && input().key_pressed(k); }
	bool keyHeld(int k) const { return k > 0 && input().key_down(k); }
	// the buttons named as on the player's controller (setting "prompts"): teleport (the game's A) and close (B).
	// The port reads the bottom face button as A and the right one as B, so a Switch controller's B is A, and
	// PlayStation's are X and O. Keyboard: the keys set in the mod's settings (key.teleport, key.close)
	std::string keyLabel(int k) const
	{
		const char* n = k > 0 ? input().key_name(k) : nullptr;
		return n && *n ? std::string(n) : std::string(T("Not set"));
	}
	// the button that turns the page (the game's Y), as on the player's controller
	std::string teleportHere() const
	{
		char out[400];
		snprintf(out, sizeof out, T("%s to teleport here"), buttonName(false).c_str());
		return out;
	}
	// the language its text is in (setting "language", lang.h)
	void pickLanguage() const
	{
		const bool has = SMS_API_HAS(&game(), language) && game().language;
		lang::choose(setting("language", 0), has ? game().language() : nullptr, has);
	}

	std::string pageButtonName() const
	{
		switch (setting("prompts", 0)) {
		case 1: return T("Triangle");
		case 2: return "X";
		case 4: return keyLabel(levelsKey);
		default: return "Y";
		}
	}
	std::string buttonName(bool closeButton) const
	{
		switch (setting("prompts", 0)) {
		case 1: return closeButton ? "O" : "X";
		case 2: return closeButton ? "A" : "B";
		case 4: return keyLabel(closeButton ? closeKey : teleportKey);
		default: return closeButton ? "B" : "A";
		}
	}

	// every button and stick let go (the controller as read, keyboard and mouse too)
	bool allLetGo() const
	{
		SmsPad p = pad(0);
		return !p.connected || (!p.held && fabsf(p.stick_x) < 0.3f && fabsf(p.stick_y) < 0.3f && fabsf(p.cstick_x) < 0.3f &&
		                        fabsf(p.cstick_y) < 0.3f && p.trigger_l < 0.2f && p.trigger_r < 0.2f);
	}

	void controls()
	{
		SmsPad p = pad(0);
		const uint16_t held = p.connected ? p.held : 0;
		const uint16_t pressed = held & ~prevHeld;
		prevHeld = held;

		// a direction: the stick, the D-pad or the arrow keys, again while held
		int dir = 0;
		if (p.stick_y > 0.6f || (held & SMS_PAD_UP) || (kUp > 0 && input().key_down(kUp)))
			dir = 1;
		else if (p.stick_y < -0.6f || (held & SMS_PAD_DOWN) || (kDown > 0 && input().key_down(kDown)))
			dir = 2;
		else if (p.stick_x < -0.6f || (held & SMS_PAD_LEFT) || (kLeft > 0 && input().key_down(kLeft)))
			dir = 3;
		else if (p.stick_x > 0.6f || (held & SMS_PAD_RIGHT) || (kRight > 0 && input().key_down(kRight)))
			dir = 4;
		const double now = core().time();
		bool step = false;
		if (dir && dir != lastDir)
			step = true, nextRepeat = now + 0.35;
		else if (dir && now >= nextRepeat)
			step = true, nextRepeat = now + 0.12;
		lastDir = dir;

		// (the keyboard and mouse as the port maps them: a left click is A, a right click B, Enter Start)
		const bool choose = (pressed & SMS_PAD_A) != 0 || key(teleportKey);
		const bool back   = (pressed & (SMS_PAD_B | SMS_PAD_START)) || key(openKey) || key(closeKey);

		// Y (or the keyboard's key.levels): the map, or the custom levels
		if (levelsApi() && ((pressed & SMS_PAD_Y) || key(levelsKey))) {
			page = 1 - page, modsOpen = false;
			readLevels();
			sound(SMS_SOUND_CURSOR);
			return;
		}
		if (page == 1 && modsOpen) {
			// the level's mods: up and down choose, A changes one, left or B back to the levels
			const int n = (int)installed.size();
			if (levels.empty() || !n || (step && dir == 3) || (pressed & SMS_PAD_B) || key(closeKey)) {
				modsOpen = false;
				sound(SMS_SOUND_CANCEL);
			} else if ((pressed & SMS_PAD_START) || key(openKey))
				closeMap();
			else if (step && (dir == 1 || dir == 2)) {
				modSel = dir == 1 ? (modSel + n - 1) % n : (modSel + 1) % n;
				sound(SMS_SOUND_CURSOR);
			} else if (choose) {
				const InstalledMod& m = installed[modSel];
				if (levelNeeds(levelSel, m.id)) {
					sound(SMS_SOUND_DAMAGE);
					return;
				}
				const int c = (modChoice(levels[levelSel], m.id) + 1) % 3;
				setModChoice(levels[levelSel], m.id, c);
				info("%s in %s: %s", m.id.c_str(), levelKey(levels[levelSel]).c_str(), c == ALWAYS_OFF ? "off" : c == ALWAYS_ON ? "on" : "as in the Mods menu");
				if (levelsApi() && levelsApi()->current() == levelSel)
					switchMods(levelSel); // there already: at once
				sound(SMS_SOUND_CURSOR);
			}
			return;
		}
		if (page == 1) {
			if (step && dir == 4 && canSwitchMods() && !levels.empty() && !installed.empty()) {
				modsOpen = true, modSel = modTop = 0;
				sound(SMS_SOUND_CURSOR);
				return;
			}
			// X: after a Shine, the level's next episode or Delfino Plaza
			if (afterShineApi() && ((pressed & SMS_PAD_X) || key(afterShineKey))) {
				config().set_int(handle(), "after_shine", afterShineNext() ? 0 : 1);
				applyAfterShine();
				info("custom levels: %s", afterShineNext() ? "the next Shine after a Shine, the stage again after a lost life" : "Delfino Plaza after a Shine or a lost life");
				sound(SMS_SOUND_CURSOR);
				return;
			}
			if (step && !levels.empty() && (dir == 1 || dir == 2)) {
				const int was = levelSel;
				// past the last level: the first again, and above the first the last
				const int n   = (int)levels.size();
				levelSel      = dir == 1 ? (levelSel + n - 1) % n : (levelSel + 1) % n;
				if (levelSel != was)
					sound(SMS_SOUND_CURSOR);
			}
			if (back)
				closeMap();
			else if (choose) {
				applyAfterShine();
				if (levels.empty() || (levelSel < (int)levelMissing.size() && !levelMissing[levelSel].empty()) || !levelsApi()->enter(levelSel))
					sound(SMS_SOUND_DAMAGE);
				else {
					switchMods(levelSel, true); // (at the next frame, before the stage)
					info("to the custom level %s", levels[levelSel].name);
					closeMap(true);
				}
			}
			return;
		}
		if (step) {
			const float dx = dir == 3 ? -1.0f : dir == 4 ? 1.0f : 0.0f, dy = dir == 1 ? -1.0f : dir == 2 ? 1.0f : 0.0f;
			move(dx, dy);
		}
		if (back)
			closeMap();
		else if (choose && sel >= 0) {
			const Place& pl = places[sel];
			if (!goes(pl) || pl.entries.empty())
				sound(SMS_SOUND_DAMAGE);
			else
				teleport(pl.entries[0]);
		}
	}

	bool openPressed() const
	{
		if (openKey > 0 && input().key_pressed(openKey))
			return true;
		const int b = setting("pad_button", 1);
		if (b == 0)
			return false;
		SmsPad p = pad(0);
		if (!p.connected || !(p.pressed & SMS_PAD_UP))
			return false;
		return b == 1 || (p.held & SMS_PAD_Z);
	}

	// ---------------------------------------------------------- drawing

	// a level's picture: pictures/<its name>.png in the mod's folder (lower case, spaces as '-'),
	// for the player's own screenshots
	static std::string pictureName(const std::string& name)
	{
		std::string k;
		for (size_t i = 0; i < name.size(); i++) {
			const char c = (char)tolower((unsigned char)name[i]);
			if (isalnum((unsigned char)c))
				k += c;
			else if (c == ' ' && !k.empty() && k[k.size() - 1] != '-')
				k += '-';
		}
		while (!k.empty() && k[k.size() - 1] == '-')
			k.erase(k.size() - 1);
		return "pictures/" + k + ".png";
	}
	SmsImage picture(const std::string& name)
	{
		const std::string file = pictureName(name);
		std::map<std::string, SmsImage>::iterator it = pictures.find(file);
		if (it != pictures.end())
			return it->second;
		SmsImage im = draw().image_load ? draw().image_load(handle(), file.c_str()) : 0;
		if (!im && state().eclipse && file != "pictures/eclipse.png") // a Super Mario Eclipse level with none of its own: the game's picture
			im = picture("Eclipse");
		pictures[file] = im;
		return im;
	}
	// a Super Mario Sunshine world's English name, by the area it is entered by: its picture keeps that
	// name in every language (the game names the level in the player's, e.g. "Place Delfino" in French)
	static const char* englishName(int area)
	{
		switch (area) {
		case 0: return N_("Delfino Airstrip");
		case 1: return N_("Delfino Plaza");
		case 2: return N_("Bianco Hills");
		case 3: return N_("Ricco Harbor");
		case 4: return N_("Gelato Beach");
		case 5: return N_("Pinna Park");
		case 6: return N_("Sirena Beach");
		case 8: return N_("Pianta Village");
		case 9: return N_("Noki Bay");
		case 52: return N_("Corona Mountain");
		default: return nullptr;
		}
	}
	// the name a place's picture goes by: its English name for a Super Mario Sunshine world, else its own
	std::string pictureKey(const Place& pl) const { return englishKey(pl); }
	// a place's name in English, for its spot on the map, its picture and its words: a Super Mario Sunshine
	// world's by its area, else its name, the Eclipse language packs' names put back in English
	std::string englishKey(const Place& pl) const
	{
		const char* en = sunshineWorlds() ? englishName(pl.world) : nullptr;
		if (en)
			return en;
		static const char* const kNames[][2] = {
		    {"delfino flygfalt", "Delfino Airstrip"}, {"delfinotorget", "Delfino Plaza"}, {"bianco-kullarna", "Bianco Hills"},
		    {"ricco hamn", "Ricco Harbor"}, {"gelatostranden", "Gelato Beach"}, {"pinnaparken", "Pinna Park"},
		    {"sirenastranden", "Sirena Beach"}, {"nokiviken", "Noki Bay"}, {"piantabyn", "Pianta Village"},
		    {"coronaberget", "Corona Mountain"}, {"ertoklippan", "Erto Rock"}, {"fyron", "Lighthouse Island"},
		    {"krigsskeppson", "Warship Island"}, {"hotell lacrima", "Hotel Lacrima"}, {"piantagropen", "Pianta Pit"},
		    {"daisykryssaren", "Daisy Cruiser"}, {"marios drom", "Mario's Dream"}, {"lancia fredda-topparna", "Lancia Fredda Peaks"},
		    {"yoshibyn", "Yoshi Village"}, {"roda liljestaden", "Red Lily City"}, {"peachstranden", "Peach Beach"},
		    {"spettro kasino", "Spettro Casino"}, {"peachs slott", "Peach's Castle"},
		    // the Danish and Norwegian packs' (æ as a, ø as o, å as a, as the game gives them)
		    {"delfino flyveplads", "Delfino Airstrip"}, {"delfinotorvet", "Delfino Plaza"}, {"bianco-bakkerne", "Bianco Hills"},
		    {"ricco havn", "Ricco Harbor"}, {"nokibugten", "Noki Bay"}, {"piantalandsbyen", "Pianta Village"},
		    {"coronabjerget", "Corona Mountain"}, {"ertoklippen", "Erto Rock"}, {"fyroen", "Lighthouse Island"},
		    {"krigsskibsoen", "Warship Island"}, {"piantagraven", "Pianta Pit"}, {"daisykrydseren", "Daisy Cruiser"},
		    {"lancia fredda-tinderne", "Lancia Fredda Peaks"}, {"yoshilandsbyen", "Yoshi Village"}, {"rode liljeby", "Red Lily City"},
		    {"peachs slot", "Peach's Castle"}, {"delfino flyplass", "Delfino Airstrip"}, {"bianco-haugene", "Bianco Hills"},
		    {"nokibukta", "Noki Bay"}, {"coronafjellet", "Corona Mountain"}, {"fyroya", "Lighthouse Island"},
		    {"krigsskipsoya", "Warship Island"}, {"piantagropa", "Pianta Pit"}, {"daisykrysseren", "Daisy Cruiser"},
		    {"lancia fredda-toppene", "Lancia Fredda Peaks"},
		    // the French, German, Spanish, Italian, Polish and Portuguese packs' (Sunshine's places as each
		    // language's Sunshine pack names them, Eclipse's as its pack): without their marks, and with them as
		    // the game may give them (only A-Z lowered; Polish letters also as the font slots they sit in)
		    {"aeroport", "Delfino Airstrip"},
		    {"place delfino", "Delfino Plaza"},
		    {"collines bianco", "Bianco Hills"},
		    {"port ricco", "Ricco Harbor"},
		    {"gelato-les-flots", "Gelato Beach"},
		    {"parc pinna", "Pinna Park"},
		    {"plage sirena", "Sirena Beach"},
		    {"village pianta", "Pianta Village"},
		    {"baie noki", "Noki Bay"},
		    {"mont corona", "Corona Mountain"},
		    {"rocher erto", "Erto Rock"},
		    {"ile du phare", "Lighthouse Island"},
		    {"Île du phare", "Lighthouse Island"},
		    {"ile du cuirasse", "Warship Island"},
		    {"Île du cuirassÉ", "Warship Island"},
		    {"hotel lacrima", "Hotel Lacrima"},
		    {"hÔtel lacrima", "Hotel Lacrima"},
		    {"fosse pianta", "Pianta Pit"},
		    {"croiseur daisy", "Daisy Cruiser"},
		    {"reve de mario", "Mario's Dream"},
		    {"rÊve de mario", "Mario's Dream"},
		    {"pics lancia fredda", "Lancia Fredda Peaks"},
		    {"vaporwave", "Vaporwave"},
		    {"village yoshi", "Yoshi Village"},
		    {"cite des lys rouges", "Red Lily City"},
		    {"citÉ des lys rouges", "Red Lily City"},
		    {"plage peach", "Peach Beach"},
		    {"casino spettro", "Spettro Casino"},
		    {"chateau de peach", "Peach's Castle"},
		    {"chÂteau de peach", "Peach's Castle"},
		    {"ile delfino", "Isle Delfino"},
		    {"Île delfino", "Isle Delfino"},
		    {"pista delfino", "Delfino Airstrip"},
		    {"piazza delfino", "Delfino Plaza"},
		    {"monte bianco", "Bianco Hills"},
		    {"porto d'oro", "Ricco Harbor"},
		    {"playa del sol", "Gelato Beach"},
		    {"parco fortuna", "Pinna Park"},
		    {"lido sirena", "Sirena Beach"},
		    {"plaza della palma", "Pianta Village"},
		    {"baia paradiso", "Noki Bay"},
		    {"collina korona", "Corona Mountain"},
		    {"erto-felsen", "Erto Rock"},
		    {"leuchtturminsel", "Lighthouse Island"},
		    {"kriegsschiffinsel", "Warship Island"},
		    {"palma-grube", "Pianta Pit"},
		    {"daisy-kreuzer", "Daisy Cruiser"},
		    {"marios traum", "Mario's Dream"},
		    {"lancia-fredda-gipfel", "Lancia Fredda Peaks"},
		    {"yoshi-dorf", "Yoshi Village"},
		    {"rote-lilien-stadt", "Red Lily City"},
		    {"peach-strand", "Peach Beach"},
		    {"spettro-kasino", "Spettro Casino"},
		    {"peachs schloss", "Peach's Castle"},
		    {"isla delfino", "Isle Delfino"},
		    {"aeropuerto delfino", "Delfino Airstrip"},
		    {"ciudad delfino", "Delfino Plaza"},
		    {"puerto espresso", "Ricco Harbor"},
		    {"playa gelato", "Gelato Beach"},
		    {"parque mamma-mia", "Pinna Park"},
		    {"playa paradiso", "Sirena Beach"},
		    {"aldea foresta", "Pianta Village"},
		    {"cala del sole", "Noki Bay"},
		    {"montana del fuoco", "Corona Mountain"},
		    {"montaÑa del fuoco", "Corona Mountain"},
		    {"roca erto", "Erto Rock"},
		    {"isla del faro", "Lighthouse Island"},
		    {"isla del buque", "Warship Island"},
		    {"fosa forestana", "Pianta Pit"},
		    {"crucero daisy", "Daisy Cruiser"},
		    {"el sueno de mario", "Mario's Dream"},
		    {"el sueÑo de mario", "Mario's Dream"},
		    {"picos lancia fredda", "Lancia Fredda Peaks"},
		    {"aldea yoshi", "Yoshi Village"},
		    {"ciudad lirio rojo", "Red Lily City"},
		    {"playa peach", "Peach Beach"},
		    {"castillo de peach", "Peach's Castle"},
		    {"aeroporto delfino", "Delfino Airstrip"},
		    {"delfinia", "Delfino Plaza"},
		    {"colli ariosi", "Bianco Hills"},
		    {"porto giocondo", "Ricco Harbor"},
		    {"lido raggiante", "Gelato Beach"},
		    {"girasolandia", "Pinna Park"},
		    {"sabbie rosse", "Sirena Beach"},
		    {"villaggio delle palme", "Pianta Village"},
		    {"baia dei noki", "Noki Bay"},
		    {"vulcano corona", "Corona Mountain"},
		    {"rocca erto", "Erto Rock"},
		    {"isola del faro", "Lighthouse Island"},
		    {"isola della corazzata", "Warship Island"},
		    {"fossa dei palmensi", "Pianta Pit"},
		    {"crociera daisy", "Daisy Cruiser"},
		    {"il sogno di mario", "Mario's Dream"},
		    {"picchi lancia fredda", "Lancia Fredda Peaks"},
		    {"villaggio yoshi", "Yoshi Village"},
		    {"citta dei gigli rossi", "Red Lily City"},
		    {"cittÀ dei gigli rossi", "Red Lily City"},
		    {"spiaggia peach", "Peach Beach"},
		    {"casinÒ spettro", "Spettro Casino"},
		    {"castello di peach", "Peach's Castle"},
		    {"isola delfina", "Isle Delfino"},
		    {"lotnisko delfino", "Delfino Airstrip"},
		    {"plac delfino", "Delfino Plaza"},
		    {"wzgorza bianco", "Bianco Hills"},
		    {"wzgórza bianco", "Bianco Hills"},
		    {"plaza gelato", "Gelato Beach"},
		    {"pla¿a gelato", "Gelato Beach"},
		    {"plaża gelato", "Gelato Beach"},
		    {"park pinna", "Pinna Park"},
		    {"plaza sirena", "Sirena Beach"},
		    {"pla¿a sirena", "Sirena Beach"},
		    {"plaża sirena", "Sirena Beach"},
		    {"wioska pianta", "Pianta Village"},
		    {"zatoka noki", "Noki Bay"},
		    {"gora corona", "Corona Mountain"},
		    {"góra corona", "Corona Mountain"},
		    {"skala erto", "Erto Rock"},
		    {"ska£a erto", "Erto Rock"},
		    {"skaŁa erto", "Erto Rock"},
		    {"wyspa latarni", "Lighthouse Island"},
		    {"wyspa okretu", "Warship Island"},
		    {"wyspa okrÊtu", "Warship Island"},
		    {"wyspa okrĘtu", "Warship Island"},
		    {"jama piant", "Pianta Pit"},
		    {"krazownik daisy", "Daisy Cruiser"},
		    {"kr\x81" "¯ownik daisy", "Daisy Cruiser"},
		    {"krĄŻownik daisy", "Daisy Cruiser"},
		    {"sen mario", "Mario's Dream"},
		    {"szczyty lancia fredda", "Lancia Fredda Peaks"},
		    {"wioska yoshi", "Yoshi Village"},
		    {"miasto czerwonych lilii", "Red Lily City"},
		    {"plaza peach", "Peach Beach"},
		    {"pla¯a peach", "Peach Beach"},
		    {"plaŻa peach", "Peach Beach"},
		    {"kasyno spettro", "Spettro Casino"},
		    {"zamek peach", "Peach's Castle"},
		    {"wyspa delfino", "Isle Delfino"},
		    {"aeroporto de delfino", "Delfino Airstrip"},
		    {"cidade delfino", "Delfino Plaza"},
		    {"colinas bianco", "Bianco Hills"},
		    {"porto ricco", "Ricco Harbor"},
		    {"praia sorvete", "Gelato Beach"},
		    {"parque abacaxi", "Pinna Park"},
		    {"praia da sereia", "Sirena Beach"},
		    {"vila das plantas", "Pianta Village"},
		    {"baia noki", "Noki Bay"},
		    {"baÍa noki", "Noki Bay"},
		    {"montanha do fogo", "Corona Mountain"},
		    {"rocha erto", "Erto Rock"},
		    {"ilha do farol", "Lighthouse Island"},
		    {"ilha do navio de guerra", "Warship Island"},
		    {"fosso dos piantas", "Pianta Pit"},
		    {"cruzeiro daisy", "Daisy Cruiser"},
		    {"o sonho de mario", "Mario's Dream"},
		    {"vila yoshi", "Yoshi Village"},
		    {"cidade lirio vermelho", "Red Lily City"},
		    {"cidade lÍrio vermelho", "Red Lily City"},
		    {"praia peach", "Peach Beach"},
		    {"cassino spettro", "Spettro Casino"},
		    {"castelo da peach", "Peach's Castle"},
		    {"ilha delfino", "Isle Delfino"},};
		const std::string n = lower(pl.name);
		for (size_t i = 0; i < sizeof kNames / sizeof *kNames; i++)
			if (n == kNames[i][0])
				return kNames[i][1];
		return pl.name;
	}
	// its picture: by the English name, or (a picture of the player's own) by the name in their language
	SmsImage picture(const Place& pl)
	{
		SmsImage im = picture(pictureKey(pl));
		if (!im && pictureKey(pl) != pl.name)
			im = picture(pl.name);
		return im;
	}

	// a few words on a Super Mario Sunshine level (the mod's own), or null
	static const char* about(const std::string& name)
	{
		static const struct {
			const char* key;
			const char* text;
		} kAbout[] = {
		    // from the Super Mario Wiki (mariowiki.com), in the mod's words
		    {"airstrip", N_("The first area. A small landing strip on islets near Delfino Plaza, where Mario finds FLUDD and faces Proto Piranha.")},
		    {"plaza", N_("Isle Delfino's biggest town and the hub to every level, with the Shine Gate, the Grand Pianta Statue, a lighthouse and sewers below.")},
		    {"bianco", N_("The first level, entered through a Rainbow M. A windmill village of Piantas, green hills and a lake with the Big Windmill. Boss, Petey Piranha.")},
		    {"ricco station", N_("A pathway. Its Shine comes from cleaning a red sign.")},
		    {"ricco", N_("A busy port of ships, the tall Ricco Tower and a building site of cranes. Bosses, Gooper Blooper and Shadow Mario.")},
		    {"gelato", N_("The isle's largest and sunniest beach, where mirrors keep the Sand Bird's egg warm in the Shine Tower. Bosses, Wiggler and Plungelo.")},
		    {"pinna", N_("An amusement park on the dolphin's tail fin, with a roller coaster, a Ferris wheel and pirate ships. Boss, Mecha-Bowser.")},
		    {"sirena", N_("A south coast beach, home of Hotel Delfino with its attic maze and casino. Opened by Yoshi eating a giant pineapple. Boss, King Boo.")},
		    {"noki", N_("The Nokis' home. A bay of cliffs and waterfalls where sprayed paintings show hidden paths. Boss, Eely-Mouth, among the most bosses of any level.")},
		    {"pianta pit", N_("A treetop village with Chucksters, a great tree and campfires to put out. Tramplin Stu roams the pit.")},
		    {"pianta", N_("The Piantas' old home, built on a giant tree over a pit. Reached by a pipe atop the Shine Gate, with the Rocket Nozzle.")},
		    {"corona", N_("The final level, a volcano behind Delfino Plaza, of lava and a mudboat ride. Bowser and Bowser Jr. wait at the top.")},
		    // Super Mario Eclipse's (its own guide)
		    {"erto", N_("A town with a train station, a pavilion, rock pillars with tightropes and a cave tunnel.")},
		    {"lighthouse", N_("A lighthouse, a fruit hut, a forest path and a Blooper race through stone rings.")},
		    {"lacrima", N_("A hotel with a reception desk, a kitchen, an arcade and a mafia basement.")},
		    {"warship", N_("Pirate ships, a submarine and an underwater base with Cheep Cheep tanks.")},
		    {"fire shrine", N_("Corona Mountain made over, of pillars, clouds, lava and blocks. It turns back into Corona Mountain once the plaza floods.")},
		    {"giovane", N_("A pathway of waterfalls. Its Shine stands on a pedestal behind the lowest one.")},
		    {"crypt", N_("A pathway where all nine torches on the walls must be put out.")},
		    {"marea", N_("A pathway where a water mushroom must be ground pounded.")},
		    {"arido", N_("A pathway where eight flowers by the wall must be sprayed open.")},
		    {"delfino express", N_("A pathway where a little girl talks until a Shine appears.")},
		    {"arcobaleno", N_("A pathway where a pearl in a clam's mouth must be ground pounded.")},
		    {"sonnolento", N_("A pathway with a lamp fire to put out in the middle of the grove.")},
		    {"rugiv", N_("A pathway where stone statues tell their story.")},
		    {"daisy", N_("The hub after the game is beaten. A cruise ship sailing to seven new levels, with the FLUDDless Flight Path Peril.")},
		    {"dream", N_("Broken pillars, a rotating square, an arch of coins and a rainbow bridge.")},
		    {"spettro", N_("A casino of poker chips and card houses full of Boos.")},
		    {"vaporwave", N_("A vaporwave world of checkerboards and blue Cataquacks.")},
		    {"lancia", N_("An icy mountain with a castle, ice puzzles and a giant ice cube.")},
		    {"red lily", N_("A town of alleys, bubbles, a playground and a Coconut Cafe.")},
		    {"redlily", N_("A town of alleys, bubbles, a playground and a Coconut Cafe.")},
		    {"peach beach", N_("Shipping containers, a coral ring, a plaza and go-karts.")},
		    {"yoshi village", N_("Yoshi houses, an umbrella and a flagpole, by the cruiser.")},
		    {"peach", N_("The bonus hub, leading to the bonus levels.")},
		};
		const std::string n = lower(name);
		if (n.find("beta") != std::string::npos || n.find("e3 ") != std::string::npos || n.find("spaceworld") != std::string::npos ||
		    n.find("old ") != std::string::npos)
			return nullptr; // an old version of a level (Super Mario Eclipse's bonus levels)
		for (size_t i = 0; i < sizeof kAbout / sizeof *kAbout; i++)
			if (n.find(kAbout[i].key) != std::string::npos)
				return T(kAbout[i].text);
		return nullptr;
	}

	void sayLine(float x, float y, float w, float size, SmsColor c, const char* line) const
	{
		const bool fromRight = letterSet() && letterSet()->fromRight && letters::own(*letterSet(), line);
		say(fromRight ? x + w : x, y, size, c, SMS_TEXT_SHADOW | (fromRight ? SMS_TEXT_RIGHT : 0), line);
	}
	// text in lines no wider than w
	float wrapText(float x, float y, float w, float size, SmsColor c, const char* text, bool measure = false) const
	{
		std::string line;
		const std::vector<letters::Piece> parts = letters::pieces(text);
		for (size_t i = 0; i < parts.size(); i++) {
			const std::string next = line.empty() ? parts[i].text : line + (parts[i].space ? " " : "") + parts[i].text;
			if (!line.empty() && wide(size, next.c_str()) > w) {
				if (!measure)
					sayLine(x, y, w, size, c, line.c_str());
				y += size + 4;
				line = parts[i].text;
			} else
				line = next;
		}
		if (!line.empty()) {
			if (!measure)
				sayLine(x, y, w, size, c, line.c_str());
			y += size + 4;
		}
		return y;
	}

	// the keyboard guide: where settings.ini is and the two lines to add; gone after 40 s, or at Enter, Escape or
	// a controller's B once the Mods menu is closed
	void drawGuide(float cw, float ch)
	{
		if (guideFrom < 0)
			return;
		const double t = core().time() - guideFrom;
		const int esc = input().key_from_name("Escape"), ret = input().key_from_name("Return");
		SmsPad p = SmsPad();
		input().pad(0, &p);
		if (t > 40.0 || (t > 0.5 && (key(esc) || key(ret) || (p.connected && (p.pressed & SMS_PAD_B))))) {
			guideFrom = -1;
			return;
		}
		const SmsDrawApi& d = draw();
		const float w = 760, h = 300, x = (cw - w) * 0.5f, y = (ch - h) * 0.5f;
		d.rect(x, y, w, h, SMS_RGBA(20, 25, 40, 240));
		d.rect_outline(x, y, w, h, 2.0f, SMS_RGB(255, 200, 80));
		const char* dir = core().data_dir ? core().data_dir(handle()) : nullptr;
		std::string where = std::string(dir && *dir ? dir : "%APPDATA%/sms-port/mods/map-teleport") + "/settings.ini";
		const char* lines[] = {
		    T("Map Teleport: keyboard keys"),
		    "",
		    T("1. Close the game, then open this file in Notepad:"),
		    where.c_str(),
		    T("2. Add these two lines (any key names you like):"),
		    "      key.teleport = Space",
		    "      key.close = F",
		    T("3. Save the file and start the game again."),
		    "",
		    T("Until they are set, the map's prompts say Not set.     (Enter or Escape closes this)")};
		float ly = y + 18;
		for (int i = 0; i < 10; i++, ly += i == 1 ? 34 : 26)
			sayIn(x + 24, w - 48, ly, i == 0 ? 20 : (i == 3 ? 12 : 15), i == 0 ? SMS_RGB(255, 200, 80) : (i == 3 || i == 5 || i == 6) ? SMS_RGB(150, 220, 255) : SMS_RGB(255, 255, 255),
			       SMS_TEXT_SHADOW, lines[i]);
	}

	void drawPanel(float px, float py, float pw, float ph)
	{
		const SmsDrawApi& d = draw();
		d.rect(px, py, pw, ph, SMS_RGBA(20, 25, 40, 230));
		d.rect_outline(px, py, pw, ph, 2.0f, SMS_RGB(90, 60, 30));
		float y = py + 12;
		if (sel < 0) {
			sayIn(px + 12, pw - 24, y, 13, SMS_RGB(255, 255, 255), SMS_TEXT_SHADOW, T("No levels yet"));
			return;
		}
		const Place& pl = places[sel];
		d.clip_push(px, py, pw, ph);
		y = wrapText(px + 12, y, pw - 24, 16, SMS_RGB(255, 230, 60), shownName(pl).c_str()) + 6;

		// its picture (16 by 9), or where one may go
		const float iw = pw - 24, ih = iw * 9.0f / 16.0f;
		const SmsImage im = picture(pl);
		if (im) {
			d.image(im, px + 12, y, iw, ih, goes(pl) ? SMS_RGB(255, 255, 255) : SMS_RGB(110, 110, 110));
		} else {
			d.rect(px + 12, y, iw, ih, SMS_RGBA(255, 255, 255, 18));
			d.rect_outline(px + 12, y, iw, ih, 1.0f, SMS_RGBA(255, 255, 255, 60));
			say(px + 12 + iw * 0.5f, y + ih * 0.5f - 12, 11, SMS_RGB(170, 170, 180), SMS_TEXT_SHADOW | SMS_TEXT_CENTER, T("No picture yet"));
			say(px + 12 + iw * 0.5f, y + ih * 0.5f + 4, 9, SMS_RGB(130, 130, 140), SMS_TEXT_SHADOW | SMS_TEXT_CENTER,
			       pictureName(pictureKey(pl)).c_str());
		}
		y += ih + 10;

		// reached or not, and what to press
		sayIn(px + 12, pw - 24, y, 12, goes(pl) ? SMS_RGB(140, 230, 140) : SMS_RGB(200, 200, 200), SMS_TEXT_SHADOW,
		       closedHere(pl) ? T("Not from a custom level") : pl.open ? teleportHere().c_str() : T("Not reached yet"));
		y += 20;
		if (closedHere(pl)) { // (from a custom level its Shines would be the level's)
			sayIn(px + 12, pw - 24, y, 11, SMS_RGB(200, 200, 200), SMS_TEXT_SHADOW, T("Go to Delfino Plaza first"));
			d.clip_pop();
			return;
		}

		// its Shines and coin record
		int had = 0, total = 0, record = -1;
		if (levelRecord(pl, had, total, record)) {
			char line[500];
			if (total > 0)
				snprintf(line, sizeof line, T("Shines  %d of %d"), had, total);
			else
				snprintf(line, sizeof line, "%s", T("No Shines here"));
			sayIn(px + 12, pw - 24, y, 12, SMS_RGB(255, 255, 255), SMS_TEXT_SHADOW, line);
			y += 17;
			if (record != -1) {
				if (record >= 0)
					snprintf(line, sizeof line, T("Coin record  %d"), record);
				else
					snprintf(line, sizeof line, "%s", T("No coin record kept here"));
				sayIn(px + 12, pw - 24, y, 12, record >= 0 ? SMS_RGB(255, 255, 255) : SMS_RGB(170, 170, 180), SMS_TEXT_SHADOW, line);
				y += 17;
			}
			y += 4;
		}
		if (const char* a = about(lower(englishKey(pl))))
			y = wrapText(px + 12, y, pw - 24, 11, SMS_RGB(190, 200, 220), a);
		d.clip_pop();
	}

	// A level's Shines on the file, of how many (0: it has none), and its coin record (-1 none to show;
	// the mod's own where Eclipse keeps none): Super Mario
	// Sunshine's seven worlds, and in Super Mario Eclipse those and its own levels. False: none to show.
	int ownRecord(int key) const
	{
		std::map<int, int>::const_iterator it = ownRecords.find(key);
		return it != ownRecords.end() ? it->second : 0;
	}
	bool levelRecord(const Place& pl, int& had, int& total, int& record) const
	{
		const SmsGameApi& g = game();
		if (!g.flag_get)
			return false;
		had = total = 0, record = -1;
		// Super Mario Sunshine's worlds, in either game (Eclipse keeps their Shines and records)
		int area = sunshineWorlds() ? pl.world : -1;
		for (size_t i = 0; area < 0 && i < pl.areas.size(); i++) // Eclipse: the world's way in (not the hotel)
			if (areaKind(pl.areas[i]) == SMS_AREA_WORLD)
				area = pl.areas[i];
		if (const unsigned char* ep = area >= 0 && area < 61 ? episodeShines(area) : nullptr) {
			const int stage           = shineStage(area);
			const unsigned char* etc = kEtcShines[stage - 2];
			for (int i = 0; i < 8; i++)
				had += g.flag_get(shineFlag(ep[i])) ? 1 : 0;
			for (int i = 0; i < 3; i++)
				had += g.flag_get(shineFlag(etc[i])) ? 1 : 0;
			total  = 11;
			record = (int)g.flag_get(0x20005u + (uint32_t)stage); // as the episode select reads it
			return true;
		}
		// the Airstrip (its one Shine, StageUtil's scShineTableAirport) and Corona Mountain (no Shines;
		// its coin record kept in Super Mario Sunshine only: Eclipse keeps Erto Rock's there)
		bool airstrip = false, corona = false;
		if (sunshineWorlds())
			airstrip = pl.world == 0, corona = pl.world == 52;
		else
			for (size_t i = 0; i < pl.areas.size(); i++)
				airstrip = airstrip || areaKind(pl.areas[i]) == SMS_AREA_AIRSTRIP,
				corona = corona || areaKind(pl.areas[i]) == SMS_AREA_FINAL;
		if (airstrip) {
			had    = g.flag_get(shineFlag(0x56)) ? 1 : 0;
			total  = 1;
			record = (int)g.flag_get(0x20005u);
			return true;
		}
		if (corona) {
			record = sunshineWorlds() ? (int)g.flag_get(0x20005u + 9) : ownRecord(52);
			return true;
		}
		if (sunshineWorlds())
			return false;
		const EclipseLevel* lv = nullptr;
		for (size_t i = 0; i < pl.areas.size() && !lv; i++)
			lv = eclipseLevel(pl.areas[i]);
		if (!lv)
			return false;
		for (int i = 0; i < lv->n; i++)
			had += g.flag_get(shineFlag(lv->first + i)) ? 1 : 0;
		had += g.flag_get(shineFlag(lv->coins)) ? 1 : 0;
		total = lv->n + 1;
		record = lv->record >= 0 ? (int)g.flag_get(0x20005u + (uint32_t)lv->record) : ownRecord(lv->areas[0]);
		return true;
	}

	void drawMap(float cw, float ch)
	{
		const SmsDrawApi& d = draw();
		const double now    = core().time();
		d.rect(0, 0, cw, ch, SMS_RGBA(0, 0, 0, 150));

		// the map's frame: as big as fits with a panel at its side
		float mapW = cw - 300.0f;
		if (mapW > 620.0f)
			mapW = 620.0f;
		if (mapW < 320.0f)
			mapW = 320.0f;
		float mapH = mapW * (kPicH / kPicW);
		if (mapH > ch - 70.0f) {
			mapH = ch - 70.0f;
			mapW = mapH * (kPicW / kPicH);
		}
		const float panelW = 240.0f;
		const float total  = mapW + 16.0f + panelW;
		const float mx = (cw - total) * 0.5f, my = (ch - mapH) * 0.5f + 10.0f;
		const float px = mx + mapW + 16.0f;
		const float s  = mapW / kPicW; // the picture's units to the canvas

		// the sea
		d.rect_gradient(mx, my, mapW, mapH, SMS_RGB(70, 150, 205), SMS_RGB(40, 105, 170));
		for (int i = 1; i < 8; i++) { // a faint grid, as on a chart
			d.line(mx + mapW * i / 8.0f, my, mx + mapW * i / 8.0f, my + mapH, 1.0f, SMS_RGBA(255, 255, 255, 25));
			d.line(mx, my + mapH * i / 8.0f, mx + mapW, my + mapH * i / 8.0f, 1.0f, SMS_RGBA(255, 255, 255, 25));
		}
		// the island: its shore, its sand and its green
		const int nLand = sizeof kLand / sizeof *kLand;
		for (int i = 0; i < nLand; i++)
			d.circle(mx + kLand[i][0] * s, my + kLand[i][1] * s, (kLand[i][2] + 14.0f) * s, SMS_RGBA(150, 205, 230, 140));
		for (int i = 0; i < nLand; i++)
			d.circle(mx + kLand[i][0] * s, my + kLand[i][1] * s, (kLand[i][2] + 4.0f) * s, SMS_RGB(236, 214, 150));
		for (int i = 0; i < nLand; i++)
			d.circle(mx + kLand[i][0] * s, my + kLand[i][1] * s, (kLand[i][2] - 8.0f) * s, SMS_RGB(120, 180, 90));
		// the frame and its name
		d.rect_outline(mx, my, mapW, mapH, 3.0f, SMS_RGB(90, 60, 30));
		say(mx + 12, my + 10, 22, SMS_RGB(255, 240, 200), SMS_TEXT_OUTLINE, T("Isle Delfino"));

		// the places
		for (size_t i = 0; i < places.size(); i++) {
			const Place& pl = places[i];
			const float x = mx + pl.x * mapW, y = my + pl.y * mapH;
			const bool on = (int)i == sel;
			if (on) {
				const float pulse = 9.0f + 2.0f * sinf((float)now * 6.0f);
				d.circle_outline(x, y, pulse, 2.5f, SMS_RGB(255, 230, 60));
			}
			d.circle(x, y, 6.0f, SMS_RGB(60, 40, 20));
			d.circle(x, y, 4.5f, goes(pl) ? SMS_RGB(230, 40, 40) : SMS_RGB(150, 150, 150));
			if (pl.open || on) {
				const float size = on ? 13.0f : 10.0f;
				const int flags  = SMS_TEXT_OUTLINE | (pl.onMap ? SMS_TEXT_CENTER : 0);
				say(pl.onMap ? x : x + 10, pl.onMap ? y + 8 : y - 6, size, pl.open ? SMS_RGB(255, 255, 255) : SMS_RGB(200, 200, 200),
				    flags, shownName(pl).c_str());
			}
		}

		// the panel: the place chosen, its picture and what is known of it
		drawPanel(px, my, panelW, mapH);

		// what the buttons do
		char help[900];
		// in the buttons of the player's own controller (setting "prompts"; the port reads every controller as
		// the game's, its bottom face button as A and the right one as B, so a Switch controller's B is A)
		snprintf(help, sizeof help, T("%s   %s teleport   %s close"), setting("prompts", 0) == 4 ? T("Arrow keys move") : T("Move to a level"),
		         buttonName(false).c_str(), buttonName(true).c_str());
		std::string helpLine = help;
		if (levelsApi()) {
			snprintf(help, sizeof help, T("%s custom levels"), pageButtonName().c_str());
			helpLine += std::string("   ") + help;
		}
		say(cw * 0.5f, my + mapH + 8, 12, SMS_RGB(255, 255, 255), SMS_TEXT_SHADOW | SMS_TEXT_CENTER, helpLine.c_str());
		if (shadowMarioFirst())
			say(cw * 0.5f, my + mapH + 26, 12, SMS_RGB(255, 170, 90), SMS_TEXT_SHADOW | SMS_TEXT_CENTER,
			       state().area == 1 ? T("Shadow Mario is here in Delfino Plaza. Catch him first")
			                         : T("Shadow Mario is in Delfino Plaza. Teleporting takes you there until you catch him"));
	}

	// the Custom levels page: the levels installed, like a list of servers, and the one chosen at the side
	// a custom level's picture: picture.png in its folder (the World editor takes it), loaded once
	SmsImage levelPicture(const SmsLevelInfo& l)
	{
		const std::string file = std::string(l.folder) + "/picture.png";
		std::map<std::string, SmsImage>::iterator it = pictures.find(file);
		if (it != pictures.end())
			return it->second;
		FILE* f = l.folder[0] ? fopen(file.c_str(), "rb") : nullptr; // (none: no warning in the log)
		SmsImage im = 0;
		if (f) {
			fclose(f);
			im = draw().image_load ? draw().image_load(handle(), file.c_str()) : 0;
		}
		pictures[file] = im;
		return im;
	}

	// the mods of the level chosen, in the list's place: how each is there, and what A does
	void drawMods(float lx, float ly, float listW, float listH, int rows, float rowH, float top)
	{
		const SmsDrawApi& d = draw();
		char line[500];
		snprintf(line, sizeof line, T("Mods in %s"), levels[levelSel].name);
		say(lx + 12, ly + 10, wide(22, line) > listW - 24 ? 15.0f : 22.0f, SMS_RGB(255, 240, 200), SMS_TEXT_OUTLINE, line);
		rows--; // (the note at the foot)
		if (modSel >= (int)installed.size())
			modSel = 0;
		if (modSel < modTop)
			modTop = modSel;
		if (rows > 0 && modSel >= modTop + rows)
			modTop = modSel - rows + 1;
		for (int r = 0; r < rows && modTop + r < (int)installed.size(); r++) {
			const InstalledMod& m = installed[modTop + r];
			const float y = top + r * rowH;
			const bool on = modTop + r == modSel;
			d.rect(lx + 8, y, listW - 16, rowH - 4, on ? SMS_RGBA(255, 230, 60, 70) : SMS_RGBA(255, 255, 255, 14));
			if (on)
				d.rect_outline(lx + 8, y, listW - 16, rowH - 4, 2.0f, SMS_RGB(255, 230, 60));
			const int c = modChoice(levels[levelSel], m.id);
			const bool need = levelNeeds(levelSel, m.id);
			const char* how = need ? T("Needed here") : c == ALWAYS_OFF ? T("Off here") : c == ALWAYS_ON ? T("On here")
			                       : onBefore(m.id) ? T("As in the Mods menu (on)") : T("As in the Mods menu (off)");
			const SmsColor col = need ? SMS_RGB(150, 190, 255) : c == ALWAYS_OFF ? SMS_RGB(255, 140, 120) : c == ALWAYS_ON ? SMS_RGB(120, 230, 120) : SMS_RGB(190, 190, 205);
			say(lx + 18, y + 9, 13, SMS_RGB(255, 255, 255), SMS_TEXT_SHADOW, m.name.c_str());
			say(lx + listW - 20, y + 10, 11, col, SMS_TEXT_SHADOW | SMS_TEXT_RIGHT, how);
		}
		wrapText(lx + 16, ly + listH - 36, listW - 32, 10, SMS_RGB(215, 225, 240),
		         T("Only while you are in this level. The Mods menu's own switches stay as they are."));
	}

	void drawLevels(float cw, float ch)
	{
		const SmsDrawApi& d = draw();
		d.rect(0, 0, cw, ch, SMS_RGBA(0, 0, 0, 150));
		float listW = cw - 300.0f;
		if (listW > 620.0f)
			listW = 620.0f;
		if (listW < 320.0f)
			listW = 320.0f;
		float listH = listW * (kPicH / kPicW);
		if (listH > ch - 70.0f)
			listH = ch - 70.0f;
		const float panelW = 240.0f, total = listW + 16.0f + panelW;
		const float lx = (cw - total) * 0.5f, ly = (ch - listH) * 0.5f + 10.0f, px = lx + listW + 16.0f;
		const SmsColor silver = SMS_RGB(215, 225, 240);

		d.rect_gradient(lx, ly, listW, listH, SMS_RGB(40, 55, 95), SMS_RGB(25, 35, 65));
		d.rect_outline(lx, ly, listW, listH, 3.0f, SMS_RGB(90, 60, 30));
		char line[500];
		const SmsLevelsApi* lv = levelsApi();
		const bool mods = modsOpen && !levels.empty() && !installed.empty();
		if (!mods) {
			say(lx + 12, ly + 10, 22, SMS_RGB(255, 240, 200), SMS_TEXT_OUTLINE, T("Custom levels"));
			snprintf(line, sizeof line, T("Special Shines  %d"), lv ? lv->special_shines() : 0);
			say(lx + listW - 12, ly + 16, 13, silver, SMS_TEXT_SHADOW | SMS_TEXT_RIGHT, line);
		}

		const float rowH = 36.0f, top = ly + 46.0f;
		const int rows = (int)((listH - 56.0f) / rowH);
		if (mods)
			drawMods(lx, ly, listW, listH, rows, rowH, top);
		else if (levels.empty()) {
			wrapText(lx + 16, top + 6, listW - 32, 13, SMS_RGB(220, 220, 230),
			         T("No custom levels yet. Make one in the launcher's World editor, then use Export and Custom level to put it here."));
		} else {
			if (levelSel < levelTop)
				levelTop = levelSel;
			if (rows > 0 && levelSel >= levelTop + rows)
				levelTop = levelSel - rows + 1;
			for (int r = 0; r < rows && levelTop + r < (int)levels.size(); r++) {
				const int i = levelTop + r;
				const SmsLevelInfo& l = levels[i];
				const float y = top + r * rowH;
				const bool on = i == levelSel;
				d.rect(lx + 8, y, listW - 16, rowH - 4, on ? SMS_RGBA(255, 230, 60, 70) : SMS_RGBA(255, 255, 255, 14));
				if (on)
					d.rect_outline(lx + 8, y, listW - 16, rowH - 4, 2.0f, SMS_RGB(255, 230, 60));
				const bool locked = i < (int)levelMissing.size() && !levelMissing[i].empty();
				say(lx + 18, y + 3, 14, locked ? SMS_RGB(150, 150, 160) : SMS_RGB(255, 255, 255), SMS_TEXT_SHADOW, l.name);
				if (locked)
					say(lx + listW - 20, y + 21, 9, SMS_RGB(255, 140, 120), SMS_TEXT_SHADOW | SMS_TEXT_RIGHT, T("Needs mods"));
				if (l.author[0] || (i < (int)levelRating.size() && levelRating[i].second > 0)) {
					if (i < (int)levelRating.size() && levelRating[i].second > 0)
						snprintf(line, sizeof line, l.author[0] ? T("by %s   Rated %.1f") : T("%sRated %.1f"), l.author, levelRating[i].first);
					else
						snprintf(line, sizeof line, T("by %s"), l.author);
					say(lx + 18, y + 19, 10, SMS_RGB(190, 190, 205), SMS_TEXT_SHADOW, line);
				}
				if (l.shines > 0)
					snprintf(line, sizeof line, "%d / %d", l.got_shines, l.shines);
				else
					snprintf(line, sizeof line, "%d", l.got_shines);
				say(lx + listW - 20, y + 9, 14, silver, SMS_TEXT_SHADOW | SMS_TEXT_RIGHT, line);
			}
		}

		// the side panel: the level chosen
		d.rect(px, ly, panelW, listH, SMS_RGBA(20, 25, 45, 235));
		d.rect_outline(px, ly, panelW, listH, 3.0f, SMS_RGB(90, 60, 30));
		if (!levels.empty()) {
			const SmsLevelInfo& l = levels[levelSel];
			// its picture (the World editor's, picture.png in its folder), 16 by 9, or where one may go
			const float iw = panelW - 24, ih = iw * 9.0f / 16.0f;
			const SmsImage im = levelPicture(l);
			if (im)
				d.image(im, px + 12, ly + 12, iw, ih, SMS_RGB(255, 255, 255));
			else {
				d.rect(px + 12, ly + 12, iw, ih, SMS_RGBA(255, 255, 255, 18));
				d.rect_outline(px + 12, ly + 12, iw, ih, 1.0f, SMS_RGBA(255, 255, 255, 60));
				say(px + 12 + iw * 0.5f, ly + 12 + ih * 0.5f - 6, 11, SMS_RGB(170, 170, 180), SMS_TEXT_SHADOW | SMS_TEXT_CENTER, T("No picture yet"));
			}
			float y = wrapText(px + 12, ly + 12 + ih + 10, panelW - 24, 16, SMS_RGB(255, 230, 60), l.name) + 4;
			if (l.author[0]) {
				snprintf(line, sizeof line, T("by %s"), l.author);
				sayIn(px + 12, panelW - 24, y, 11, SMS_RGB(190, 190, 205), SMS_TEXT_SHADOW, line);
				y += 18;
			}
			if (l.shines > 0)
				snprintf(line, sizeof line, T("Special Shines  %d of %d"), l.got_shines, l.shines);
			else
				snprintf(line, sizeof line, T("Special Shines  %d"), l.got_shines);
			sayIn(px + 12, panelW - 24, y + 4, 12, silver, SMS_TEXT_SHADOW, line);
			y += 22;
			if (l.blue_coins > 0) {
				snprintf(line, sizeof line, T("Blue coins  %d of %d"), l.got_blue_coins, l.blue_coins);
				sayIn(px + 12, panelW - 24, y, 12, SMS_RGB(150, 190, 255), SMS_TEXT_SHADOW, line);
				y += 22;
			}
			if (levelSel < (int)levelRating.size() && levelRating[levelSel].second > 0) {
				snprintf(line, sizeof line, levelRating[levelSel].second == 1 ? T("Rating  %.1f of 5  (%d vote)") : T("Rating  %.1f of 5  (%d votes)"),
				         levelRating[levelSel].first, levelRating[levelSel].second);
				sayIn(px + 12, panelW - 24, y, 12, SMS_RGB(255, 200, 90), SMS_TEXT_SHADOW, line);
				y += 22;
			}
			if (levelSel < (int)levelText.size() && !levelText[levelSel].empty())
				y = wrapText(px + 12, y + 6, panelW - 24, 11, SMS_RGB(230, 230, 235), levelText[levelSel].c_str()) + 6;
			const bool here = lv && lv->current() == levelSel;
			const bool blocked = levelSel < (int)levelMissing.size() && !levelMissing[levelSel].empty();
			if (blocked) {
				// what it needs: the mods to download (the launcher's Mods page)
				std::string mods;
				for (size_t m = 0; m < levelMissing[levelSel].size(); m++) {
					std::string one = levelMissing[levelSel][m];
					const size_t off = one.find(" (switched off)");
					if (off != std::string::npos)
						one = one.substr(0, off) + T(" (switched off)");
					mods += (m ? ", " : "") + one;
				}
				bool allOff = true;
				for (size_t m = 0; m < levelMissing[levelSel].size(); m++)
					allOff = allOff && levelMissing[levelSel][m].find("(switched off)") != std::string::npos;
				char need[1500];
				snprintf(need, sizeof need, allOff ? T("Needs %s. Switch them on in the Mods menu (F1).") : T("Needs %s. Download them on the launcher's Mods page."),
				         mods.c_str());
				wrapText(px + 12, ly + listH - 62, panelW - 24, 11, SMS_RGB(255, 140, 120), need);
			} else {
				// the mods that change there: those switched on, those switched off
				std::string change[2];
				for (size_t m = 0; canSwitchMods() && m < installed.size(); m++) {
					const bool before = onBefore(installed[m].id);
					const int c = modChoice(l, installed[m].id);
					const bool there = levelNeeds(levelSel, installed[m].id) || (c == AS_MENU ? before : c == ALWAYS_ON);
					if (there != before)
						change[there ? 0 : 1] += (change[there ? 0 : 1].empty() ? "" : ", ") + installed[m].name;
				}
				float end = ly + listH - (afterShineApi() ? 84.0f : 34.0f);
				for (int k = 1; k >= 0; k--) { // (from the foot up)
					if (change[k].empty())
						continue;
					char turn[1500];
					snprintf(turn, sizeof turn, k ? T("Switches off %s while you are there") : T("Switches on %s while you are there"), change[k].c_str());
					end -= wrapText(0, 0, panelW - 24, 10, 0, turn, true);
					wrapText(px + 12, end, panelW - 24, 10, k ? SMS_RGB(255, 170, 130) : SMS_RGB(150, 190, 255), turn);
				}
				if (afterShineApi()) {
					snprintf(line, sizeof line, T("After a Shine  %s"), afterShineNext() ? T("Next Shine") : T("Delfino Plaza"));
					sayIn(px + 12, panelW - 24, ly + listH - 78, 12, SMS_RGB(255, 230, 60), SMS_TEXT_SHADOW, line);
					snprintf(line, sizeof line, T("Losing a life  %s"), afterShineNext() ? T("Start again") : T("Delfino Plaza"));
					sayIn(px + 12, panelW - 24, ly + listH - 62, 12, SMS_RGB(255, 230, 60), SMS_TEXT_SHADOW, line);
					snprintf(line, sizeof line, T("%s changes these"), afterShineButtonName().c_str());
					sayIn(px + 12, panelW - 24, ly + listH - 46, 10, SMS_RGB(190, 190, 205), SMS_TEXT_SHADOW, line);
				}
				snprintf(line, sizeof line, here ? T("You are here") : T("%s to go there"), buttonName(false).c_str());
				sayIn(px + 12, panelW - 24, ly + listH - 26, 12, SMS_RGB(120, 230, 120), SMS_TEXT_SHADOW, line);
			}
		}

		char help[900];
		snprintf(help, sizeof help, T("%s   %s go   %s close   %s the map"), setting("prompts", 0) == 4 ? T("Up and Down choose") : T("Choose a level"),
		         buttonName(false).c_str(), buttonName(true).c_str(), pageButtonName().c_str());
		std::string helpLine = help;
		if (afterShineApi()) {
			snprintf(help, sizeof help, T("%s what comes next"), afterShineButtonName().c_str());
			helpLine += std::string("   ") + help;
		}
		if (canSwitchMods() && !levels.empty() && !installed.empty())
			helpLine += std::string("   ") + T("Right mods");
		if (mods) {
			snprintf(help, sizeof help, T("Up and Down choose   %s change   %s back"), buttonName(false).c_str(), buttonName(true).c_str());
			helpLine = help;
		}
		say(cw * 0.5f, ly + listH + 8, 12, SMS_RGB(255, 255, 255), SMS_TEXT_SHADOW | SMS_TEXT_CENTER, helpLine.c_str());
	}

	// ---------------------------------------------------------- the mod

	int load() override
	{
		// the language first: the options' words are in it (another chosen shows in them after a restart)
		pickLanguage();
		{
			std::vector<const char*> names;
			names.push_back(TM("Same as the game"));
			for (int i = 1; i <= lang::COUNT; i++)
				names.push_back(lang::shown(lang::kChoices[i]));
			optionChoice("language", TM("Language (the Mods menu changes after a restart)"), names, 0);
		}
		openKey = bindKey("open_map", "N");
		// the keyboard's own teleport and close keys: none until the player sets them (key.teleport, key.close
		// in the mod's settings.ini), shown as "Not set"
		{ // a button in the Mods menu: shows how to set the keyboard's teleport and close keys
			SmsOption o = SmsOption();
			o.size = sizeof o, o.key = "keyboard_guide", o.label = TM("How to set the keyboard keys (shows a guide)");
			o.type = SMS_OPTION_ACTION;
			o.user = this;
			o.on_change = [](SmsMod*, const char*, void* user) { static_cast<MapTeleport*>(user)->guideFrom = static_cast<MapTeleport*>(user)->core().time(); };
			config().add_option(handle(), &o);
		}
		teleportKey = bindKey("teleport", "");
		levelsKey   = bindKey("levels", "Tab");
		afterShineKey = bindKey("after_shine", "");
		closeKey    = bindKey("close", "");
		kUp     = input().key_from_name("Up");
		kDown   = input().key_from_name("Down");
		kLeft   = input().key_from_name("Left");
		kRight  = input().key_from_name("Right");
		const char* const kButtons[] = {TM("None"), TM("D-pad up"), TM("Z and D-pad up")};
		optionChoice("pad_button", TM("Controller button to open the map"), std::vector<const char*>(kButtons, kButtons + 3), 1);
		const char* const kPrompts[] = {"Xbox", "PlayStation", "Switch", "GameCube", TM("Keyboard and mouse")};
		optionChoice("prompts", TM("Button prompts for"), std::vector<const char*>(kPrompts, kPrompts + 5), 0);
		optionBool("all_levels", TM("Every level can be teleported to (not only the ones reached)"), false);
		optionBool("after_shine", TM("Custom levels go on to the next Shine and start again after a lost life"), true);
		optionBool("shadow_mario", TM("Go to Delfino Plaza first while Shadow Mario waits there"), true);
		optionBool("vacation_over", TM("Super Mario Eclipse Mario's vacation is over without all 240 Shines"), false);
		optionBool("go_back", TM("B in the episode select goes back to where you teleported from"), true);

		const SmsGameState st = state();
		if (st.save_file >= 0)
			loadVisited(st.save_file);

		// the save file's levels: read as it is chosen, and each level it goes to
		on<SmsEvSaveFile>(SMS_EV_SAVE_FILE, [this](SmsEvSaveFile& f) {
			const SmsFilesApi* fs = files();
			if (f.what == SMS_SAVE_FILE_LOADED)
				loadVisited(f.file);
			else if (f.what == SMS_SAVE_FILE_NEW) { // a new game: none yet
				visited.clear(), ownRecords.clear(), fileLoaded = f.file;
				if (fs)
					fs->remove(handle(), SMS_FILES_MOD, listName(f.file).c_str()),
					    fs->remove(handle(), SMS_FILES_MOD, recordsName(f.file).c_str());
			} else if (f.what == SMS_SAVE_FILE_ERASED && fs)
				fs->remove(handle(), SMS_FILES_MOD, listName(f.file).c_str()),
				    fs->remove(handle(), SMS_FILES_MOD, recordsName(f.file).c_str());
			else if (f.what == SMS_SAVE_FILE_COPIED && fs && f.from >= 0) {
				static char buf[64 * 1024];
				const int n = fs->read(handle(), SMS_FILES_MOD, listName(f.from).c_str(), buf, sizeof buf);
				if (n > 0 && n <= (int)sizeof buf)
					fs->write(handle(), SMS_FILES_MOD, listName(f.file).c_str(), buf, (uint32_t)n);
				else
					fs->remove(handle(), SMS_FILES_MOD, listName(f.file).c_str());
				char rec[1024];
				const int m = fs->read(handle(), SMS_FILES_MOD, recordsName(f.from).c_str(), rec, sizeof rec);
				if (m > 0 && m <= (int)sizeof rec)
					fs->write(handle(), SMS_FILES_MOD, recordsName(f.file).c_str(), rec, (uint32_t)m);
				else
					fs->remove(handle(), SMS_FILES_MOD, recordsName(f.file).c_str());
			}
		});
		// the opening over: nothing more to skip
		on<SmsEvStage>(SMS_EV_STAGE_START, [this](SmsEvStage&) {
			// The level's mods, however Mario came there; out of it, as the Mods menu has them again. Only once the stage has
			// started, as the Mods menu switches them: loading one while the stage's own threads loaded crashed the game on
			// Windows (one of them returned to null; Allebale, Dec 29)
			const SmsLevelsApi* lv = canSwitchMods() ? levelsApi() : nullptr;
			const int in = lv && lv->count() > 0 ? lv->current() : -1; // (count: the game's list read again, for current)
			if (in >= 0)
				readLevels();
			switchMods(in);
			if (!returning)
				skipping = false;
		});
		// the episode select closed for going back: the stage left loads in place of the episode chosen,
		// so none is passed through (a game without this event: warped back from it, below)
		// Mario's vacation over (vacation_over): the plaza the game picks is the one of all 240 Shines (not its first visit's)
		on<SmsEvStageLoading>(SMS_EV_STAGE_LOADING, [this](SmsEvStageLoading& l) {
			if (goingBack || !vacationOver() || l.area != 1 || l.episode == 0 || l.episode == kPlazaHome || l.reason == SMS_LEAVE_STATE_LOAD)
				return;
			info("Mario's vacation is over: Delfino Plaza's episode %d in place of %d", kPlazaHome, l.episode);
			l.episode = kPlazaHome;
		});
		on<SmsEvStage>(SMS_EV_STAGE_LOADED, [this](SmsEvStage& s) {
			airstripRestore();
			airstripFrames = vacationOver() && s.area == kAirstrip ? 60 : 0;
			airstripTold = false;
		});
		on<SmsEvScriptCall>(SMS_EV_SCRIPT_CALL, [this](SmsEvScriptCall& c) {
			airstripRestore();
			if (airstripFrames > 0 && c.name && !strcmp(c.name, "getSystemFlag") && game().flag_get && game().flag_set) {
				const int32_t now = game().flag_get(0x40000u);
				if (now < 240) {
					airstripShines = now, game().flag_set(0x40000u, 240);
					if (!airstripTold)
						airstripTold = true, info("Mario's vacation is over: the airstrip's script reads 240 Shines (the plane home is there)");
				}
			}
		});
		on<SmsEvStage>(SMS_EV_STAGE_LEAVING, [this](SmsEvStage&) { airstripRestore(), airstripFrames = 0; });
		on<SmsEvStageLoading>(SMS_EV_STAGE_LOADING, [this](SmsEvStageLoading& l) {
			if (!goingBack)
				return;
			info("back from the episode select to area %d, episode %d (instead of %d, %d)", backArea, backEpisode,
			     l.area, l.episode);
			l.area = backArea, l.episode = backEpisode;
		});
		on<SmsEvStage>(SMS_EV_STAGE_LOADED, [this](SmsEvStage& s) {
			endLeaving();
			shown = false;
			if (goingBack && s.area == backArea && s.episode == backEpisode) { // back already: its opening skipped
				goingBack = backArmed = false;
				skipping = true, skipFrom = core().time(), pressFrames = 0;
			} else if (goingBack) { // the episode select closed for going back: straight on to the stage left
				goingBack = backArmed = false;
				if (game().warp && game().warp(backArea, backEpisode)) {
					info("back from the episode select to area %d, episode %d", backArea, backEpisode);
					leaving = true, leftAt = core().time();
					skipping = returning = true, skipFrom = core().time(), pressFrames = 0;
				}
			} else if (returning) { // back: its opening skipped too
				returning = false;
				skipping = true, skipFrom = core().time(), pressFrames = 0;
			} else
				backArmed = false; // an episode chosen: here to stay
			const SmsGameState g = state();
			if (g.save_file < 0 || s.area < 0 || s.area > 254 || s.episode < 0 || s.episode > 255)
				return;
			if (sunshineWorlds() && areaKind(s.area) == SMS_AREA_TITLE)
				return;
			if (fileLoaded != g.save_file)
				loadVisited(g.save_file);
			if (visited.insert(std::make_pair(s.area, s.episode)).second)
				saveVisited();
		});
		// a custom level's own music and Yoshi's eggs (stageLook)
		on<SmsEvStageLoading>(SMS_EV_STAGE_LOADING, [this](SmsEvStageLoading& l) {
			stageForget(l.episode);
		}, SMS_PRIORITY_LATE);
		on<SmsEvStage>(SMS_EV_STAGE_LEAVING, [this](SmsEvStage&) { stageForget(-1); });
		on<SmsEvStage>(SMS_EV_STAGE_START, [this](SmsEvStage&) { trackStart(); }); // (a stage whose own music never starts)
		on<SmsEvMusic>(SMS_EV_MUSIC, [this](SmsEvMusic& m) -> int {
			if (!m.start || stageEpisode < 0)
				return SMS_CONTINUE;
			// the Shine's fanfare and a lost life's are the game's: the track ends for them, as the stage does
			if (m.id == kMusicShineGet || m.id == kMusicMiss || m.id == kMusicGameOver) {
				if (trackOn)
					trackStop(), stageTrack.clear();
				return SMS_CONTINUE;
			}
			trackStart();
			if (!trackOn)
				return SMS_CONTINUE;
			if (!stageMusic)
				stageMusic = m.id;
			return m.id == stageMusic ? SMS_CANCEL : SMS_CONTINUE;
		});
		on<SmsEvYoshiEgg>(SMS_EV_YOSHI_EGG, [this](SmsEvYoshiEgg& e) {
			if (e.kind != SMS_EGG_STAGE)
				return;
			stageLook();
			if (stageEgg)
				e.present = 1;
		});
		// the game (and the other mods) see no controller while the map is up, and after it until
		// everything is let go (input->capture also kept the keyboard's key-ups from the game: a key
		// held as it opened stayed held)
		on<SmsEvPadRead>(SMS_EV_PAD_READ, [this](SmsEvPadRead& r) {
			// going back: the openings skipped with B, pressed and let go in turn (none for long: a few
			// openings can't be skipped)
			if (skipping) {
				if (core().time() - skipFrom > 12.0)
					skipping = false;
				else {
					for (int i = 0; i < 4; i++) {
						const int8_t err = r.pads[i].err;
						memset(&r.pads[i], 0, sizeof r.pads[i]);
						r.pads[i].err = err;
					}
					if ((pressFrames++ / 3) % 2 == 0)
						r.pads[0].buttons = SMS_PAD_B;
					r.pads[0].err = 0;
					return;
				}
			}
			// the episode select a teleport opened: B (pressed anew) goes back, A closing it for us
			if (backArmed && state().mode == SMS_MODE_TITLE) {
				bool b = false;
				for (int i = 0; i < 4; i++)
					b = b || (r.pads[i].err == 0 && (r.pads[i].buttons & SMS_PAD_B));
				b = b || keyHeld(closeKey); // the keyboard's close key, when one is set
				if (!goingBack && b && !bHeld) {
					goingBack = true, pressFrames = 0;
					sound(SMS_SOUND_CANCEL);
				}
				bHeld = b;
				if (goingBack) {
					for (int i = 0; i < 4; i++) {
						const int8_t err = r.pads[i].err;
						memset(&r.pads[i], 0, sizeof r.pads[i]);
						r.pads[i].err = err;
					}
					// A pressed and let go in turn, until the select takes it
					if ((pressFrames++ / 3) % 2 == 0)
						r.pads[0].buttons = SMS_PAD_A;
					r.pads[0].err = 0;
					return;
				}
			}
			if (waitRelease && !shown && !leaving && allLetGo())
				waitRelease = false;
			if (!shown && !leaving && !waitRelease)
				return;
			for (int i = 0; i < 4; i++) {
				const int8_t err = r.pads[i].err;
				memset(&r.pads[i], 0, sizeof r.pads[i]);
				r.pads[i].err = err;
			}
		}, SMS_PRIORITY_EARLY);
		// nothing hurts him while the map is up
		on<SmsEvent>(SMS_EV_PLAYER_DAMAGE, [this](SmsEvent&) { return shown || leaving ? SMS_CANCEL : SMS_CONTINUE; });

		on<SmsEvFrame>(SMS_EV_FRAME, [this](SmsEvFrame&) {
			airstripRestore();
			if (airstripFrames > 0)
				airstripFrames--;
			const SmsGameState st = state();
			if (st.mode == SMS_MODE_STAGE)
				trackCoins(st);
			if (leaving) {
				// the stage left (an episode select is up, or the next stage loading), or the warp never came
				if (st.mode != SMS_MODE_STAGE || core().time() - leftAt > 6.0)
					endLeaving();
				return;
			}
			if (!shown) {
				if (canOpen(st) && openPressed())
					openMap();
				return;
			}
			if (st.mode != SMS_MODE_STAGE || !st.stage_ready || st.paused) {
				closeMap(true);
				return;
			}
			controls();
		});
		on<SmsEvDraw>(SMS_EV_DRAW, [this](SmsEvDraw& d) {
			pickLanguage();
			drawGuide(d.canvas_w, d.canvas_h);
			if (shown) {
				if (page == 1)
					drawLevels(d.canvas_w, d.canvas_h);
				else
					drawMap(d.canvas_w, d.canvas_h);
			}
			if (backArmed && !goingBack && state().mode == SMS_MODE_TITLE)
				// bottom right, clear of the select's score
				say(d.canvas_w - 28.0f, d.canvas_h - 36.0f, 14, SMS_RGB(255, 255, 255), SMS_TEXT_OUTLINE | SMS_TEXT_RIGHT,
				            (buttonName(true) + "  " + T("Go back")).c_str());

		});

		applyAfterShine(); // the game keeps no choice of its own: the saved one
		info("loaded; %s opens the map", openKey > 0 ? input().key_name(openKey) : "(no key)");
		return 0;
	}
};

SMS_MOD_CLASS(MapTeleport)
