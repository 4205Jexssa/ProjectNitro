// Katherine de Coautora JASKJAJSK
///////////////////////////////////////////////////////////////////
//   _   _ _ _                                //         _____   //
//  | \ | (_) |_ _ __ ___   __ _  ___ _ __    //   _   _|__  /   //
//  |  \| | | __| '__/ _ \ / _` |/ _ \ '_  \  //  | | / //_ <    //
//  | |\  | | |_| | | (_) | (_| |  __/ | | |  //  | |/ /__/ /    //
//  |_| \_|_|\__|_|  \___/ \__, |\___|_| |_|  //  |___/____/     //
//                         |___/              //                 //
///////////////////////////////////////////////////////////////////
//                 Infinity 4205A, Jexssa 4205J                  //
//                          Polirobots                           //
//                  Arquitectura #3 - Override                   //
//                            gmaxd                              //
///////////////////////////////////////////////////////////////////
//        Script del Sysinternals       // sysinternals/        //
//     para las herramientas basicas    //        io.cpp        //
//               del modulo             //                      //
///////////////////////////////////////////////////////////////////
// Internal Nitrogen File: Sysinternals Logging Module          //
// Learn about nitrogen at:                                     //
//                   https://github.com/TEAM4205/ProjectNitro   //
///////////////////////////////////////////////////////////////////

// Includes
#include "nitrogen/sysinternals/io.h"
#include "nitrogen/elementals/textutils.h" // Text::find_lines (TextExpression)
#include <cstring> // strlen, strchr, strncmp

bool Sysinternals::detail::initMain(){ // Abre el log principal
    if (mainLog) return true; // Ya estaba abierto (si no, se pierde el FILE* y queda abierto para siempre)
    int runid = ExtConfig::RunId::get();
    mainLog = fopen(resolvePath("logs/log_" + std::to_string(runid) + ".log").c_str(), "a"); // resolvePath: si no, fopen no sabe que es la SD
    return mainLog != nullptr;
}

bool Sysinternals::detail::initFile(const char* path){ // Abre el archivo
    if (files.count(path)) return true; // Ya estaba abierto
    int runid = ExtConfig::RunId::get();
    FILE* f = fopen((resolvePath(path) + "_" + std::to_string(runid)).c_str(), "a");
    if (!f) return false; // Si no, files[path] quedaria en nullptr y appendFile escribiria a la nada
    files[resolvePath(path)] = f;
    return true;
}

void Sysinternals::detail::appendMain(std::string text){ // Agrega en el main
    // Lambda: pros::Task no acepta argumentos extra. text y el FILE* se copian para que sobrevivan a la task
    // La linea se arma aca (no en la task) para que el timestamp sea de cuando se pidio, no de cuando corrio la task
    std::string line = buildLine(text);
    FILE* f = mainLog;
    pros::Task write([line, f]() { appender(f, line); }, 3, TASK_STACK_DEPTH_DEFAULT, "mainWriter");
}

void Sysinternals::detail::appendFile(const char* path, std::string text){ // Agrega en el secundario
    auto it = files.find(resolvePath(path)); // find y no [], porque [] crea una entrada nullptr si no existe
    if (it == files.end()) return; // No esta abierto
    std::string line = buildLine(text);
    FILE* f = it->second; // Se copia el FILE*: la task no toca el map (no es thread safe)
    pros::Task write([line, f]() { appender(f, line); }, 3, TASK_STACK_DEPTH_DEFAULT, "fileWriter");
}

bool Sysinternals::detail::closeFile(const char* path){ // Cierra el archivo
    auto it = files.find(resolvePath(path));
    if (it == files.end()) return false;
    std::lock_guard<pros::Mutex> lock(mtx); // Espera a que termine de escribir lo que estaba escribiendo
    fclose(it->second);
    files.erase(it);
    return true; // Limitacion: una task ya lanzada pero que aun no corrio escribiria en un FILE* cerrado, cerrar al final
}

std::string Sysinternals::detail::timestamp(){ // Da el timestamp en texto
    std::uint32_t ms = pros::millis(); // Desde que arranco el programa
    char buf[24];
    // %02u/%03u rellenan con ceros. Los minutos no se limitan a 59 (pasar de 99 minutos solo agranda el texto)
    snprintf(buf, sizeof(buf), "[%02lu:%02lu.%03lu]", (unsigned long)(ms / 60000), (unsigned long)(ms / 1000 % 60), (unsigned long)(ms % 1000));
    return buf;
}

std::string Sysinternals::detail::buildLine(std::string in){ // Formatea el texto, el timestamp, y el \n
    return timestamp() + " " + in + "\n";
}

bool Sysinternals::detail::appender(FILE* file, std::string text){ // El escritor real
    if (!file) return false;
    std::lock_guard<pros::Mutex> lock(mtx); // Una sola task escribe a la vez
    bool ok = fputs(text.c_str(), file) >= 0;
    return fflush(file) == 0 && ok; // flush siempre: si el robot se apaga de golpe, no se pierde nada en el buffer
}

// Auxiliares
void Sysinternals::detail::initBuffer(std::string path){ // Inicia un buffer
    buffers[path] = BufferLog{{}, 0};
}

void Sysinternals::detail::closeBuffer(std::string path){ // Cierra un buffer
    auto it = buffers.find(path);
    if(it==buffers.end()) return;
    buffers.erase(it);
}

void Sysinternals::detail::appendBuffer(std::string path, std::string line){ // Agrega a un buffer la linea
    auto it = buffers.find(path);
    if(it==buffers.end()) return;
    size_t max = it->second.maxSize;
    if (it->second.buffer.size() >= max)
    {it->second.buffer.erase(it->second.buffer.begin());}
    it->second.buffer.emplace_back(line);
}

// Ojito con esta funcion que es bien peligrosa: no sabemos como funciona en un brain real con su capa de FAT, y puede fallar, no aseguramos nd
void Sysinternals::detail::reloadBuffer(std::string path){ // Recarga un buffer desde la MicroSD
    auto it = buffers.find(path);
    if(it==buffers.end()) return;
    size_t max = it->second.maxSize;
    it->second.buffer = ExtConfig::Text::read_lines(path.c_str(), max, true);
}

void Sysinternals::detail::setMaxBuffer(std::string path, size_t max){ // Settea el maximo de lineas de un buffer
    auto it = buffers.find(path);
    if(it==buffers.end()) return;
    it->second.maxSize = max;
}

size_t Sysinternals::detail::getMaxBuffer(std::string path){ // Devuelve el maximo de lineas de un buffer
    auto it = buffers.find(path);
    if(it==buffers.end()) return 0;
    return it->second.maxSize;
}

void Sysinternals::detail::clearBuffer(std::string path){ // Vacía un buffer
    auto it = buffers.find(path);
    if(it==buffers.end()) return;
    it->second.buffer = {};
}

// Auxiliares: Expresiones
static const char* LEVEL_NAMES[] = { "INFO", "WARN", "ERROR", "CRITIC" }; // Se indexa con el enum Level (mismo orden). Lo usan expandOutputFormat y pickLevel

std::string Sysinternals::detail::expandOutputFormat(std::string& fmt, Sysinternals::enums::Level lvl, const char* code, std::string& msg){ // Expande el formato output
    std::string out;
    size_t i = 0;
    while (i < fmt.size()){
        // Un token va entre dos %: "%code.3%". Si el char actual no es % (o no hay % que cierre) se copia tal cual
        size_t j = (fmt[i] == '%') ? fmt.find('%', i + 1) : std::string::npos;
        if (j == std::string::npos){ out += fmt[i++]; continue; }

        std::string tok = fmt.substr(i + 1, j - i - 1); // Lo de adentro de los %: "code.3"
        int cut = -1; // -1 = no recortar
        size_t dot = tok.find('.');
        if (dot != std::string::npos){ cut = atoi(tok.c_str() + dot + 1); tok.resize(dot); } // "code.3" -> tok = "code", cut = 3

        std::string val;
        if (tok.empty()) val = "%"; // %% da un % de verdad
        else if (tok == "time"){ // timestamp() viene como [mm:ss.ms]: se le quitan los corchetes (si el usuario los quiere, los escribe en el formato)
            std::string t = timestamp();
            val = t.substr(1, t.size() - 2);
        }
        else if (tok == "level") val = LEVEL_NAMES[lvl];
        else if (tok == "code") val = code ? code : ""; // Si le pasan nullptr, string(nullptr) se cae
        else if (tok == "message") val = msg;
        else { out += '%'; i++; continue; } // Token que no existe: se deja el % y se sigue, asi "50% de %code%" no se rompe

        if (cut >= 0 && static_cast<size_t>(cut) < val.size()) val.resize(cut); // Recorta a las primeras 'cut' letras (size_t: si no, se compara con signo)
        out += val;
        i = j + 1; // Salta el % que cierra
    }
    return out;
}
// TimeExpression: filtro por el timestamp [mm:ss.ms] de cada linea
// Un tiempo se guarda como 3 campos {minuto, segundo, milesima}, y -1 en un campo significa "comodin" (no importa)
// Se compara campo por campo (como un diccionario: primero minutos, luego segundos...) saltando los comodines,
// asi un filtro exacto es solo un rango donde el inicio y el final son iguales (un solo camino de codigo para todo)

static int time_field(const char* b, const char* e, bool frac){ // Convierte el texto [b, e) en el numero de un campo (-1 = comodin)
    if (b >= e) return -1; // No se indico: comodin
    int v = 0, n = 0; // valor y digitos usados
    for (; b < e; b++){
        if (*b < '0' || *b > '9') return -1; // "__" (o cualquier cosa que no sea digito): comodin
        if (!frac || n < 3){ v = v * 10 + (*b - '0'); n++; } // En las milesimas solo cuentan 3 digitos
    }
    if (frac) for (; n < 3; n++) v *= 10; // Las milesimas son decimales: ".8" = 800, ".83" = 830
    return v;
}

static void time_bound(const char* b, const char* e, int f[3]){ // Lee un tiempo del filtro ("00:12.830", "12.8", "__:12") a sus 3 campos
    // Los separadores dicen que es cada numero: antes del ':' son minutos, despues del '.' milesimas, y lo del medio segundos
    const char* c = std::find(b, e, ':');
    f[0] = (c != e) ? time_field(b, c, false) : -1; // Sin ':' no hay minutos: comodin
    if (c != e) b = c + 1;
    const char* d = std::find(b, e, '.');
    f[1] = time_field(b, d, false);
    f[2] = (d != e) ? time_field(d + 1, e, true) : -1; // Sin '.' no hay milesimas: comodin
}

static bool time_line(const char* p, int t[3]){ // Lee el timestamp al inicio de una linea ("[00:12.830] ...") a sus 3 campos
    if (*p == '[') p++;
    for (int i = 0; i < 3; i++){
        if (*p < '0' || *p > '9') return false; // No empieza con un timestamp: la linea no se puede filtrar por tiempo
        int v = 0;
        while (*p >= '0' && *p <= '9') v = v * 10 + (*p++ - '0'); // Los minutos pueden tener mas de 2 digitos
        t[i] = v;
        if (i < 2 && *p++ != (i == 0 ? ':' : '.')) return false; // Despues de minutos va ':' y despues de segundos va '.'
    }
    return true;
}

static int time_cmp(const int t[3], const int f[3]){ // <0: t va antes que f. 0: iguales. >0: t va despues (solo campos que no son comodin)
    for (int i = 0; i < 3; i++)
        if (f[i] >= 0 && t[i] != f[i]) return t[i] < f[i] ? -1 : 1; // El primer campo distinto decide
    return 0;
}

std::vector<std::string> Sysinternals::detail::pickTimeExpression(std::vector<std::string>& buf, std::string& expr, size_t& max){ // Devuelve lineas por TimeExpression
    // El filtro se lee UNA sola vez, y despues por cada linea solo se leen unos digitos y se comparan 3 enteros (sin crear strings)
    const char* b = expr.c_str();
    const char* e = b + expr.size();
    const char* plus = std::find(b, e, '+'); // "inicio+final": el rango (incluye los dos extremos)
    int lo[3], hi[3];
    time_bound(b, plus, lo);
    if (plus != e) time_bound(plus + 1, e, hi);
    else std::copy(lo, lo + 3, hi); // Sin '+': el inicio y el final son el mismo, osea un match exacto

    std::vector<std::string> out;
    int t[3];
    for (const std::string& l : buf){
        if (!time_line(l.c_str(), t)) continue;
        if (time_cmp(t, lo) < 0 || time_cmp(t, hi) > 0) continue; // Fuera del rango
        out.push_back(l);
        if (max && out.size() >= max) break; // max = 0: todas
    }
    return out;
}

// Esta funcion solo sirve para los valores por defecto del log del buffer y del string
// Si los cambias, no lo detectará nunca
std::vector<std::string> Sysinternals::detail::pickLevel(std::vector<std::string>& buf, Sysinternals::enums::Level lvl, size_t& max){ // Devuelve lineas por Level
    // En vez de buscar el nivel en TODA la linea (lento, y un mensaje que diga "ERROR" daria un falso positivo),
    // se mira solo donde va: justo despues del timestamp "[mm:ss.ms] " (o al inicio, si la linea no tiene timestamp)
    const char* name = LEVEL_NAMES[lvl];
    size_t n = strlen(name); // Se mide una vez, no por linea

    std::vector<std::string> out;
    for (const std::string& l : buf){
        const char* p = l.c_str();
        if (*p == '['){ // Salta "[mm:ss.ms] "
            p = strchr(p, ']');
            if (!p) continue; // '[' sin cerrar: no es un timestamp
            p++;
            if (*p == ' ') p++;
        }
        // strncmp compara solo n caracteres (para apenas encuentra uno distinto). El char siguiente tiene que cortar la palabra,
        // por si algun dia hay un nivel que sea el inicio de otro (ej. "WARN" y "WARNING")
        if (strncmp(p, name, n) != 0 || (p[n] != ' ' && p[n] != '|' && p[n] != '\0')) continue;
        out.push_back(l);
        if (max && out.size() >= max) break; // max = 0: todas
    }
    return out;
}

// Era un wrapper mas xdxd
std::vector<std::string> Sysinternals::detail::pickTextExpression(std::vector<std::string>& buf, std::string& expr, size_t& max){ // Devuelve lineas por TextExpression
    return ::Text::find_lines(buf, expr, max); // Ya hace exactamente esto (patron con * ? # \ y max). '::' por si algun dia hay un Text dentro de Sysinternals
}