// Pinchi Gabriela w aun la quiero 💔
//////////////////////////////////////////////////////////////////
//   _   _ _ _                                //         _____  //
//  | \ | (_) |_ _ __ ___   __ _  ___ _ __    //   _   _|__  /  //
//  |  \| | | __| '__/ _ \ / _` |/ _ \ '_  \  //  | | / //_ <   //
//  | |\  | | |_| | | (_) | (_| |  __/ | | |  //  | |/ /__/ /   //
//  |_| \_|_|\__|_|  \___/ \__, |\___|_| |_|  //  |___/____/    //
//                         |___/              //                //
//////////////////////////////////////////////////////////////////
//                 Infinity 4205A, Jexssa 4205J                 //
//                          Polirobots                          //
//                  Arquitectura #3 - Override                  //
//                            gmaxd                             //
//////////////////////////////////////////////////////////////////
//         Script del ExtConfig         // extconfig/           //
//      para el manejo de archivos      //       cfg.cpp        //
//       de configuracion (.cfg)        //                      //
//////////////////////////////////////////////////////////////////
// Internal Nitrogen File: ExtConfig uSD Module                 //
// Learn about nitrogen at:                                     //
//                   https://github.com/TEAM4205/ProjectNitro   //
//////////////////////////////////////////////////////////////////

#include "nitrogen/extconfig/cfg.h"
#include "nitrogen/elementals/textutils.h" // Text:: global (se escribe ::Text:: porque dentro de ExtConfig existe otro namespace Text)
#include <algorithm>
#include <cctype>
#include <cstdlib>

ExtConfig::Configs::Map ExtConfig::Configs::parse(const std::string& text){ // Convierte el texto de un .cfg en un mapa
    Map cfg;
    std::string section = ""; // La seccion actual, vacia si todavia no hay ninguna

    for (const std::string& raw : ::Text::split(text, "\n")){ // Linea por linea
        std::string line = ::Text::trim(raw); // El trim tambien se come el \r de los archivos de Windows

        if (line.empty() || line[0] == '#' || line[0] == ';') continue; // Linea vacia o comentario

        if (line.front() == '[' && line.back() == ']'){ // [seccion]
            section = ::Text::trim(line.substr(1, line.size() - 2));
            continue;
        }

        size_t eq = line.find('='); // Solo corta en el primer '=', asi el valor puede tener mas
        if (eq == std::string::npos) continue; // Sin '=' no es una clave, se ignora

        std::string key = ::Text::trim(line.substr(0, eq));
        std::string value = ::Text::trim(line.substr(eq + 1));
        if (key.empty()) continue;

        // "valor" entre comillas: se quitan (sirve para guardar espacios en los bordes)
        if (value.size() >= 2 && value.front() == '"' && value.back() == '"'){
            value = value.substr(1, value.size() - 2);
        }

        if (!section.empty()) key = section + "." + key;
        cfg[key] = value; // Si la clave se repite gana la ultima
    }

    return cfg;
}

static std::string cfg_line(const std::string& key, const std::string& v){ // Arma una linea "clave=valor\n"
    // Con espacios en los bordes se guarda entre comillas, porque al leer el trim se los comeria
    bool needsQuotes = !v.empty() && (isspace(static_cast<unsigned char>(v.front())) || isspace(static_cast<unsigned char>(v.back())));
    return key + "=" + (needsQuotes ? "\"" + v + "\"" : v) + "\n";
}

static size_t cfg_section_dot(const std::string& key){ // Donde se corta la seccion de una clave ("pid.kp" -> 3). npos = no tiene seccion
    size_t dot = key.find('.'); // El PRIMER punto: "a.b.c" queda como [a] b.c (parse lo vuelve a juntar igual)
    // ".x" daria una seccion vacia, y "x." una clave vacia (que parse ignora): esas se dejan planas para no perderlas
    if (dot == 0 || dot + 1 >= key.size()) return std::string::npos;
    return dot;
}

std::string ExtConfig::Configs::dump(const Map& cfg, bool styled){ // Convierte el mapa en texto de .cfg
    // Ojo: un valor con salto de linea rompe el archivo (no se escapa)
    std::string out = "";

    if (!styled){ // Plano: las claves con seccion se guardan completas ("seccion.clave=valor"), y al leerlas vuelven igual
        for (const auto& kv : cfg) out += cfg_line(kv.first, kv.second);
        return out;
    }

    // Con estilo, primero van las claves SIN seccion: tienen que estar arriba del primer [..], si no parse les pegaria esa seccion
    for (const auto& kv : cfg)
        if (cfg_section_dot(kv.first) == std::string::npos) out += cfg_line(kv.first, kv.second);

    // Despues las de cada seccion. No hace falta agruparlas a mano: el map esta ordenado alfabeticamente,
    // y todas las claves que empiezan con "pid." quedan seguidas. Solo hay que notar cuando cambia la seccion
    std::string section = ""; // La seccion de la ultima cabecera escrita (nunca es vacia, asi que la primera siempre se escribe)
    for (const auto& kv : cfg){
        size_t dot = cfg_section_dot(kv.first);
        if (dot == std::string::npos) continue; // Ya se escribio arriba
        if (kv.first.compare(0, dot, section) != 0 || section.size() != dot){ // Cambio de seccion (compare: sin crear un substr por cada clave)
            section = kv.first.substr(0, dot);
            if (!out.empty()) out += "\n"; // Una linea en blanco entre bloques (pero no al inicio del archivo)
            out += "[" + section + "]\n";
        }
        out += cfg_line(kv.first.substr(dot + 1), kv.second);
    }
    return out;
}

ExtConfig::Configs::Map ExtConfig::Configs::load(cpath){ // Lee un .cfg de la MicroSD
    return ExtConfig::Configs::parse(ExtConfig::read_all_string(path)); // Sin SD o sin archivo, el string queda vacio y el mapa tambien
}

bool ExtConfig::Configs::save(cpath, const Map& cfg, bool styled){ // Escribe el mapa en un .cfg (sobreescribe)
    return ExtConfig::write_all_string(path, ExtConfig::Configs::dump(cfg, styled));
}

std::string ExtConfig::Configs::get(const Map& cfg, const std::string& key, const std::string& def){ // Devuelve el valor, o def si la clave no existe
    auto it = cfg.find(key); // find devuelve un iterador: apunta a la clave, o a cfg.end() si no esta
    return (it == cfg.end()) ? def : it->second;
}

int ExtConfig::Configs::get_int(const Map& cfg, const std::string& key, int def){ // Igual, pero entero
    auto it = cfg.find(key);
    if (it == cfg.end()) return def;

    char* end; // strtol deja aca el puntero a donde se detuvo
    long n = strtol(it->second.c_str(), &end, 10);
    if (it->second.empty() || *end != '\0') return def; // Vacio o con basura al final ("12abc"): no es un entero
    return static_cast<int>(n);
}

double ExtConfig::Configs::get_double(const Map& cfg, const std::string& key, double def){ // Igual, pero decimal
    auto it = cfg.find(key);
    if (it == cfg.end()) return def;

    char* end;
    double n = strtod(it->second.c_str(), &end);
    if (it->second.empty() || *end != '\0') return def;
    return n;
}

bool ExtConfig::Configs::get_bool(const Map& cfg, const std::string& key, bool def){ // Igual, pero booleano
    auto it = cfg.find(key);
    if (it == cfg.end()) return def;

    std::string v = it->second;
    // Pasa todo a minuscula para que "True", "SI" y "on" valgan igual
    std::transform(v.begin(), v.end(), v.begin(), [](unsigned char c){ return std::tolower(c); });

    if (v == "true" || v == "1" || v == "si" || v == "yes" || v == "on") return true;
    if (v == "false" || v == "0" || v == "no" || v == "off") return false;
    return def; // No es ninguno de los dos
}
