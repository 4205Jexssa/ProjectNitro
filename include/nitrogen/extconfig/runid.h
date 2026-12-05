///////////////////////////////////////////////////////////////////
//   _   _ _ _                                //         __      //
//  | \ | (_) |_ _ __ ___   __ _  ___ _ __    //        / /_     //
//  |  \| | | __| '__/ _ \ / _` |/ _ \ '_  \  //       / __ \    //
//  | |\  | | |_| | | (_) | (_| |  __/ | | |  //    _ / / / /    //
//  |_| \_|_|\__|_|  \___/ \__, |\___|_| |_|  //   (_)_/ /_/     //
//                         |___/              //                 //
///////////////////////////////////////////////////////////////////
// Header de:      extconfig/runid.cpp                           //
// Funcion:        Manejo del registro de ejecución              //
// Declaraciones:  definiciones de funciones y variables         //
///////////////////////////////////////////////////////////////////

#pragma once
#include "main.h"
#include <string.h>
#include "nitrogen/extconfig/io.h"
#include <cstdint>
#include "nitrogen/utildef/extconfig.hpp"


namespace ExtConfig::RunId {
    constexpr const char* RUNID_FILE = ".runid"; // Archivo que contiene el valor (preferible no modificarlo)

    inline int runid = -1; // El runid (inline: si no, cada .cpp que incluye el header crea su propia copia y el linker falla)

    int get(); // Obtiene el runid (leyendo archivo o caché)
    void reset(int run); // Resetea el runid al que uno quiera (y guarda el archivo)
    void next(); // Settea al runid que le sigue (asegurese de usarse luego de haberlo leído)

}