///////////////////////////////////////////////////////////////////
//   _   _ _ _                                //         __      //
//  | \ | (_) |_ _ __ ___   __ _  ___ _ __    //        / /_     //
//  |  \| | | __| '__/ _ \ / _` |/ _ \ '_  \  //       / __ \    //
//  | |\  | | |_| | | (_) | (_| |  __/ | | |  //    _ / / / /    //
//  |_| \_|_|\__|_|  \___/ \__, |\___|_| |_|  //   (_)_/ /_/     //
//                         |___/              //                 //
///////////////////////////////////////////////////////////////////
// Header de:      Utildef                                       //
// Funcion:        Herramientas de parsing de cfg a profiles     //
// Declaraciones:  funciones externas del sistema (VEX/PROS)     //
///////////////////////////////////////////////////////////////////

#pragma once

#include "main.h"

#ifdef ___Sysinternals___INCLUDE_DETAILS___
#ifndef ___Sysinternals___Details___
#define ___Sysinternals___Details___

#define setFormatConfig(key, prop) wst = ExtConfig::Configs::get(cfg, key, ""); \
                                    if (wst != "") prf.prop = wst;
#define setEnableConfig(key, prop) wst = ExtConfig::Configs::get(cfg, key, ""); \
                                    if (wst != "") wbl = ExtConfig::Configs::get_bool(cfg, key, false); \
                                    prf.prop = wbl; 
#endif
#endif