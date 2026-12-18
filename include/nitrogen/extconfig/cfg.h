///////////////////////////////////////////////////////////////////
//   _   _ _ _                                //         __      //
//  | \ | (_) |_ _ __ ___   __ _  ___ _ __    //        / /_     //
//  |  \| | | __| '__/ _ \ / _` |/ _ \ '_  \  //       / __ \    //
//  | |\  | | |_| | | (_) | (_| |  __/ | | |  //    _ / / / /    //
//  |_| \_|_|\__|_|  \___/ \__, |\___|_| |_|  //   (_)_/ /_/     //
//                         |___/              //                 //
///////////////////////////////////////////////////////////////////
// Header de:      extconfig/cfg.cpp                             //
// Funcion:        Lectura de archivos .cfg (clave=valor)        //
// Declaraciones:  definiciones, funciones y otros               //
///////////////////////////////////////////////////////////////////

#pragma once
#include "main.h"
#include "nitrogen/extconfig/io.h"
#include <map>
#include "nitrogen/utildef/extconfig.hpp"
#include <string>

// Formato de un .cfg:
//   # comentario  (tambien vale ;)
//   clave = valor
//   [seccion]            -> las claves siguientes quedan como "seccion.clave"
//   nombre = "con espacios al borde"   -> las comillas se quitan al leer

namespace ExtConfig::Configs {
    using Map = std::map<std::string, std::string>; // clave -> valor (siempre texto, se convierte al pedirlo)

    Map parse(const std::string& text); // Convierte el texto de un .cfg en un mapa
    std::string dump(const Map& cfg, bool styled = false); // Convierte el mapa en texto de .cfg (los comentarios no se conservan). styled: agrupa en [secciones] separadas por una linea en blanco

    Map load(cpath); // Lee un .cfg de la MicroSD (mapa vacio si no se puede leer)
    bool save(cpath, const Map& cfg, bool styled = true); // Escribe el mapa en un .cfg (sobreescribe). styled: agrupa en [secciones] separadas por una linea en blanco

    std::string get(const Map& cfg, const std::string& key, const std::string& def = ""); // Devuelve el valor, o def si la clave no existe
    int get_int(const Map& cfg, const std::string& key, int def = 0); // Igual, pero entero (def si no existe o no es numero)
    double get_double(const Map& cfg, const std::string& key, double def = 0.0); // Igual, pero decimal
    bool get_bool(const Map& cfg, const std::string& key, bool def = false); // Igual, pero booleano (true/false, si/no, on/off, 1/0)
}
