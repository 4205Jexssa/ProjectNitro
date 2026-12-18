// Disq haciendo mi propio RegEx JAKAJSAASJKA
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
//       Script para herramientas       //                      //
//   avanzadas de manipulacion de texto //    textutils.cpp     //
//       (diseñado para ExtConfig)      //                      //
//////////////////////////////////////////////////////////////////
// Internal Nitrogen File: Text Utilities Script                //
// Learn about nitrogen at:                                     //
//                   https://github.com/TEAM4205/ProjectNitro   //
//////////////////////////////////////////////////////////////////

#include "nitrogen/elementals/textutils.h"

std::string Text::trim(const std::string& s) {
    const char* ws = " \t\n\r\f\v";

    size_t start = s.find_first_not_of(ws);
    if (start == std::string::npos)
        return "";                       // todo eran espacios (o estaba vacío)

    size_t end = s.find_last_not_of(ws);
    return s.substr(start, end - start + 1);
}

std::vector<std::string> Text::split(const std::string &s, std::string separator){
    std::vector<std::string> parts;
    if (separator.empty()) return {s}; // Sin separador no hay donde cortar (y find("") nunca avanza), devuelve el texto entero
    size_t start = 0;

    while (true) {
        size_t pos = s.find(separator, start);
        if (pos == std::string::npos) {
            parts.push_back(s.substr(start));   // último tramo
            break;
        }
        parts.push_back(s.substr(start, pos - start));
        start = pos + separator.size(); // Salta el separador entero (puede tener mas de un caracter)
    }
    return parts;
}

// Empieza la parte que hizo Claude y que es compleja:

// Compara UN caracter del texto contra UN elemento del patron (no avanza nada, solo dice si o no)
// static inline: solo existe en este .cpp y el compilador lo pega adentro de match (no cuesta una llamada)
static inline bool one(const char* p, char c){
    switch (*p){
        case '?':  return true;                    // Cualquier caracter
        case '#':  return c >= '0' && c <= '9';    // Un digito
        case '\\': return p[1] ? p[1] == c : c == '\\'; // \* \? \# \\ son literales. Un \ solito al final es un \ normal
        case '\0': return false;                   // Se acabo el patron, pero el texto no
        default:   return *p == c;                 // Literal
    }
}

bool Text::match(const char* s, const char* p){ // "Regex" barato: cero memoria, solo punteros
    // Truco clasico de wildcard: en vez de recursion (que come stack y puede ser exponencial),
    // se recuerda SOLO el ultimo * visto. Si algo falla, se vuelve ahi y el * se come un caracter mas.
    // Con un solo punto de regreso basta: un * posterior siempre puede cubrir lo que cubria el anterior
    const char* star = nullptr; // Ultimo * del patron (nullptr = no hubo)
    const char* back = nullptr; // Desde donde del texto se reintenta despues de ese *
    while (*s){
        if (*p == '*'){ star = p++; back = s; continue; } // Primero se prueba que el * no coma nada
        if (one(p, *s)){ p += (*p == '\\' && p[1]) ? 2 : 1; s++; continue; } // \x ocupa 2 en el patron
        if (star){ p = star + 1; s = ++back; continue; } // Fallo: el * se come un caracter mas y se reintenta
        return false; // Fallo y no hay * para rescatar
    }
    while (*p == '*') p++; // Texto acabado: solo se aceptan * sobrantes (pueden comer "nada")
    return !*p;
}

std::string Text::vfmtchars_to_string(const char* fmt, va_list args){ // Arma un string con formato de C, con los argumentos ya juntados
    if (!fmt) return ""; // vsnprintf con nullptr se cae
    // Primero se intenta en un buffer del stack (no reserva memoria). Casi todos los mensajes caben, y asi se formatea UNA sola vez
    char buf[128];
    va_list copy; va_copy(copy, args); // vsnprintf "gasta" la lista: se usa una copia por si toca formatear dos veces
    int len = vsnprintf(buf, sizeof(buf), fmt, copy); // Devuelve el largo que TENDRIA el texto completo, aunque no quepa
    va_end(copy);
    if (len < 0) return "";                                  // Formato invalido
    if (len < static_cast<int>(sizeof(buf))) return std::string(buf, len); // Cupo: listo
    // No cupo: ahora se sabe el largo exacto, asi que se reserva justo eso y se formatea otra vez directo en el string
    std::string out(len, '\0');
    vsnprintf(&out[0], len + 1, fmt, args); // len + 1: el \0 final va en el espacio que el string siempre guarda al final
    return out;
}

std::string Text::fmtchars_to_string(const char* fmt, ...){ // Arma un string con formato de C
    va_list args; va_start(args, fmt); // Junta los ... que vienen despues de fmt
    std::string out = Text::vfmtchars_to_string(fmt, args);
    va_end(args);
    return out;
}

bool Text::match(const std::string& s, const std::string& pattern){ return Text::match(s.c_str(), pattern.c_str()); } // Wrapper con strings

std::vector<std::string> Text::find_lines(const std::vector<std::string>& lines, const std::string& pattern, size_t max){ // Las lineas que cumplen el patron
    std::vector<std::string> out;
    const char* p = pattern.c_str(); // Se saca una vez, no en cada linea
    for (const std::string& l : lines){
        if (!Text::match(l.c_str(), p)) continue;
        out.push_back(l);
        if (max && out.size() >= max) break; // Ya hay suficientes, no se sigue recorriendo
    }
    return out;
}