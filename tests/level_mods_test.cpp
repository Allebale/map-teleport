// The Custom levels page's mods, against a made-up game: g++ -std=c++11 -Isdk/include tests/level_mods_test.cpp && ./a.out
#define private public
#define protected public
#include "../src/map_teleport.cpp"
#include <assert.h>
#include <stdarg.h>
#include <sys/stat.h>
static std::string root;
static std::map<std::string, bool> on;                    // each mod: loaded
static std::vector<std::pair<std::string, bool> > queue_; // asked, done at the next frame as the game does
static std::map<std::string, std::string> conf;
static int cur = -1, entered = -1;
static double clk;
static SmsPad padNow;
static FILE* shot;
struct Sub { uint32_t type; SmsEventFn fn; void* user; int pri; };
static std::vector<Sub> subs;
static void f_log(SmsMod*, int, const char* f, ...) { va_list a; va_start(a, f); printf("  "); vprintf(f, a); puts(""); va_end(a); }
static int f_sub(SmsMod*, uint32_t t, SmsEventFn fn, void* u, int p) { subs.push_back(Sub{t, fn, u, p}); return (int)subs.size(); }
static const char* f_dir(SmsMod*) { static std::string d; d = root + "/map-teleport"; return d.c_str(); }
static const char* f_id(SmsMod*) { return "map-teleport"; }
static int f_loaded(const char* id) { return on.count(id) && on[id]; }
static int f_set(SmsMod*, const char* id, int v) { if (!on.count(id)) return 0; queue_.push_back(std::make_pair(std::string(id), v != 0)); return 1; }
static double f_time() { return clk; }
static int f_int(SmsMod*, const char* k, int d) { return conf.count(k) ? atoi(conf[k].c_str()) : d; }
static const char* f_str(SmsMod*, const char* k, const char* d) { return conf.count(k) ? conf[k].c_str() : d; }
static void f_seti(SmsMod*, const char* k, int v) { conf[k] = std::to_string(v); }
static void f_sets(SmsMod*, const char* k, const char* v) { conf[k] = v; }
static void f_save(SmsMod*) {}
static int f_opt(SmsMod*, const SmsOption*) { return 1; }
static void f_state(SmsGameState* s) { s->mode = SMS_MODE_STAGE, s->area = cur >= 0 ? 11 : 1, s->episode = 0, s->stage_ready = 1, s->save_file = -1, s->eclipse = 1; }
static int f_count() { return 2; }
static int f_info(int i, SmsLevelInfo* o)
{
	strcpy(o->id, i ? "sunshine-arcade-2" : "christmas-mountain-177"), strcpy(o->name, i ? "Sunshine Arcade 2" : "Santas Village"), strcpy(o->author, "Allebale");
	strcpy(o->description, i ? "" : "Help Santa save Christmas from Browser Jr. Visit a snowy Christmas village and Santa's Workshop.");
	strcpy(o->folder, (root + (i ? "/../lv1" : "/../lv0")).c_str());
	o->shines = 15, o->got_shines = 4, o->blue_coins = 20;
	return 1;
}
static int f_enter(int i) { entered = i; return 1; }
static int f_cur() { return cur; }
static int f_sp() { return 17; }
static void f_after(int) {}
static int f_after2() { return 1; }
static int f_pad(int, SmsPad* p) { *p = padNow; p->connected = 1; return 1; }
static int f_key(int) { return 0; }
static int f_name(const char*) { return 1; }
static const char* f_kn(int) { return "N"; }
static void f_snd(uint32_t) {}
static void rect(float x, float y, float w, float h, SmsColor c) { if (shot) fprintf(shot, "R %f %f %f %f %u\n", x, y, w, h, (unsigned)c); }
static void outline(float x, float y, float w, float h, float, SmsColor c) { if (shot) fprintf(shot, "O %f %f %f %f %u\n", x, y, w, h, (unsigned)c); }
static void grad(float x, float y, float w, float h, SmsColor c, SmsColor) { rect(x, y, w, h, c); }
static float wide(float s, const char* t) { return (float)strlen(t) * s * 0.56f; }
static float text(float x, float y, float s, SmsColor c, int f, const char* t) { if (shot) fprintf(shot, "T %f %f %f %u %d %s\n", x, y, s, (unsigned)c, f, t); return wide(s, t); }
static MapTeleport* mod;
static void send(uint32_t type, void* e) { std::vector<Sub> s = subs; std::stable_sort(s.begin(), s.end(), [](const Sub& a, const Sub& b) { return a.pri < b.pri; }); for (size_t i = 0; i < s.size(); i++) if (s[i].type == type) { SmsEvent ev; memset(&ev, 0, sizeof ev); ev.type = type, ev.data = e, ev.size = 512; s[i].fn(nullptr, &ev, s[i].user); } }
static void frame()
{
	clk += 1 / 60.0;
	for (size_t i = 0; i < queue_.size(); i++) on[queue_[i].first] = queue_[i].second;
	queue_.clear();
}
static void press(uint16_t b) { padNow.held = b; mod->controls(); frame(); padNow.held = 0; mod->controls(); frame(); clk += 1; }
static void stage(int level) // the stage goes: loading, then loaded
{
	SmsEvStageLoading l = SmsEvStageLoading(); l.area = level >= 0 ? 11 : 1;
	cur = level < 0 && cur >= 0 ? -1 : cur;
	send(SMS_EV_STAGE_LOADING, &l); assert(queue_.empty()); frame();
	cur = level;
	SmsEvStage s = SmsEvStage(); s.area = l.area; send(SMS_EV_STAGE_LOADED, &s);
	assert(queue_.empty()); // nothing switched while a stage loads
	frame(); send(SMS_EV_STAGE_START, &s); frame();
}
static void put(const std::string& p, const std::string& t) { FILE* f = fopen(p.c_str(), "w"); assert(f); fputs(t.c_str(), f); fclose(f); }
static void draws(const char* file) { shot = fopen(file, "w"); mod->drawLevels(1137, 640); fclose(shot); shot = 0; }
int main()
{
	setvbuf(stdout, 0, _IONBF, 0);
	char t[] = "/tmp/lmXXXXXX";
	const std::string base = mkdtemp(t);
	root = base + "/mods"; mkdir(root.c_str(), 0755); mkdir((base + "/lv0").c_str(), 0755); mkdir((base + "/lv1").c_str(), 0755);
	const char* mods[][3] = {{"brutal-mario", "Brutal Mario", "1.0.0"}, {"christmas-additions", "Christmas Additions", "1.20.0"}, {"first-person", "First Person", "1.3.3"}, {"fludd-weapons", "FLUDD Weapons", "1.4.2"}, {"map-teleport", "Map Teleport", "1.6.0"}, {"colour-help", "Colour Help", "1.0.0"}};
	for (auto& m : mods) { mkdir((root + "/" + m[0]).c_str(), 0755); put(root + "/" + m[0] + "/mod.ini", std::string("id = ") + m[0] + "\nname = " + m[1] + "\nversion = " + m[2] + "\n"); on[m[0]] = true; }
	mkdir((root + "/textures").c_str(), 0755); // no mod
	on["christmas-additions"] = on["colour-help"] = false;
	put(base + "/lv0/level.ini", "name = Santas Village\nmod0 = christmas-additions|1.20.0|Christmas Additions\n"); put(base + "/lv1/level.ini", "name = x\n");
	static uint64_t mem[12][512]; static SmsApi api; api.size = sizeof api;
	auto* c = (SmsCoreApi*)mem[0]; auto* g = (SmsGameApi*)mem[1]; auto* d = (SmsDrawApi*)mem[2]; auto* in = (SmsInputApi*)mem[3]; auto* cf = (SmsConfigApi*)mem[4]; auto* a = (SmsAudioApi*)mem[5]; auto* lv = (SmsLevelsApi*)mem[6];
	c->size = sizeof *c, g->size = offsetof(SmsGameApi, state) + 8, d->size = sizeof *d, in->size = sizeof *in, cf->size = sizeof *cf, a->size = offsetof(SmsAudioApi, play_sound_at), lv->size = sizeof *lv, lv->magic = SMS_LEVELS_MAGIC;
	c->log = (decltype(c->log))f_log, c->subscribe = f_sub, c->mod_dir = f_dir, c->mod_id = f_id, c->is_loaded = f_loaded, c->set_mod_on = f_set, c->time = f_time;
	g->state = (decltype(g->state))f_state;
	d->rect = rect, d->rect_outline = outline, d->rect_gradient = grad, d->text = text, d->text_width = wide;
	in->pad = f_pad, in->key_down = f_key, in->key_pressed = f_key, in->key_from_name = f_name, in->key_name = f_kn; in->bind_key = (decltype(in->bind_key))[](SmsMod*, const char*, const char*) { return 1; };
	cf->get_int = f_int, cf->get_string = f_str, cf->set_int = f_seti, cf->set_string = f_sets, cf->save = f_save, cf->add_option = f_opt;
	a->play_system_sound = f_snd;
	lv->count = f_count, lv->info = f_info, lv->enter = f_enter, lv->current = f_cur, lv->special_shines = f_sp, lv->set_after_shine = f_after, lv->after_shine = f_after2;
	api.core = c, api.game = g, api.draw = d, api.input = in, api.config = cf, api.audio = a, api.levels = lv;
	mod = new MapTeleport(nullptr, &api);
	assert(mod->load() == 0);
	assert(MapTeleport::levelKey([] { SmsLevelInfo l = SmsLevelInfo(); f_info(0, &l); return l; }()) == "christmas-mountain");
	assert(MapTeleport::levelKey([] { SmsLevelInfo l = SmsLevelInfo(); f_info(1, &l); return l; }()) == "sunshine-arcade-2");
	const std::map<std::string, bool> menu = on;

	puts("1 into Christmas Mountain: Brutal Mario off, Christmas Additions (needed) on");
	mod->page = 1; mod->readLevels();
	draws("/tmp/lm1.txt");
	press(SMS_PAD_A); assert(entered == 0 && !on["brutal-mario"] && on["christmas-additions"] && on["first-person"]);
	stage(0); stage(0); assert(!on["brutal-mario"] && on["christmas-additions"]);
	puts("2 out of it: as before");
	stage(-1); assert(on == menu);
	puts("3 there without the map (a save): the same but for what it needs");
	stage(0); assert(!on["brutal-mario"] && !on["christmas-additions"]); stage(-1); assert(on == menu);
	puts("4 changed while there: at once, kept, and the list drawn");
	stage(0); mod->page = 1; mod->levelSel = 0; mod->readLevels();
	press(SMS_PAD_RIGHT); assert(mod->modsOpen && mod->installed.size() == 5);
	press(SMS_PAD_A); assert(on["brutal-mario"] && conf["level_mods.christmas-mountain"] == "brutal-mario:on"); // Brutal Mario is first
	press(SMS_PAD_A); assert(on["brutal-mario"]); // as in the menu: on
	press(SMS_PAD_A); assert(!on["brutal-mario"]);
	press(SMS_PAD_DOWN); press(SMS_PAD_A); assert(!on["christmas-additions"]); // needed: not changed
	press(SMS_PAD_DOWN); press(SMS_PAD_A); press(SMS_PAD_A); assert(mod->modSel == 2 && on["colour-help"]);
	press(SMS_PAD_DOWN); press(SMS_PAD_A); assert(!on["first-person"]);
	draws("/tmp/lm2.txt");
	press(SMS_PAD_B); assert(!mod->modsOpen);
	draws("/tmp/lm3.txt");
	stage(-1); assert(on == menu);
	puts("5 another level: nothing changed; straight from one to the other");
	stage(1); assert(on == menu); stage(0); assert(!on["brutal-mario"] && on["colour-help"]); stage(1); assert(on == menu); stage(-1); assert(on == menu);
	printf("ok, saved: %s\n", conf["level_mods.christmas-mountain"].c_str());
}
