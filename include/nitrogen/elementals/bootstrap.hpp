///////////////////////////////////////////////////////////////////
//   _   _ _ _                                //         __      //
//  | \ | (_) |_ _ __ ___   __ _  ___ _ __    //        / /_     //
//  |  \| | | __| '__/ _ \ / _` |/ _ \ '_  \  //       / __ \    //
//  | |\  | | |_| | | (_) | (_| |  __/ | | |  //    _ / / / /    //
//  |_| \_|_|\__|_|  \___/ \__, |\___|_| |_|  //   (_)_/ /_/     //
//                         |___/              //                 //
///////////////////////////////////////////////////////////////////
// Header de:      elementals/bootstrap.cpp                      //
// Funcion:        Inicializador de los modulos de Nitrogen      //
// Declaraciones:  definiciones y funciones                      //
///////////////////////////////////////////////////////////////////

#pragma once
#include "nitrogen/elementals/native_menu_mgr.hpp"

namespace Bootstrap {

    // Menus
    extern NativeMenuManager::Dialog __menuSDDoesntExist; // Aviso: continuar sin MicroSD? (se define en el .cpp)

    // Machines
    extern bool __finished_notifySDDoesntExist; // (se define en el .cpp)

    // Funciones
    int initialize(); // La funcion principal de Booteo. Devuelve el status.

    // Booteo de modulos

    // ExtConfig
    int initExtconfig(); // Verifica la integridad de la MicroSD (para usar ExtConfig)
    int configOverridePaths(); // Verifica si hay un archivo de overrides, y si existe, los configura

    // Sysinternals
    int initSysinternals(); // Inicia los logs principal del Sysinternals
    int overrideMainlogConfig(); // Si es posible, sobreescribe la configuracion de los perfiles por defecto

    // Manejo de excepciones
    void notifySDDoesntExist(); // Notifica si continuar sin MicroSD

    // Logchunks
    int firstLogChunks(int code); // Escribe los primeros logs a la MicroSD
}
