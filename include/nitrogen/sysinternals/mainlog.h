///////////////////////////////////////////////////////////////////
//   _   _ _ _                                //         __      //
//  | \ | (_) |_ _ __ ___   __ _  ___ _ __    //        / /_     //
//  |  \| | | __| '__/ _ \ / _` |/ _ \ '_  \  //       / __ \    //
//  | |\  | | |_| | | (_) | (_| |  __/ | | |  //    _ / / / /    //
//  |_| \_|_|\__|_|  \___/ \__, |\___|_| |_|  //   (_)_/ /_/     //
//                         |___/              //                 //
///////////////////////////////////////////////////////////////////
// Header de:      sysinternals/mainlog.cpp                      //
// Funcion:        Handler de log principal de la librería       //
// Declaraciones:  definiciones y funciones                      //
///////////////////////////////////////////////////////////////////

#pragma once
#include "nitrogen/extconfig/cfg.h"
#include "nitrogen/sysinternals/io.h"
#include "nitrogen/elementals/textutils.h" // ::Text::vfmtchars_to_string
#include "nitrogen/extconfig/text.h"
#include "main.h"
#include "nitrogen/extconfig/runid.h"
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <string>
#include <vector>

namespace Sysinternals::MainLog {
    // Configuraciones principales
    void enable_output(Sysinternals::enums::Level profile, Sysinternals::enums::Dest destination, bool on = true); // Prende o apaga un destino en un perfil
    void set_format(Sysinternals::enums::Level profile, Sysinternals::enums::Dest destination, std::string& format); // Plantilla del nivel de un destino. %time% devuelve el tiempo en texto sin corchetes
    void load_profile_from_file(Sysinternals::enums::Level profile, const char* path); // Carga un perfil desde un archivo en la MicroSD
    void save_current_profile(Sysinternals::enums::Level profile, const char* path); // Guarda un perfil a un archivo
    void set_control_rumble(Sysinternals::enums::Level profile, const char* rumble); // Define el patron de vibracion de un 
    void set_string_pointer(Sysinternals::enums::Level profile, std::string* string); // Define el puntero de un perfil

    // Funciones de logs
    void log_info(const char* code, const char* msg, ...); // Loguea un mensaje como info
    void log_warn(const char* code, const char* msg, ...); // Loguea un mensaje como advertencia
    void log_error(const char* code, const char* msg, ...); // Loguea un mensaje como error
    void log_critical(const char* code, const char* msg, ...); // Loguea un mensaje como error critico

    // Funciones para obtener del log
    std::vector<std::string> fetch_all_log(Sysinternals::enums::Source source = Sysinternals::enums::Source::BUFFER);
    std::vector<std::string> fetch_log_by_lines(size_t n, Sysinternals::enums::Source source = Sysinternals::enums::Source::BUFFER); // Obtiene las ultimas X lineas del log 
    std::vector<std::string> fetch_log_by_timestamp(const std::string& timefilter, size_t maxLines = 0, Sysinternals::enums::Source source = Sysinternals::enums::Source::BUFFER); // Obtiene las lineas que apliquen al filtro de tiempo. Si maxLines = 0, no hay limite
    std::vector<std::string> fetch_log_by_level(Sysinternals::enums::Level level, size_t maxLines = 0, Sysinternals::enums::Source source = Sysinternals::enums::Source::BUFFER); // Obtiene las lineas de la categoría indicada.
    std::vector<std::string> fetch_log_by_expression(const std::string& expression, size_t maxLines = 0, Sysinternals::enums::Source source = Sysinternals::enums::Source::BUFFER); // Obtiene las lineas que coinciden con el Match Expression (ver docs en TextUtils)
    // Formato de filtro de tiempo: 
    //      "00:00.00": obtiene los logs que hagan el match exacto
    //      "00:__.00": la parte reemplazada por "__" es ignorada 
    //                  (osea obtendria solamente los logs del minuto 0 y milesima 0, de cada segundo)
    //      "00.00": Si no se indica (como la hora en este caso, o puede ser en la milesima), es igual que el __
    //      "00:00:00+01:00.00": Obtiene un rango (este rango tambien puede usar los formatos de arriba combinados)

    // Funciones de configuracion del log
    // Maxym acuerdate de usar resolvePath pls
    void enable_log_buffer(bool on = true); // Activa o desactiva llevar un buffer del log
    void set_log_buffer_max_size(int maxLines); // Settea la maxima cantidad de lineas que un buffer puede llevar
    int get_log_buffer_max_size(); // Devuelve la maxima cantidad de lineas que un buffer puede llevar
    void refresh_log_buffer(); // Relee el buffer desde el flush de la MicroSD.
    void clear_log_buffer(); // Vacia el buffer
}
