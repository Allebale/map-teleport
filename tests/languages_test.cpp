// The map's pages in each language against a made-up game, what they draw written to /tmp/lang-<code>-<page>.txt
// (tools/lang/preview.py makes pictures of them): g++ -std=c++11 -Isdk/include tests/languages_test.cpp && ./a.out
#define main other_main
#include "level_mods_test.cpp"
#undef main
static std::string code;
static const char* f_lang() { return code.c_str(); }
static const char* f_area(int a) { return a == 0 || a == 1 || (a >= 2 && a <= 9) || a == 52 || (a >= 61 && a <= 92 && a != 73) ? (a % 2 ? "Stage 9" : "KE OKA") : ""; }
static SmsImage f_load(SmsMod*, const char* p) { return strstr(p, "letters/") ? 7 : 5; }
static void f_image(SmsImage, float x, float y, float w, float h, SmsColor) { rect(x, y, w, h, 0x3060A0FF); }
static void f_region(SmsImage, float x, float y, float w, float h, float u0, float v0, float u1, float v1, SmsColor c) { if (shot) fprintf(shot, "G %f %f %f %f %f %f %f %f %u\n", x, y, w, h, u0, v0, u1, v1, (unsigned)c); }
static void f_circle(float x, float y, float r, SmsColor c) { if (shot) fprintf(shot, "C %f %f %f %u\n", x, y, r, (unsigned)c); }
static void f_ring(float, float, float, float, SmsColor) {}
static void f_line(float, float, float, float, float, SmsColor) {}
static void f_clip(float, float, float, float) {}
static void f_pop() {}
static int f_flag(uint32_t) { return 0; }
int main()
{
	char t[] = "/tmp/lgXXXXXX";
	const std::string base = mkdtemp(t);
	root = base + "/mods"; mkdir(root.c_str(), 0755); mkdir((root + "/map-teleport").c_str(), 0755); mkdir((base + "/lv0").c_str(), 0755); mkdir((base + "/lv1").c_str(), 0755);
	put(base + "/lv0/level.ini", "name = Santas Village\ndescription = Help Santa save Christmas from Browser Jr. Visit a snowy Christmas village and Santa's Workshop.\nmod0 = christmas-additions|1.20.0|Christmas Additions\n"); put(base + "/lv1/level.ini", "name = x\nname.is = \xC3\x9Eorpi\xC3\xB0\n");
	const char* mods[][2] = {{"brutal-mario", "Brutal Mario"}, {"christmas-additions", "Christmas Additions"}, {"fludd-weapons", "FLUDD Weapons"}};
	for (auto& m : mods) { mkdir((root + "/" + m[0]).c_str(), 0755); put(root + "/" + m[0] + "/mod.ini", std::string("id = ") + m[0] + "\nname = " + m[1] + "\nversion = 1.0.0\n"); on[m[0]] = true; }
	static uint64_t mem[12][512]; static SmsApi api; api.size = sizeof api;
	auto* c = (SmsCoreApi*)mem[0]; auto* g = (SmsGameApi*)mem[1]; auto* d = (SmsDrawApi*)mem[2]; auto* in = (SmsInputApi*)mem[3]; auto* cf = (SmsConfigApi*)mem[4]; auto* a = (SmsAudioApi*)mem[5]; auto* lv = (SmsLevelsApi*)mem[6];
	c->size = sizeof *c, g->size = sizeof *g, d->size = sizeof *d, in->size = sizeof *in, cf->size = sizeof *cf, a->size = offsetof(SmsAudioApi, play_sound_at), lv->size = sizeof *lv, lv->magic = SMS_LEVELS_MAGIC;
	c->log = (decltype(c->log))f_log, c->subscribe = f_sub, c->mod_dir = f_dir, c->mod_id = f_id, c->is_loaded = f_loaded, c->set_mod_on = f_set, c->time = f_time;
	g->state = (decltype(g->state))f_state, g->area_name = f_area, g->language = f_lang, g->flag_get = (decltype(g->flag_get))f_flag;
	d->rect = rect, d->rect_outline = outline, d->rect_gradient = grad, d->text = text, d->text_width = wide, d->image_load = f_load, d->image = f_image, d->image_region = f_region;
	d->line = f_line, d->circle = f_circle, d->circle_outline = f_ring, d->clip_push = f_clip, d->clip_pop = f_pop;
	in->pad = f_pad, in->key_down = f_key, in->key_pressed = f_key, in->key_from_name = f_name, in->key_name = f_kn; in->bind_key = (decltype(in->bind_key))[](SmsMod*, const char*, const char*) { return 1; };
	cf->get_int = f_int, cf->get_string = f_str, cf->set_int = f_seti, cf->set_string = f_sets, cf->save = f_save, cf->add_option = f_opt;
	a->play_system_sound = f_snd;
	lv->count = f_count, lv->info = f_info, lv->enter = f_enter, lv->current = f_cur, lv->special_shines = f_sp, lv->set_after_shine = f_after, lv->after_shine = f_after2;
	api.core = c, api.game = g, api.draw = d, api.input = in, api.config = cf, api.audio = a, api.levels = lv;
	conf["all_levels"] = "1";
	const char* codes[] = {"en", "sv", "fi", "uk", "ru", "ko", "hi", "ar", "ja", "zh", "el", "fa", "tr", "cs", "vi", "th", "id", "is"};
	for (const char* one : codes) {
		code = std::string(one) + "-eclipse";
		subs.clear();
		mod = new MapTeleport(nullptr, &api);
		assert(mod->load() == 0);
		mod->pickLanguage();
		mod->build();
		printf("%s: %d places\n", one, (int)mod->places.size());
		int known = 0;
		for (size_t i = 0; i < mod->places.size(); i++) {
			known += mod->places[i].onMap;
			if (mod->shownName(mod->places[i]).find("Rock") != std::string::npos || i == 4) mod->sel = (int)i;
			if (mod->places[i].name == "Pianta Village") mod->sel = (int)i;
		}
		if (lang::now() >= lang::FI) assert(known >= 22);
		for (int page = 0; page < 3; page++) {
			shot = fopen(("/tmp/lang-" + std::string(one) + "-" + (char)('0' + page) + ".txt").c_str(), "w");
			mod->page = page > 0, mod->modsOpen = false;
			if (page) mod->readLevels();
			if (page == 2) { mod->levelSel = 0; press(SMS_PAD_RIGHT); }
			page ? mod->drawLevels(1137, 640) : mod->drawMap(1137, 640);
			fclose(shot); shot = 0;
		}
		mod->guideFrom = clk; shot = fopen(("/tmp/lang-" + std::string(one) + "-3.txt").c_str(), "w"); mod->drawGuide(1137, 640); fclose(shot); shot = 0;
	}
	puts("ok");
}
