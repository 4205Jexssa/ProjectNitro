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