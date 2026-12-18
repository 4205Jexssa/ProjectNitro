// Le dedico un PID a Sofi? jsjsjs
///////////////////////////////////////////////////////////////////
//   _   _ _ _                                //         _____   //
//  | \ | (_) |_ _ __ ___   __ _  ___ _ __    //   _   _|__  /   //
//  |  \| | | __| '__/ _ \ / _` |/ _ \ '_  \  //  | | / //_ <    //
//  | |\  | | |_| | | (_) | (_| |  __/ | | |  //  | |/ /__/ /    //
//  |_| \_|_|\__|_|  \___/ \__, |\___|_| |_|  //  |___/____/     //
//                         |___/              //                 //
///////////////////////////////////////////////////////////////////
//                 Infinity 4205A, Jexssa 4205J                  //
//                          Polirobots                           //
//                  Arquitectura #3 - Override                   //
//                            gmaxd                              //
///////////////////////////////////////////////////////////////////
//        Script del Sysinternals       // sysinternals/         //
//       para los logs secundarios      //     otherlogs.cpp     //
//            de la libreria            //                       //
///////////////////////////////////////////////////////////////////
// Internal Nitrogen File: Sysinternals Logging Module          //
// Learn about nitrogen at:                                     //
//                   https://github.com/TEAM4205/ProjectNitro   //
///////////////////////////////////////////////////////////////////

#include "nitrogen/sysinternals/otherlogs.h"
#include "nitrogen/elementals/textutils.h"
#include "nitrogen/extconfig/text.h"
#include "nitrogen/extconfig/runid.h"
#include <array>
#include <cstdarg>
#include <unordered_map>

// Viven en mainlog.cpp: cargan y guardan un perfil en un .cfg
Sysinternals::detail::LogProfile buildFromCfg(const char* path, Sysinternals::detail::LogProfile dft);
void buildForCfg(Sysinternals::detail::LogProfile dft, const char* path);

// Metodos y variables privadas

// Los perfiles de cada log (uno por nivel, en el orden del enum Level), por su ruta completa
using Profiles = std::array<Sysinternals::detail::LogProfile, 4>;
static std::unordered_map<std::string, Profiles> profiles;

static Profiles defaultProfiles(){ // Los mismos valores por defecto que MainLog
    using P = Sysinternals::detail::LogProfile;
    return Profiles{
        P{ .usdEnabled = true, .stringEnabled = true },
        P{ .usdEnabled = true, .stringEnabled = true, .serialEnabled = true },
        P{ .rumble = "..", .usdEnabled = true, .stringEnabled = true, .controllerEnabled = true, .rumbleEnabled = true,
           .serialEnabled = true, .ctrlMasterEnabled = true, .ctrlPartnerEnabled = true },
        P{ .rumble = "---", .bufferEnabled = true, .usdEnabled = true, .stringEnabled = true, .controllerEnabled = true,
           .rumbleEnabled = true, .serialEnabled = true, .ctrlMasterEnabled = true, .ctrlPartnerEnabled = true }
    };
}

static std::string bufkey(const char* path){ // La clave del buffer, que es el nombre real del archivo (initFile le suma el runid)
    return resolvePath(path) + "_" + std::to_string(ExtConfig::RunId::get());
}

static Sysinternals::detail::LogProfile* getLogProfile(const char* path, Sysinternals::enums::Level level){ // nullptr si el log no esta abierto
    auto it = profiles.find(resolvePath(path));
    int i = static_cast<int>(level);
    if (it == profiles.end() || i < 0 || i > 3) return nullptr;
    return &it->second[i];
}

static void emit(const char* path, Sysinternals::enums::Level level, const char* code, const char* msg, va_list args){
    auto* prof = getLogProfile(path, level);
    if (!prof) return;
    std::string message = ::Text::vfmtchars_to_string(msg, args);
    std::string c = code ? code : "";
    Sysinternals::detail::Log log(*prof, level, c, message, resolvePath(path)); // Se ejecuta al destruirse, como en MainLog
}

static std::vector<std::string>* sourceLines(const char* path, Sysinternals::enums::Source source, std::vector<std::string>& sd){ // De donde se filtra (nullptr si no hay buffer)
    if (source == Sysinternals::enums::Source::BUFFER){
        auto it = Sysinternals::detail::buffers.find(bufkey(path));
        return it == Sysinternals::detail::buffers.end() ? nullptr : &it->second.buffer;
    }
    sd = ExtConfig::Text::read_lines(bufkey(path).c_str());
    return &sd;
}

// Metodos publicos

// Abrir y cerrar
bool Sysinternals::OtherLogs::open_log(const char* path){ // Abre un log secundario y le crea sus perfiles por defecto
    std::string full = resolvePath(path); // initFile y appendFile tienen que ver siempre la misma ruta
    if (!Sysinternals::detail::initFile(full.c_str())) return false;
    if (!profiles.count(full)) profiles[full] = defaultProfiles(); // Si ya estaba abierto no se pisan los cambios
    return true;
}

bool Sysinternals::OtherLogs::close_log(const char* path){ // Cierra un log secundario y borra sus perfiles y su buffer
    std::string full = resolvePath(path);
    Sysinternals::detail::closeBuffer(bufkey(path));
    profiles.erase(full);
    return Sysinternals::detail::closeFile(full.c_str());
}

// Configuraciones principales
void Sysinternals::OtherLogs::enable_output(const char* path, Sysinternals::enums::Level profile, Sysinternals::enums::Dest destination, bool on){ // Prende o apaga un destino en un perfil
    Sysinternals::detail::LogProfile* prof = getLogProfile(path, profile);
    if (!prof) return;
    switch (destination) {
        case Sysinternals::enums::Dest::SDLOG:
            prof->usdEnabled = on;
            break;
        case Sysinternals::enums::Dest::CONTROLLER:
            prof->controllerEnabled = on;
            break;
        case Sysinternals::enums::Dest::RUMBLE:
            prof->rumbleEnabled = on;
            break;
        case Sysinternals::enums::Dest::SERIAL:
            prof->serialEnabled = on;
            break;
        case Sysinternals::enums::Dest::STRING:
            prof->stringEnabled = on;
            break;
    }
}

void Sysinternals::OtherLogs::set_format(const char* path, Sysinternals::enums::Level profile, Sysinternals::enums::Dest destination, std::string& format){ // Plantilla del nivel de un destino. %time% devuelve el tiempo en texto sin corchetes
    Sysinternals::detail::LogProfile* prof = getLogProfile(path, profile);
    if (!prof) return;
    switch (destination) {
        case Sysinternals::enums::Dest::SDLOG:
            prof->usd = format;
            break;
        case Sysinternals::enums::Dest::CONTROLLER:
            prof->controller = format;
            break;
        case Sysinternals::enums::Dest::RUMBLE:
            prof->rumble = format;
            break;
        case Sysinternals::enums::Dest::SERIAL:
            prof->serial = format;
            break;
        case Sysinternals::enums::Dest::STRING:
            prof->string = format;
            break;
    }
}

void Sysinternals::OtherLogs::load_profile_from_file(const char* path, Sysinternals::enums::Level profile, const char* cfgpath){ // Carga un perfil desde un archivo en la MicroSD
    Sysinternals::detail::LogProfile* prof = getLogProfile(path, profile);
    if (prof) *prof = ::buildFromCfg(cfgpath, *prof);
}

void Sysinternals::OtherLogs::save_current_profile(const char* path, Sysinternals::enums::Level profile, const char* cfgpath){ // Guarda un perfil a un archivo
    Sysinternals::detail::LogProfile* prof = getLogProfile(path, profile);
    if (prof) ::buildForCfg(*prof, cfgpath);
}

void Sysinternals::OtherLogs::set_control_rumble(const char* path, Sysinternals::enums::Level profile, const char* rumble){ // Define el patron de vibracion de un perfil
    Sysinternals::detail::LogProfile* prof = getLogProfile(path, profile);
    if (prof) prof->rumble = rumble;
}

void Sysinternals::OtherLogs::set_string_pointer(const char* path, Sysinternals::enums::Level profile, std::string* string){ // Define el puntero de un perfil
    Sysinternals::detail::LogProfile* prof = getLogProfile(path, profile);
    if (prof) prof->stringPath = string;
}

// Funciones de logs
void Sysinternals::OtherLogs::log_info(const char* path, const char* code, const char* msg, ...){ // Loguea un mensaje como info
    va_list args;
    va_start(args, msg);
    emit(path, Sysinternals::enums::Level::INFO, code, msg, args);
    va_end(args);
}

void Sysinternals::OtherLogs::log_warn(const char* path, const char* code, const char* msg, ...){ // Loguea un mensaje como advertencia
    va_list args;
    va_start(args, msg);
    emit(path, Sysinternals::enums::Level::WARN, code, msg, args);
    va_end(args);
}

void Sysinternals::OtherLogs::log_error(const char* path, const char* code, const char* msg, ...){ // Loguea un mensaje como error
    va_list args;
    va_start(args, msg);
    emit(path, Sysinternals::enums::Level::ERROR, code, msg, args);
    va_end(args);
}

void Sysinternals::OtherLogs::log_critical(const char* path, const char* code, const char* msg, ...){ // Loguea un mensaje como error critico
    va_list args;
    va_start(args, msg);
    emit(path, Sysinternals::enums::Level::CRITIC, code, msg, args);
    va_end(args);
}

// Funciones para obtener del log
std::vector<std::string> Sysinternals::OtherLogs::fetch_all_log(const char* path, Sysinternals::enums::Source source){ // Obtiene todo el log
    std::vector<std::string> sd;
    auto* buf = sourceLines(path, source, sd);
    return buf ? *buf : std::vector<std::string>{};
}

std::vector<std::string> Sysinternals::OtherLogs::fetch_log_by_lines(const char* path, size_t n, Sysinternals::enums::Source source){ // Obtiene las ultimas X lineas del log
    if (source == Sysinternals::enums::Source::SDFILE)
        return ExtConfig::Text::read_lines(bufkey(path).c_str(), n, true); // Lee solo el final del archivo, no entero
    auto it = Sysinternals::detail::buffers.find(bufkey(path));
    if (it == Sysinternals::detail::buffers.end()) return {};
    const std::vector<std::string>& buf = it->second.buffer;
    if (n == 0 || n >= buf.size()) return buf;
    return std::vector<std::string>(buf.end() - n, buf.end());
}

std::vector<std::string> Sysinternals::OtherLogs::fetch_log_by_timestamp(const char* path, const std::string& timefilter, size_t maxLines, Sysinternals::enums::Source source){ // Obtiene las lineas que apliquen al filtro de tiempo. Si maxLines = 0, no hay limite
    std::vector<std::string> sd;
    auto* buf = sourceLines(path, source, sd);
    if (!buf) return {};
    std::string expr = timefilter; // pick* pide una referencia no const
    return Sysinternals::detail::pickTimeExpression(*buf, expr, maxLines);
}

std::vector<std::string> Sysinternals::OtherLogs::fetch_log_by_level(const char* path, Sysinternals::enums::Level level, size_t maxLines, Sysinternals::enums::Source source){ // Obtiene las lineas de la categoría indicada
    std::vector<std::string> sd;
    auto* buf = sourceLines(path, source, sd);
    if (!buf) return {};
    return Sysinternals::detail::pickLevel(*buf, level, maxLines);
}

std::vector<std::string> Sysinternals::OtherLogs::fetch_log_by_expression(const char* path, const std::string& expression, size_t maxLines, Sysinternals::enums::Source source){ // Obtiene las lineas que coinciden con el Match Expression (ver docs en TextUtils)
    std::vector<std::string> sd;
    auto* buf = sourceLines(path, source, sd);
    if (!buf) return {};
    std::string expr = expression;
    return Sysinternals::detail::pickTextExpression(*buf, expr, maxLines);
}

// Funciones de configuracion del log
void Sysinternals::OtherLogs::enable_log_buffer(const char* path, bool on){ // Activa o desactiva llevar un buffer del log
    if (on) Sysinternals::detail::initBuffer(bufkey(path));
    else Sysinternals::detail::closeBuffer(bufkey(path));
}
void Sysinternals::OtherLogs::set_log_buffer_max_size(const char* path, int maxLines){ // Settea la maxima cantidad de lineas que un buffer puede llevar
    Sysinternals::detail::setMaxBuffer(bufkey(path), maxLines);
}
int Sysinternals::OtherLogs::get_log_buffer_max_size(const char* path){ // Devuelve la maxima cantidad de lineas que un buffer puede llevar
    return Sysinternals::detail::getMaxBuffer(bufkey(path));
}
void Sysinternals::OtherLogs::refresh_log_buffer(const char* path){ // Relee el buffer desde el flush de la MicroSD
    Sysinternals::detail::reloadBuffer(bufkey(path));
}
void Sysinternals::OtherLogs::clear_log_buffer(const char* path){ // Vacia el buffer
    Sysinternals::detail::clearBuffer(bufkey(path));
}
