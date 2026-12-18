///////////////////////////////////////////////////////////////////
//   _   _ _ _                                //         __      //
//  | \ | (_) |_ _ __ ___   __ _  ___ _ __    //        / /_     //
//  |  \| | | __| '__/ _ \ / _` |/ _ \ '_  \  //       / __ \    //
//  | |\  | | |_| | | (_) | (_| |  __/ | | |  //    _ / / / /    //
//  |_| \_|_|\__|_|  \___/ \__, |\___|_| |_|  //   (_)_/ /_/     //
//                         |___/              //                 //
///////////////////////////////////////////////////////////////////
// Header de:      textutils.cpp                                 //
// Funcion:        Utilidades basicas de la librería             //
// Declaraciones:  definiciones y funciones                      //
///////////////////////////////////////////////////////////////////

#pragma once
#include "main.h"
#include <cstdarg> // va_list

namespace Text {
    // Funciones
    std::string trim(const std::string& s); // Elimina todos los espacios
    std::vector<std::string> split(const std::string& s, std::string separator); // Separa un texto por un delimitador

    // "Regex" barato (patron tipo glob: * ? # \)
    bool match(const char* s, const char* pattern); // Verifica si TODO el texto cumple el patron (sin memoria extra)
    bool match(const std::string& s, const std::string& pattern); // Lo mismo, con strings (wrapper)
    // Formato C (printf) a string
    std::string fmtchars_to_string(const char* fmt, ...) __attribute__((format(printf, 1, 2))); // Arma un string con formato de C: ("Bateria %d%%", 18) -> "Bateria 18%"
    std::string vfmtchars_to_string(const char* fmt, va_list args); // Lo mismo, pero con los argumentos ya juntados (para funciones que reciben ... y lo pasan)

    std::vector<std::string> find_lines(const std::vector<std::string>& lines, const std::string& pattern, size_t max = 0); // Las lineas que cumplen el patron (max = 0: todas)
}

