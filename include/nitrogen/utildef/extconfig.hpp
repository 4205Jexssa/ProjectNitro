///////////////////////////////////////////////////////////////////
//   _   _ _ _                                //         __      //
//  | \ | (_) |_ _ __ ___   __ _  ___ _ __    //        / /_     //
//  |  \| | | __| '__/ _ \ / _` |/ _ \ '_  \  //       / __ \    //
//  | |\  | | |_| | | (_) | (_| |  __/ | | |  //    _ / / / /    //
//  |_| \_|_|\__|_|  \___/ \__, |\___|_| |_|  //   (_)_/ /_/     //
//                         |___/              //                 //
///////////////////////////////////////////////////////////////////
// Header de:      Utildef                                       //
// Funcion:        Herramientas relacionadas a los archivos      //
// Declaraciones:  funciones externas del sistema (VEX/PROS)     //
///////////////////////////////////////////////////////////////////

#pragma once

// Librerias
#include "main.h"


// Defines del ExtConfig
#ifndef ___ExtConfig___UtilDefines___
#define ___ExtConfig___UtilDefines___

#define cpath const char* path

inline std::string resolvePath(const std::string& path) {
    if (path.starts_with("/usd/")) return path;
    return "/usd/" + path;
}

#define openfile(mode) FILE *f = fopen(resolvePath(path).c_str(), mode)

#define filenoexist(value) if (!ExtConfig::available()) return value

#define filedontopen(value) if (!f) return value

#define sizevalid(value) if(size <= 0 || static_cast<std::size_t>(size) > MAX_READ){   \
                            fclose(f);                                                 \
                            return value;}

#endif

