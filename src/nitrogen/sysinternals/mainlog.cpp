// Me gustan los aviones, me gustas tu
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
//        para el log principal         //     mainlog.cpp       //
//            de la libreria            //                       //
///////////////////////////////////////////////////////////////////
// Internal Nitrogen File: Sysinternals Logging Module          //
// Learn about nitrogen at:                                     //
//                   https://github.com/TEAM4205/ProjectNitro   //
///////////////////////////////////////////////////////////////////

#include "nitrogen/sysinternals/mainlog.h"
#define ___Sysinternals___INCLUDE_DETAILS___ 
#include "nitrogen/utildef/sysinternals_details.hpp"

// Metodos y variables privadas


// Los perfiles con los valores por defecto
Sysinternals::detail::LogProfile infoProfile = Sysinternals::detail::LogProfile{
    .usdEnabled = true,
    .stringEnabled = true
};

Sysinternals::detail::LogProfile warnProfile = Sysinternals::detail::LogProfile{
    .usdEnabled = true,
    .stringEnabled = true,
    .serialEnabled = true
};

Sysinternals::detail::LogProfile errorProfile = Sysinternals::detail::LogProfile{
    .rumble = "..",
    .usdEnabled = true,
    .stringEnabled = true,
    .controllerEnabled = true,
    .rumbleEnabled = true,
    .serialEnabled = true,
    .ctrlMasterEnabled = true,
    .ctrlPartnerEnabled = true
};

Sysinternals::detail::LogProfile criticProfile = Sysinternals::detail::LogProfile{
    .rumble = "---",
    .bufferEnabled = true,
    .usdEnabled = true,
    .stringEnabled = true,
    .controllerEnabled = true,
    .rumbleEnabled = true,
    .serialEnabled = true,
    .ctrlMasterEnabled = true,
    .ctrlPartnerEnabled = true
};

// Y algunos helpers:
// Este ayuda a seleccionar el perfil que vamos a tratar
Sysinternals::detail::LogProfile* getProfile(Sysinternals::enums::Level profile){
    Sysinternals::detail::LogProfile* prof;
    // Bienvenido a una anidacion espantosa de switches
    switch (profile) {
        case Sysinternals::enums::Level::INFO:
            // No, ya no, lo cambié, voy a usar punteros.
            prof = &infoProfile;
            break;
        case Sysinternals::enums::Level::WARN:
            prof = &warnProfile;
            break;
        case Sysinternals::enums::Level::ERROR:
            prof = &errorProfile;
            break;
        case Sysinternals::enums::Level::CRITIC:
            prof = &criticProfile;
            break;
    }
    return prof;
}




// Este carga un perfil desde un .cfg
Sysinternals::detail::LogProfile buildFromCfg(const char* path, Sysinternals::detail::LogProfile dft){
    Sysinternals::detail::LogProfile prf = dft;
    std::string wst;
    bool wbl;
    auto cfg = ExtConfig::Configs::load(path);

    setFormatConfig("format.buffer", buffer)
    setFormatConfig("format.sdlog", usd)
    setFormatConfig("format.string", string)
    setFormatConfig("format.controller", controller)
    setFormatConfig("controller.rumble_pattern", rumble)
    setFormatConfig("format.serial", serial)
    
    setEnableConfig("enable.buffer", bufferEnabled)
    setEnableConfig("enable.sdlog", usdEnabled)
    setEnableConfig("enable.string", stringEnabled)
    setEnableConfig("enable.controller", controllerEnabled)
    setEnableConfig("enable.rumble", rumbleEnabled)
    setEnableConfig("enable.serial", serialEnabled)

    setEnableConfig("controller.master", ctrlMasterEnabled)
    setEnableConfig("controller.partner", ctrlPartnerEnabled)

    return prf;
}

void buildForCfg(Sysinternals::detail::LogProfile dft, const char* path){
    ExtConfig::Configs::Map prf;
    prf["format.buffer"] = dft.buffer;
    prf["format.sdlog"] = dft.usd;
    prf["format.string"] = dft.string;
    prf["format.controller"] = dft.controller;
    prf["controller.rumble_pattern"] = dft.rumble;
    prf["format.serial"] = dft.serial;

    prf["enable.buffer"] = std::to_string(dft.bufferEnabled);
    prf["enable.sdlog"] = std::to_string(dft.usdEnabled);
    prf["enable.string"] = std::to_string(dft.stringEnabled);
    prf["enable.controller"] = std::to_string(dft.controllerEnabled);
    prf["enable.rumble"] = std::to_string(dft.rumbleEnabled);
    prf["enable.serial"] = std::to_string(dft.serialEnabled);

    prf["controller.master"] = std::to_string(dft.ctrlMasterEnabled);
    prf["controller.partner"] = std::to_string(dft.ctrlPartnerEnabled);
    
    ExtConfig::Configs::save(path, prf);
}

// Metodos publicos

// Configuraciones principales
void Sysinternals::MainLog::enable_output(Sysinternals::enums::Level profile, Sysinternals::enums::Dest destination, bool on){ // Prende o apaga un destino en un perfil
    Sysinternals::detail::LogProfile* prof = getProfile(profile);
    // Ahora vamos con destination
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

void Sysinternals::MainLog::set_format(Sysinternals::enums::Level profile, Sysinternals::enums::Dest destination, std::string& format){ // Plantilla del nivel de un destino. %time% devuelve el tiempo en texto sin corchetes
    Sysinternals::detail::LogProfile* prof = getProfile(profile);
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

void Sysinternals::MainLog::load_profile_from_file(Sysinternals::enums::Level profile, const char* path){ // Carga un perfil desde un archivo en la MicroSD
    Sysinternals::detail::LogProfile* prof = getProfile(profile);
    *prof = ::buildFromCfg(path, *prof);
}

void Sysinternals::MainLog::save_current_profile(Sysinternals::enums::Level profile, const char* path){ // Guarda un perfil a un archivo
    Sysinternals::detail::LogProfile* prof = getProfile(profile);
    buildForCfg(*prof, path);
}

void Sysinternals::MainLog::set_control_rumble(Sysinternals::enums::Level profile, const char* rumble){ // Define el patron de vibracion de un 
    Sysinternals::detail::LogProfile* prof = getProfile(profile);
    prof->rumble = rumble;
}

void Sysinternals::MainLog::set_string_pointer(Sysinternals::enums::Level profile, std::string* string){ // Define el puntero de un perfil
    Sysinternals::detail::LogProfile* prof = getProfile(profile);
    prof->stringPath=string;
}

// Funciones de logs
void Sysinternals::MainLog::log_info(const char* code, const char* msg, ...){ // Loguea un mensaje como info
    // Los ... no se pueden pasar directo a otra funcion: primero se juntan en un va_list, y se le pasa eso
    va_list args;
    va_start(args, msg); // Los ... empiezan despues de msg (el ultimo parametro con nombre)
    std::string message = ::Text::vfmtchars_to_string(msg, args); // ("Bateria %d%%", 18) -> "Bateria 18%". '::' porque dentro de Sysinternals podria haber otro Text
    va_end(args); // Siempre, apenas se dejan de usar (si no, en algunas arquitecturas queda memoria colgada)

    // El constructor de Log pide referencias NO const: no acepta valores sueltos (INFO, code), necesita variables con nombre
    Sysinternals::enums::Level level = Sysinternals::enums::Level::INFO;
    std::string c = code ? code : ""; // std::string(nullptr) cuelga el robot
    Sysinternals::detail::Log log(infoProfile, level, c, message); // El perfil se COPIA adentro: si este log se modifica, infoProfile no cambia
    // Y ya: no hay que llamar nada mas. Al terminar la funcion 'log' se destruye, y ~Log() hace el flush (mainexec)
}

void Sysinternals::MainLog::log_warn(const char* code, const char* msg, ...){ // Loguea un mensaje como advertencia
    va_list args;
    va_start(args, msg);
    std::string message = ::Text::vfmtchars_to_string(msg, args);
    va_end(args);

    Sysinternals::enums::Level level = Sysinternals::enums::Level::WARN;
    std::string c = code ? code : "";
    Sysinternals::detail::Log log(warnProfile, level, c, message);
}

void Sysinternals::MainLog::log_error(const char* code, const char* msg, ...){ // Loguea un mensaje como error
    va_list args;
    va_start(args, msg);
    std::string message = ::Text::vfmtchars_to_string(msg, args);
    va_end(args);

    Sysinternals::enums::Level level = Sysinternals::enums::Level::ERROR;
    std::string c = code ? code : "";
    Sysinternals::detail::Log log(errorProfile, level, c, message);
}

void Sysinternals::MainLog::log_critical(const char* code, const char* msg, ...){ // Loguea un mensaje como error critico
    va_list args;
    va_start(args, msg);
    std::string message = ::Text::vfmtchars_to_string(msg, args);
    va_end(args);

    Sysinternals::enums::Level level = Sysinternals::enums::Level::CRITIC;
    std::string c = code ? code : "";
    Sysinternals::detail::Log log(criticProfile, level, c, message);
}

// Funciones para obtener del log
std::vector<std::string> Sysinternals::MainLog::fetch_all_log(Sysinternals::enums::Source source){ // Obtiene todo el log
    auto path = resolvePath("logs/log_" + std::to_string(ExtConfig::RunId::get()) + ".log");
    if (source == Sysinternals::enums::Source::BUFFER){
        auto it = Sysinternals::detail::buffers.find(path);
        if(it==Sysinternals::detail::buffers.end()) return {};
        return Sysinternals::detail::buffers[path].buffer;
    } else {
        return ExtConfig::Text::read_lines(path.c_str(), 0, true);
    }
}

std::vector<std::string> Sysinternals::MainLog::fetch_log_by_lines(size_t n, Sysinternals::enums::Source source){ // Obtiene las ultimas X lineas del log
    auto path = resolvePath("logs/log_" + std::to_string(ExtConfig::RunId::get()) + ".log");
    if (source == Sysinternals::enums::Source::BUFFER){
        auto it = Sysinternals::detail::buffers.find(path);
        if (it == Sysinternals::detail::buffers.end()) return {};
        const std::vector<std::string>& buf = it->second.buffer; // it->second: ya se encontro, no hace falta buscar otra vez con []
        if (n == 0 || n >= buf.size()) return buf; // 0 = todas (igual que read_lines), o si piden mas de las que hay
        return std::vector<std::string>(buf.end() - n, buf.end()); // Copia solo las ultimas n
    } else {
        return ExtConfig::Text::read_lines(path.c_str(), n, true); // from_end: lee solo el final del archivo, no entero
    }
}

std::vector<std::string> Sysinternals::MainLog::fetch_log_by_timestamp(const std::string& timefilter, size_t maxLines, Sysinternals::enums::Source source){ // Obtiene las lineas que apliquen al filtro de tiempo. Si maxLines = 0, no hay limite
    auto path = resolvePath("logs/log_" + std::to_string(ExtConfig::RunId::get()) + ".log");
    std::vector<std::string> sd; // Solo se llena si se lee de la SD
    std::vector<std::string>* buf = &sd; // Puntero: con el buffer se filtra directo sobre el, sin copiarlo entero
    if (source == Sysinternals::enums::Source::BUFFER){
        auto it = Sysinternals::detail::buffers.find(path);
        if (it == Sysinternals::detail::buffers.end()) return {};
        buf = &it->second.buffer;
    } else {
        sd = ExtConfig::Text::read_lines(path.c_str()); // Hay que ver todas las lineas para filtrar (tope de 64 KB)
    }
    std::string expr = timefilter; // pick* pide una referencia NO const, y timefilter es const
    return Sysinternals::detail::pickTimeExpression(*buf, expr, maxLines);
}

std::vector<std::string> Sysinternals::MainLog::fetch_log_by_level(Sysinternals::enums::Level level, size_t maxLines, Sysinternals::enums::Source source){ // Obtiene las lineas de la categoría indicada.
    auto path = resolvePath("logs/log_" + std::to_string(ExtConfig::RunId::get()) + ".log");
    std::vector<std::string> sd;
    std::vector<std::string>* buf = &sd;
    if (source == Sysinternals::enums::Source::BUFFER){
        auto it = Sysinternals::detail::buffers.find(path);
        if (it == Sysinternals::detail::buffers.end()) return {};
        buf = &it->second.buffer;
    } else {
        sd = ExtConfig::Text::read_lines(path.c_str());
    }
    return Sysinternals::detail::pickLevel(*buf, level, maxLines);
}

std::vector<std::string> Sysinternals::MainLog::fetch_log_by_expression(const std::string& expression, size_t maxLines, Sysinternals::enums::Source source){ // Obtiene las lineas que coinciden con el Match Expression (ver docs en TextUtils)
    auto path = resolvePath("logs/log_" + std::to_string(ExtConfig::RunId::get()) + ".log");
    std::vector<std::string> sd;
    std::vector<std::string>* buf = &sd;
    if (source == Sysinternals::enums::Source::BUFFER){
        auto it = Sysinternals::detail::buffers.find(path);
        if (it == Sysinternals::detail::buffers.end()) return {};
        buf = &it->second.buffer;
    } else {
        sd = ExtConfig::Text::read_lines(path.c_str());
    }
    std::string expr = expression;
    return Sysinternals::detail::pickTextExpression(*buf, expr, maxLines);
}
// Formato de filtro de tiempo: 
//      "00:00.00": obtiene los logs que hagan el match exacto
//      "00:__.00": la parte reemplazada por "__" es ignorada 
//                  (osea obtendria solamente los logs del minuto 0 y milesima 0, de cada segundo)
//      "00.00": Si no se indica (como la hora en este caso, o puede ser en la milesima), es igual que el __
//      "00:00:00+01:00.00": Obtiene un rango (este rango tambien puede usar los formatos de arriba combinados)

// Funciones de configuracion del log
// Maxym acuerdate de usar resolvePath pls
void Sysinternals::MainLog::enable_log_buffer(bool on){ // Activa o desactiva llevar un buffer del log
    if (on)
    Sysinternals::detail::initBuffer(resolvePath("logs/log_" + std::to_string(ExtConfig::RunId::get()) + ".log"));
    else
    Sysinternals::detail::closeBuffer(resolvePath("logs/log_" + std::to_string(ExtConfig::RunId::get()) + ".log"));
}
void Sysinternals::MainLog::set_log_buffer_max_size(int maxLines){ // Settea la maxima cantidad de lineas que un buffer puede llevar
    Sysinternals::detail::setMaxBuffer(resolvePath("logs/log_" + std::to_string(ExtConfig::RunId::get()) + ".log"), maxLines);
}
int Sysinternals::MainLog::get_log_buffer_max_size(){ // Devuelve la maxima cantidad de lineas que un buffer puede llevar
    return Sysinternals::detail::getMaxBuffer(resolvePath("logs/log_" + std::to_string(ExtConfig::RunId::get()) + ".log"));
}
void Sysinternals::MainLog::refresh_log_buffer(){ // Relee el buffer desde el flush de la MicroSD. Si lines no es cero, solo lee las ultimas X lineas
    Sysinternals::detail::reloadBuffer(resolvePath("logs/log_" + std::to_string(ExtConfig::RunId::get()) + ".log"));
}
void Sysinternals::MainLog::clear_log_buffer(){ // Vacia el buffer
    Sysinternals::detail::clearBuffer(resolvePath("logs/log_" + std::to_string(ExtConfig::RunId::get()) + ".log"));
}