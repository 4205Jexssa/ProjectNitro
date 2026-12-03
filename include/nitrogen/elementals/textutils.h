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

namespace Text {
    // Funciones
    std::string trim(const std::string& s); // Elimina todos los espacios
    std::vector<std::string> split(const std::string& s, std::string separator); // Separa un texto por un delimitador 
}

