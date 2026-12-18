///////////////////////////////////////////////////////////////////
//   _   _ _ _                                //         __      //
//  | \ | (_) |_ _ __ ___   __ _  ___ _ __    //        / /_     //
//  |  \| | | __| '__/ _ \ / _` |/ _ \ '_  \  //       / __ \    //
//  | |\  | | |_| | | (_) | (_| |  __/ | | |  //    _ / / / /    //
//  |_| \_|_|\__|_|  \___/ \__, |\___|_| |_|  //   (_)_/ /_/     //
//                         |___/              //                 //
///////////////////////////////////////////////////////////////////
// Header de:      Utildef                                       //
// Funcion:        Definiciones y herramientas utiles para todos //
// Declaraciones:  funciones externas del sistema (VEX/PROS)     //
///////////////////////////////////////////////////////////////////

#pragma once

// Librerias
#include "main.h"


// API Interna de VEX
extern "C" void vexSystemExitRequest(void); // Pide al sistema VEX cerrar el programa

// Defines Globales
#ifndef ___Global___UtilDefines___
#define ___Global___UtilDefines___

#define quit() vexSystemExitRequest()
#define str(x) std::to_string(x)

#endif

