// Pantalla de pruebas manuales (LVGL 9) para probar lo de Sysinternals / ExtConfig / Text en el Brain real.
// Se llama desde opcontrol(). Todo lo de LVGL se toca solo desde callbacks y timers (corren en la task de LVGL, asi no hay carreras).
#include "main.h"
#include "Nitrogen.hpp"
#include "liblvgl/lvgl.h"
#include <string>
#include <vector>

namespace testui { void run(); }

namespace {
using namespace Sysinternals;
using enums::Level;
using enums::Dest;
using enums::Source;
namespace ML = Sysinternals::MainLog;
namespace OL = Sysinternals::OtherLogs;

constexpr const char* SEC = "logs/test_sec"; // Log secundario de prueba

// Estado de la prueba
Source src = Source::BUFFER;
int counter = 0, lvlIdx = 0, timeIdx = 0, exprIdx = 0;
bool secOpen = false, rumbleWarn = false, ctrlInfo = false;
std::string lastError; // Aca cae el destino STRING del nivel ERROR

const char* LVL_NAME[] = { "INFO", "WARN", "ERROR", "CRITIC" };
const char* TIME_PRESETS[] = { "00:00+00:10", "00:10+00:30", "00:30+99:59", "__:__.5" };
const char* EXPR_PRESETS[]  = { "*ERROR*", "*T0?*", "*Prueba #*", "*WARN | T*" };

// Widgets
lv_obj_t* con;      // El label de la consola
lv_obj_t* header;   // El label de arriba

lv_color_t C(uint32_t h){ return lv_color_hex(h); }

// Consola
void show(const std::string& t){ lv_label_set_text(con, t.c_str()); }

void showLines(const std::string& title, const std::vector<std::string>& v){
    std::string s = title + "  (" + std::to_string(v.size()) + " lineas)\n";
    size_t from = v.size() > 40 ? v.size() - 40 : 0; // Un label gigante cuelga LVGL: solo las ultimas 40
    if (from) s += "... (se muestran las ultimas 40)\n";
    for (size_t i = from; i < v.size(); i++) s += v[i] + "\n";
    show(s);
}

// Boton: texto, color y accion. La accion es una lambda sin capturas
lv_obj_t* mk(lv_obj_t* p, const char* t, uint32_t col, lv_event_cb_t cb){
    lv_obj_t* b = lv_button_create(p);
    lv_obj_set_size(b, LV_SIZE_CONTENT, 28);
    lv_obj_set_style_bg_color(b, C(col), 0);
    lv_obj_set_style_radius(b, 8, 0);
    lv_obj_set_style_pad_hor(b, 10, 0);
    lv_obj_set_style_shadow_width(b, 0, 0);
    lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, nullptr);
    lv_obj_t* l = lv_label_create(b);
    lv_label_set_text(l, t);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(l, C(0xffffff), 0);
    lv_obj_center(l);
    return b;
}
#define BTN(p, txt, col, ...) mk(p, txt, col, [](lv_event_t* e){ (void)e; __VA_ARGS__ })

void setBtn(lv_event_t* e, const std::string& t){ // Cambia el texto del boton que se toco
    lv_obj_t* b = lv_event_get_target_obj(e);
    lv_label_set_text(lv_obj_get_child(b, 0), t.c_str());
}

lv_obj_t* tab(lv_obj_t* tv, const char* name){
    lv_obj_t* t = lv_tabview_add_tab(tv, name);
    lv_obj_set_flex_flow(t, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_all(t, 6, 0);
    lv_obj_set_style_pad_gap(t, 6, 0);
    lv_obj_set_style_bg_color(t, C(0x0d1117), 0);
    lv_obj_set_style_bg_opa(t, LV_OPA_COVER, 0);
    return t;
}

// ---- Tests automaticos ----
struct Tester {
    std::string out; int ok = 0, total = 0;
    void check(const char* name, bool cond){
        total++; if (cond) ok++;
        out += std::string(cond ? "[OK]   " : "[FAIL] ") + name + "\n";
    }
};

void runTests(){
    Tester t;
    using std::string; using std::vector;

    // Match Expression
    t.check("match h?la", Text::match("hola", "h?la"));
    t.check("match h*", Text::match("hola", "h*"));
    t.check("match *x (no)", !Text::match("hola", "*x"));
    t.check("match # digitos", Text::match("abc123", "abc###") && !Text::match("abc12", "abc###"));
    t.check("match escape \\*", Text::match("a*b", "a\\*b"));

    // fmtchars
    t.check("fmt %d%%", Text::fmtchars_to_string("Bateria %d%%", 18) == "Bateria 18%");
    t.check("fmt largo (>128)", Text::fmtchars_to_string("%0200d", 1).size() == 200);

    // expandOutputFormat
    string f1 = "(%level.1%) %code.3%: %message%", m1 = "hola", f2 = "50% de %code%", f3 = "%%", m0 = "";
    t.check("expand tokens+corte", detail::expandOutputFormat(f1, Level::ERROR, "MD12", m1) == "(E) MD1: hola");
    t.check("expand token raro", detail::expandOutputFormat(f2, Level::INFO, "X", m0) == "50% de X");
    t.check("expand %%", detail::expandOutputFormat(f3, Level::INFO, "X", m0) == "%");

    // Filtros de lineas
    vector<string> L = { "[00:12.830] INFO | A", "[00:13.100] INFO | B", "[01:05.000] WARN | C", "[00:14.000] INFO | ERROR en el mensaje", "sin hora" };
    size_t all = 0, one = 1;
    string e1 = "00:12", e2 = "00:12+00:13", e3 = "__:05", e4 = "00:12.830", e5 = "*WARN*";
    t.check("time exacto seg", detail::pickTimeExpression(L, e1, all).size() == 1);
    t.check("time rango", detail::pickTimeExpression(L, e2, all).size() == 2);
    t.check("time comodin min", detail::pickTimeExpression(L, e3, all).size() == 1);
    t.check("time con ms", detail::pickTimeExpression(L, e4, all).size() == 1);
    t.check("time max=1", detail::pickTimeExpression(L, e2, one).size() == 1);
    t.check("level WARN", detail::pickLevel(L, Level::WARN, all).size() == 1);
    t.check("level sin falso positivo", detail::pickLevel(L, Level::ERROR, all).empty());
    t.check("text expression", detail::pickTextExpression(L, e5, all).size() == 1);

    // Configs
    ExtConfig::Configs::Map m = { {"a","1"}, {"pid.kp","2"}, {"pid.ki","3"}, {"x.y.z","w"} };
    string styled = ExtConfig::Configs::dump(m, true);
    t.check("cfg dump styled tiene [pid]", styled.find("[pid]") != string::npos);
    t.check("cfg parse(dump styled)", ExtConfig::Configs::parse(styled) == m);
    t.check("cfg parse(dump plano)", ExtConfig::Configs::parse(ExtConfig::Configs::dump(m)) == m);

    // SD
    if (!ExtConfig::available()){
        t.out += "[SKIP] No hay SD: faltan tests de archivos\n";
    } else {
        string txt;
        for (int i = 1; i <= 50; i++) txt += "linea " + std::to_string(i) + "\n";
        ExtConfig::write_all_string("test_rl.txt", txt);
        auto last3 = ExtConfig::Text::read_lines("test_rl.txt", 3, true);
        t.check("read_lines 3 del final", last3.size() == 3 && last3[0] == "linea 48" && last3[2] == "linea 50");
        auto first2 = ExtConfig::Text::read_lines("test_rl.txt", 2, false);
        t.check("read_lines 2 del inicio", first2.size() == 2 && first2[1] == "linea 2");
        t.check("read_lines max=0 (todas)", ExtConfig::Text::read_lines("test_rl.txt").size() == 50);
        t.check("read_range", ExtConfig::read_range("test_rl.txt", 0, 7) == "linea 1" && ExtConfig::read_range("test_rl.txt", -1, 5).empty());
        ExtConfig::remove("test_rl.txt");

        ExtConfig::Configs::save("test_cfg.cfg", m);
        t.check("cfg save/load", ExtConfig::Configs::load("test_cfg.cfg") == m);
        ExtConfig::remove("test_cfg.cfg");
    }
    show("TESTS: " + std::to_string(t.ok) + "/" + std::to_string(t.total) + " OK\n" + t.out);
}

// ---- Fetch ----
std::vector<std::string> doFetch(int kind){ // 0 todo, 1 ultimas 5, 2 nivel, 3 hora, 4 patron
    switch (kind) {
        case 0: return ML::fetch_all_log(src);
        case 1: return ML::fetch_log_by_lines(5, src);
        case 2: return ML::fetch_log_by_level(static_cast<Level>(lvlIdx), 0, src);
        case 3: return ML::fetch_log_by_timestamp(TIME_PRESETS[timeIdx], 0, src);
        default: return ML::fetch_log_by_expression(EXPR_PRESETS[exprIdx], 0, src);
    }
}

void buildUI(){
    lv_obj_t* scr = lv_screen_active();
    lv_obj_set_style_bg_color(scr, C(0x0d1117), 0);
    lv_obj_set_style_pad_all(scr, 0, 0);

    // Header (se refresca con un timer)
    header = lv_label_create(scr);
    lv_obj_set_pos(header, 8, 4);
    lv_obj_set_style_text_font(header, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(header, C(0x2ad4ff), 0);

    // Tabs
    lv_obj_t* tv = lv_tabview_create(scr);
    lv_tabview_set_tab_bar_position(tv, LV_DIR_TOP);
    lv_tabview_set_tab_bar_size(tv, 26);
    lv_obj_set_pos(tv, 0, 22);
    lv_obj_set_size(tv, 480, 148);
    lv_obj_set_style_bg_color(tv, C(0x0d1117), 0);
    lv_obj_t* bar = lv_tabview_get_tab_bar(tv);
    lv_obj_set_style_bg_color(bar, C(0x161b22), 0);
    lv_obj_set_style_text_color(bar, C(0x8b949e), 0);
    lv_obj_set_style_text_color(bar, C(0x2ad4ff), static_cast<lv_style_selector_t>(LV_PART_ITEMS) | LV_STATE_CHECKED);
    lv_obj_set_style_border_color(bar, C(0x2ad4ff), static_cast<lv_style_selector_t>(LV_PART_ITEMS) | LV_STATE_CHECKED);

    // ===== Tab 1: Log =====
    lv_obj_t* t1 = tab(tv, "Log");
    BTN(t1, "INFO", 0x2f6feb, ML::log_info("T01", "Prueba #%d  bat=%d%%  v=%.2f", ++counter, 87, 12.45););
    BTN(t1, "WARN", 0xb08800, ML::log_warn("T02", "Bateria baja: %s (%d)", "motor izq", ++counter););
    BTN(t1, "ERROR", 0xda3633, ML::log_error("MD12", "The motor has disconnected #%d", ++counter););
    BTN(t1, "CRITIC", 0xa371f7, ML::log_critical("SYS", "Critico #%d", ++counter););
    BTN(t1, "Spam x20", 0x30363d, for (int i = 0; i < 20; i++) ML::log_info("SPM", "Linea de spam %d", i); show("20 INFO enviados (cada uno lanza una task de escritura)"););
    BTN(t1, "Ver string ERROR", 0x30363d, show("Destino STRING (ERROR):\n" + (lastError.empty() ? std::string("(vacio: loggea un ERROR primero)") : lastError)););
    BTN(t1, "Rumble WARN: off", 0x30363d,
        rumbleWarn = !rumbleWarn; ML::enable_output(Level::WARN, Dest::RUMBLE, rumbleWarn);
        setBtn(e, std::string("Rumble WARN: ") + (rumbleWarn ? "ON" : "off")););
    BTN(t1, "Control INFO: off", 0x30363d,
        ctrlInfo = !ctrlInfo; ML::enable_output(Level::INFO, Dest::CONTROLLER, ctrlInfo);
        setBtn(e, std::string("Control INFO: ") + (ctrlInfo ? "ON" : "off"));
        if (ctrlInfo) show("Ojo: INFO no tiene control master/partner activo por defecto.\nCarga un perfil con controller.master=1 para verlo."););

    // ===== Tab 2: Fetch / Buffer =====
    lv_obj_t* t2 = tab(tv, "Fetch");
    BTN(t2, "Fuente: BUFFER", 0x238636,
        src = (src == Source::BUFFER) ? Source::SDFILE : Source::BUFFER;
        setBtn(e, std::string("Fuente: ") + (src == Source::BUFFER ? "BUFFER" : "SDFILE")););
    BTN(t2, "Todo", 0x2f6feb, showLines("fetch_all_log", doFetch(0)););
    BTN(t2, "Ultimas 5", 0x2f6feb, showLines("fetch_log_by_lines(5)", doFetch(1)););
    BTN(t2, "Nivel: INFO", 0x2f6feb,
        lvlIdx = (lvlIdx + 1) % 4; // Cada toque cambia de nivel y filtra
        setBtn(e, std::string("Nivel: ") + LVL_NAME[lvlIdx]);
        showLines(std::string("fetch_log_by_level(") + LVL_NAME[lvlIdx] + ")", doFetch(2)););
    BTN(t2, "Hora: 00:00+00:10", 0x2f6feb,
        timeIdx = (timeIdx + 1) % 4;
        setBtn(e, std::string("Hora: ") + TIME_PRESETS[timeIdx]);
        showLines(std::string("fetch_log_by_timestamp(") + TIME_PRESETS[timeIdx] + ")", doFetch(3)););
    BTN(t2, "Patron: *ERROR*", 0x2f6feb,
        exprIdx = (exprIdx + 1) % 4;
        setBtn(e, std::string("Patron: ") + EXPR_PRESETS[exprIdx]);
        showLines(std::string("fetch_log_by_expression(") + EXPR_PRESETS[exprIdx] + ")", doFetch(4)););
    BTN(t2, "Buffer: refresh", 0x30363d, ML::refresh_log_buffer(); show("Buffer recargado desde la SD (max " + std::to_string(ML::get_log_buffer_max_size()) + " lineas)"););
    BTN(t2, "Buffer: clear", 0x30363d, ML::clear_log_buffer(); show("Buffer vaciado (el archivo de la SD no se toca)"););
    BTN(t2, "Max 8 / 128", 0x30363d,
        int n = ML::get_log_buffer_max_size() == 8 ? 128 : 8; ML::set_log_buffer_max_size(n);
        show("Tamano maximo del buffer: " + std::to_string(n) + "\nLoggea mas de " + std::to_string(n) + " lineas y mira como se bota la mas vieja"););

    // ===== Tab 3: OtherLogs =====
    lv_obj_t* t3 = tab(tv, "OtherLogs");
    BTN(t3, "Abrir", 0x238636,
        secOpen = OL::open_log(SEC);
        if (secOpen){ OL::enable_log_buffer(SEC); OL::set_log_buffer_max_size(SEC, 32); }
        show(secOpen ? std::string("Abierto: /usd/") + SEC + "_" + std::to_string(ExtConfig::RunId::get()) + "\n(buffer activo, 32 lineas)\nOjo: el buffer solo guarda el nivel CRITIC por defecto"
                     : std::string("No se pudo abrir (existe la carpeta logs/ en la SD?)")););
    BTN(t3, "INFO", 0x2f6feb, OL::log_info(SEC, "S01", "Secundario info #%d", ++counter););
    BTN(t3, "ERROR", 0xda3633, OL::log_error(SEC, "S02", "Secundario error #%d", ++counter););
    BTN(t3, "CRITIC", 0xa371f7, OL::log_critical(SEC, "S03", "Secundario critico #%d", ++counter););
    BTN(t3, "Todo (SD)", 0x2f6feb, showLines("OtherLogs fetch_all_log SDFILE", OL::fetch_all_log(SEC, Source::SDFILE)););
    BTN(t3, "Todo (buffer)", 0x2f6feb, showLines("OtherLogs fetch_all_log BUFFER", OL::fetch_all_log(SEC, Source::BUFFER)););
    BTN(t3, "Nivel ERROR (SD)", 0x2f6feb, showLines("OtherLogs fetch_log_by_level ERROR", OL::fetch_log_by_level(SEC, Level::ERROR, 0, Source::SDFILE)););
    BTN(t3, "Cerrar", 0xda3633,
        bool ok = OL::close_log(SEC); secOpen = false;
        show(ok ? "Cerrado (perfiles y buffer borrados)" : "No estaba abierto");
        OL::log_info(SEC, "S99", "esto NO deberia escribirse (log cerrado)"););

    // ===== Tab 4: Tests / SD =====
    lv_obj_t* t4 = tab(tv, "Tests");
    BTN(t4, "Correr tests", 0x238636, runTests(););
    BTN(t4, "Cfg dump", 0x2f6feb,
        ExtConfig::Configs::Map m = { {"a","1"}, {"pid.kp","2"}, {"pid.ki","3"}, {"x.y","w"} };
        show("--- styled=false ---\n" + ExtConfig::Configs::dump(m, false) + "\n--- styled=true ---\n" + ExtConfig::Configs::dump(m, true)););
    BTN(t4, "Perfil ERROR -> SD", 0x2f6feb,
        ML::save_current_profile(Level::ERROR, "test_profile.cfg");
        show("save_current_profile(ERROR) -> test_profile.cfg\n\n" + ExtConfig::read_all_string("test_profile.cfg")););
    BTN(t4, "Perfil <- SD (INFO)", 0x2f6feb,
        ML::load_profile_from_file(Level::INFO, "test_profile.cfg");
        show("INFO cargo el perfil de test_profile.cfg\n(ahora INFO vibra y va al control: es el perfil de ERROR)"););
    BTN(t4, "read_lines 3 fin", 0x2f6feb,
        std::string p = "logs/log_" + std::to_string(ExtConfig::RunId::get()) + ".log";
        showLines("read_lines(3, from_end) de " + p, ExtConfig::Text::read_lines(p.c_str(), 3, true)););
    BTN(t4, "Info SD", 0x30363d,
        std::string p = "logs/log_" + std::to_string(ExtConfig::RunId::get()) + ".log";
        show(std::string("SD: ") + (ExtConfig::available() ? "OK" : "NO") + "\nRunId: " + std::to_string(ExtConfig::RunId::get()) +
             "\n" + p + ": " + std::to_string(ExtConfig::size(p.c_str())) + " bytes"););

    // ===== Consola =====
    lv_obj_t* box = lv_obj_create(scr);
    lv_obj_set_pos(box, 4, 172);
    lv_obj_set_size(box, 472, 64);
    lv_obj_set_style_bg_color(box, C(0x010409), 0);
    lv_obj_set_style_border_color(box, C(0x30363d), 0);
    lv_obj_set_style_radius(box, 8, 0);
    lv_obj_set_style_pad_all(box, 5, 0);
    con = lv_label_create(box);
    lv_label_set_long_mode(con, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(con, lv_pct(100));
    lv_obj_set_style_text_font(con, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(con, C(0xc9d1d9), 0);
    show("Nitrogen test UI\nToca un boton. El resultado sale aca (puedes deslizar para ver mas).");

    // Timer del header
    lv_timer_create([](lv_timer_t*){
        std::string s = "NITROGEN  run #" + std::to_string(ExtConfig::RunId::get()) + "  SD " + (ExtConfig::available() ? "OK" : "NO") +
                        "  buf " + std::to_string(ML::fetch_all_log(Source::BUFFER).size()) + "/" + std::to_string(ML::get_log_buffer_max_size());
        lv_label_set_text(header, s.c_str());
    }, 500, nullptr);
}
} // namespace

void testui::run(){
    // Que TODOS los niveles lleven buffer (por defecto solo CRITIC): se carga un perfil con enable.buffer=1. Asi tambien se prueba load_profile_from_file
    if (ExtConfig::available()){
        ExtConfig::write_all_string("test_buf.cfg", "[enable]\nbuffer=1\n");
        for (int l = 0; l < 4; l++) ML::load_profile_from_file(static_cast<Level>(l), "test_buf.cfg");
        ExtConfig::remove("test_buf.cfg");
    }
    ML::set_string_pointer(Level::ERROR, &lastError); // Para el boton "Ver string ERROR"
    buildUI();
    while (true) pros::delay(100); // Nada mas que hacer: todo pasa en los callbacks de LVGL
}
