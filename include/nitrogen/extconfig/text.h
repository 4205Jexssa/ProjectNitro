///////////////////////////////////////////////////////////////////
//   _   _ _ _                                //         __      //
//  | \ | (_) |_ _ __ ___   __ _  ___ _ __    //        / /_     //
//  |  \| | | __| '__/ _ \ / _` |/ _ \ '_  \  //       / __ \    //
//  | |\  | | |_| | | (_) | (_| |  __/ | | |  //    _ / / / /    //
//  |_| \_|_|\__|_|  \___/ \__, |\___|_| |_|  //   (_)_/ /_/     //
//                         |___/              //                 //
///////////////////////////////////////////////////////////////////
// Header de:      extconfig/text.cpp                            //
// Funcion:        Manejo avanzado y facilitado de textfiles     //
// Declaraciones:  definiciones, funciones, y otros              //
///////////////////////////////////////////////////////////////////

#pragma once
#include <string.h>
#include "nitrogen/extconfig/io.h"
#include "main.h"
#include <algorithm>
#include <sstream>
#include <string>
#include "nitrogen/utildef/extconfig.hpp"


namespace ExtConfig::Text {
    std::string read_all(cpath); // Lee todo el archivo (wrapper)
    std::vector<std::string> read_lines(cpath, size_t max = 0, bool from_end = false); // Lee y separa el archivo por lineas (max = 0: todas. from_end: las ultimas max, en su orden original)

    bool write_all(cpath, const std::string& text); // Sobreescribe todo el archivo
    bool write_line(cpath, const std::string& text, int line); // Sobreescribe una linea entera
    bool write_lines(cpath, std::vector<std::string> text); // Sobreescribe todo el archivo, separando por lineas con el vector

    bool append_text(cpath, const std::string& text, bool addLinescape = false); // Agrega un texto al final del archivo
    bool append_line(cpath, const std::string& text, int line); // Agrega una linea en la posicion que el usuario desee. El numero es el indice donde iría ubicado en el vector
}


