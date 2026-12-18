///////////////////////////////////////////////////////////////////
//   _   _ _ _                                //         __      //
//  | \ | (_) |_ _ __ ___   __ _  ___ _ __    //        / /_     //
//  |  \| | | __| '__/ _ \ / _` |/ _ \ '_  \  //       / __ \    //
//  | |\  | | |_| | | (_) | (_| |  __/ | | |  //    _ / / / /    //
//  |_| \_|_|\__|_|  \___/ \__, |\___|_| |_|  //   (_)_/ /_/     //
//                         |___/              //                 //
///////////////////////////////////////////////////////////////////
// Header de:      sysinternals/otherlogs.cpp                    //
// Funcion:        Handler de logs secundarios de la librería    //
// Declaraciones:  definiciones y funciones                      //
///////////////////////////////////////////////////////////////////

#pragma once
#include "nitrogen/sysinternals/io.h"
#include <string>
#include <vector>

// Todas reciben el path del log secundario (el mismo con el que se abrio). Si el log no esta abierto, no hacen nada
namespace Sysinternals::OtherLogs {
    // Abrir y cerrar
    bool open_log(const char* path); // Abre un log secundario y le crea sus perfiles por defecto (false si no se pudo abrir)
    bool close_log(const char* path); // Cierra un log secundario y borra sus perfiles y su buffer (false si no estaba abierto)

    // Configuraciones principales
    void enable_output(const char* path, Sysinternals::enums::Level profile, Sysinternals::enums::Dest destination, bool on = true); // Prende o apaga un destino en un perfil
    void set_format(const char* path, Sysinternals::enums::Level profile, Sysinternals::enums::Dest destination, std::string& format); // Plantilla del nivel de un destino. %time% devuelve el tiempo en texto sin corchetes
    void load_profile_from_file(const char* path, Sysinternals::enums::Level profile, const char* cfgpath); // Carga un perfil desde un archivo en la MicroSD
    void save_current_profile(const char* path, Sysinternals::enums::Level profile, const char* cfgpath); // Guarda un perfil a un archivo
    void set_control_rumble(const char* path, Sysinternals::enums::Level profile, const char* rumble); // Define el patron de vibracion de un perfil
    void set_string_pointer(const char* path, Sysinternals::enums::Level profile, std::string* string); // Define el puntero de un perfil

    // Funciones de logs
    void log_info(const char* path, const char* code, const char* msg, ...); // Loguea un mensaje como info
    void log_warn(const char* path, const char* code, const char* msg, ...); // Loguea un mensaje como advertencia
    void log_error(const char* path, const char* code, const char* msg, ...); // Loguea un mensaje como error
    void log_critical(const char* path, const char* code, const char* msg, ...); // Loguea un mensaje como error critico

    // Funciones para obtener del log (el filtro de tiempo es el mismo de MainLog)
    std::vector<std::string> fetch_all_log(const char* path, Sysinternals::enums::Source source = Sysinternals::enums::Source::BUFFER); // Obtiene todo el log
    std::vector<std::string> fetch_log_by_lines(const char* path, size_t n, Sysinternals::enums::Source source = Sysinternals::enums::Source::BUFFER); // Obtiene las ultimas X lineas del log
    std::vector<std::string> fetch_log_by_timestamp(const char* path, const std::string& timefilter, size_t maxLines = 0, Sysinternals::enums::Source source = Sysinternals::enums::Source::BUFFER); // Obtiene las lineas que apliquen al filtro de tiempo. Si maxLines = 0, no hay limite
    std::vector<std::string> fetch_log_by_level(const char* path, Sysinternals::enums::Level level, size_t maxLines = 0, Sysinternals::enums::Source source = Sysinternals::enums::Source::BUFFER); // Obtiene las lineas de la categoría indicada
    std::vector<std::string> fetch_log_by_expression(const char* path, const std::string& expression, size_t maxLines = 0, Sysinternals::enums::Source source = Sysinternals::enums::Source::BUFFER); // Obtiene las lineas que coinciden con el Match Expression (ver docs en TextUtils)

    // Funciones de configuracion del log
    void enable_log_buffer(const char* path, bool on = true); // Activa o desactiva llevar un buffer del log
    void set_log_buffer_max_size(const char* path, int maxLines); // Settea la maxima cantidad de lineas que un buffer puede llevar
    int get_log_buffer_max_size(const char* path); // Devuelve la maxima cantidad de lineas que un buffer puede llevar
    void refresh_log_buffer(const char* path); // Relee el buffer desde el flush de la MicroSD
    void clear_log_buffer(const char* path); // Vacia el buffer
}
