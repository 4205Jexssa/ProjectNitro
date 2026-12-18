///////////////////////////////////////////////////////////////////
//   _   _ _ _                                //         __      //
//  | \ | (_) |_ _ __ ___   __ _  ___ _ __    //        / /_     //
//  |  \| | | __| '__/ _ \ / _` |/ _ \ '_  \  //       / __ \    //
//  | |\  | | |_| | | (_) | (_| |  __/ | | |  //    _ / / / /    //
//  |_| \_|_|\__|_|  \___/ \__, |\___|_| |_|  //   (_)_/ /_/     //
//                         |___/              //                 //
///////////////////////////////////////////////////////////////////
// Header de:      sysinternals/io.cpp                           //
// Funcion:        Utilidades basicas de la librería             //
// Declaraciones:  definiciones y funciones                      //
///////////////////////////////////////////////////////////////////

#pragma once
#include "main.h"
#include "nitrogen/utildef/extconfig.hpp"
#include "nitrogen/extconfig/runid.h"
#include <mutex>
#include "nitrogen/extconfig/text.h"
#include <vector>
#include <algorithm> // std::find y std::copy
#include <cstdio>
#include <string>
#include <unordered_map>
#include <vector>

namespace Sysinternals::enums {
    // Enumerados publicos
    enum Level { // Nivel del log
        INFO,
        WARN,
        ERROR,
        CRITIC,
    };

    enum Dest { // Destino
        SDLOG, // Log con un archivo a la MicroSD
        STRING, // Log hacia un texto std::string
        CONTROLLER, // Log hacia la pantalla del control
        RUMBLE, // Refuerza el log con una vibracion
        SERIAL
    };

    enum Source { // Si se lee el log desde un vector std::string o desde la MicroSD
        BUFFER,
        SDFILE
    };
}

namespace Sysinternals::detail {
    // La estructura del perfil de Log
    struct LogProfile { // El perfil que decide como guardamos todo
        std::string buffer = "[%time%] %level% | %code%: %message%";
        std::string usd = "%level% | %code%: %message%";
        std::string string = "%code%: %message%";
        std::string controller = "(%level.1%) %code%";
        std::string rumble = ".";
        std::string serial = "%level% | %code%: %message%";

        bool bufferEnabled = false;
        bool usdEnabled = false;
        bool stringEnabled = false;
        bool controllerEnabled = false;
        bool rumbleEnabled = false;
        bool serialEnabled = false;

        std::string* stringPath = nullptr;
        bool ctrlMasterEnabled = false;
        bool ctrlPartnerEnabled = false;
    };

    // La estructura del buffer del log
    struct BufferLog {
        std::vector<std::string> buffer;
        size_t maxSize;
    };

    // Controles, manejados por los logs
    inline pros::Controller sysinternalsIOControllerMaster(pros::E_CONTROLLER_MASTER);
    inline pros::Controller sysinternalsIOControllerPartner(pros::E_CONTROLLER_PARTNER);

    // Recursos (inline: si no, cada .cpp que incluye el header crea su propia copia)
    inline FILE* mainLog = nullptr; // Log principal (nullptr = no abierto)
    inline std::unordered_map<std::string, FILE*> files; // Logs secundarios, por ruta
    inline pros::Mutex mtx; // Para evitar que se escriba a la vez

    // Inicializadores
    bool initMain(); // Abre el log principal
    bool initFile(const char* path); // Abre el archivo (si ya estaba abierto no hace nada)

    // Appender de Main
    void appendMain(std::string text); // Agrega en el main (lanzador)

    // Appender y closer de un secundario
    void appendFile(const char* path, std::string text); // Agrega en el secundario que vos quieras (lanzador)
    bool closeFile(const char* path); // Cierra el archivo

    // Formatter y linebuilder
    std::string timestamp(); // Da el timestamp en texto: [mm:ss.ms]
    std::string buildLine(std::string in); // Formatea el timestamp, el texto, y el \n

    // Appendeador real
    bool appender(FILE* file, std::string text); // El escritor real (es llamado por una task)

    // Auxiliares: Manejo de buferes temporales
    inline std::unordered_map<std::string, BufferLog> buffers; // El dict que almacena los bufferes
    void initBuffer(std::string path); // Inicia un buffer
    void closeBuffer(std::string path); // Cierra un buffer
    void appendBuffer(std::string path, std::string line); // Agrega a un buffer la linea
    void reloadBuffer(std::string path); // Recarga un buffer desde la MicroSD
    void setMaxBuffer(std::string path, size_t max); // Settea el maximo de lineas de un buffer
    size_t getMaxBuffer(std::string path); // Devuelve el maximo de lineas de un buffer
    void clearBuffer(std::string path); // Vacía un buffer

    // Auxiliares: Expresiones
    std::string expandOutputFormat(std::string& fmt, Sysinternals::enums::Level lvl, const char* code, std::string& msg); // Expande el formato output
    std::vector<std::string> pickTimeExpression(std::vector<std::string>& buf, std::string& expr, size_t& max); // Devuelve lineas por TimeExpression
    std::vector<std::string> pickLevel(std::vector<std::string>& buf, Sysinternals::enums::Level lvl, size_t& max); // Devuelve lineas por Level
    std::vector<std::string> pickTextExpression(std::vector<std::string>& buf, std::string& expr, size_t& max); // Devuelve lineas por TextExpression

    // El log incoming
    // Por que creamos una clase? Porque yo quiero poder hacer algo tipo log_warn(...).rumble(...) o asi para poder modificar las propiedades
    // Entonces para eso, usamos una clase, que retiene el log, permite modificarse, y se ejecuta cuando sale de su scope (que se destruye, en ~Log())
    // Y por eso me compliqué haciendo una clase
    class Log {
        private:
            LogProfile _profile;
            Sysinternals::enums::Level _level;
            std::string _code;
            std::string _message;
            bool _main = true; // Por defecto va al log principal (sin el = true queda basura, y flush() elegiria main o secundario al azar)
            std::string _filepath;
        public:
            // Los constructores de una clase son las cosas mas esteticamente desagradables
            // Que apariencia tan fea
            Log(
                LogProfile& profile,
                Sysinternals::enums::Level& level,
                std::string& code,
                std::string& message
            ):
                _profile(profile),
                _level(level),
                _code(code),
                _message(message) {}

            // Y este es para los logs secundarios: igual, pero con la ruta completa del archivo (y _main en false)
            Log(
                LogProfile& profile,
                Sysinternals::enums::Level& level,
                std::string& code,
                std::string& message,
                const std::string& filepath
            ):
                _profile(profile),
                _level(level),
                _code(code),
                _message(message),
                _main(false),
                _filepath(filepath) {}

            // Y acá vienen protecciones que me dijo ChatGPT que pusiera
            // Esto evita que se duplique y se ejecute dos veces
            Log(const Log&) = delete;
            Log& operator=(const Log&) = delete;
            // Y esto hace que se permita mover
            // Aunque nunca lo haria porque solo lo uso yo wtf
            Log(Log&& other) noexcept
                : _code(std::move(other._code)),
                _message(std::move(other._message)),
                _level(std::move(other._level)),
                _profile(other._profile) {
            }

            // Y ahora si, los modificadores al perfil
            void buffer_format(std::string& format){_profile.buffer=format;}
            void sdlog_format(std::string& format){_profile.usd=format;}
            void string_format(std::string& format){_profile.string=format;}
            void controller_format(std::string& format){_profile.controller=format;}
            void serial_format(std::string& format){_profile.serial=format;}
            void rumble(std::string& pattern){_profile.rumble=pattern;}

            void buffer_enable(){_profile.bufferEnabled=true;}
            void buffer_disable(){_profile.bufferEnabled=false;}
            void sdlog_enable(){_profile.usdEnabled=true;}
            void sdlog_disable(){_profile.usdEnabled=false;}
            void string_enable(){_profile.stringEnabled=true;}
            void string_disable(){_profile.stringEnabled=false;}
            void controller_enable(){_profile.controllerEnabled=true;}
            void controller_disable(){_profile.controllerEnabled=false;}
            void serial_enable(){_profile.serialEnabled=true;}
            void serial_disable(){_profile.serialEnabled=false;}
            void rumble_enable(){_profile.rumbleEnabled=true;}
            void rumble_disable(){_profile.rumbleEnabled=false;}

            void string_to(std::string* stringPtr){_profile.stringPath=stringPtr;}
            void ctrlmaster_enable(){_profile.ctrlMasterEnabled=true;}
            void ctrlmaster_disable(){_profile.ctrlMasterEnabled=false;}
            void ctrlpartner_enable(){_profile.ctrlPartnerEnabled=true;}
            void ctrlpartner_disable(){_profile.ctrlPartnerEnabled=false;}

            // Ahora, el ejecutor
            // La parte seria del logger jakajkdsjk

            // Los casos de ejecucion main/secoundary
            void mainexec(){
                // Si le da la SD
                if (_profile.usdEnabled)
                {appendMain(expandOutputFormat(_profile.usd, _level, _code.c_str(), _message));}
                // Si le da el string
                if (_profile.stringEnabled)
                {if (_profile.stringPath) *_profile.stringPath = expandOutputFormat(_profile.string, _level, _code.c_str(), _message);} // Sin el if, un stringPath nulo cuelga el robot
                // Si le da al control master
                if (_profile.controllerEnabled && _profile.ctrlMasterEnabled)
                {sysinternalsIOControllerMaster.set_text(0, 0, expandOutputFormat(_profile.controller, _level, _code.c_str(), _message));}
                // Si le da al control partner
                if (_profile.controllerEnabled && _profile.ctrlPartnerEnabled)
                {sysinternalsIOControllerPartner.set_text(0, 0, expandOutputFormat(_profile.controller, _level, _code.c_str(), _message));}
                // Si le da rumble master
                if (_profile.rumbleEnabled && _profile.ctrlMasterEnabled)
                {sysinternalsIOControllerMaster.rumble(_profile.rumble.c_str());}
                // Si le da al control partner
                if (_profile.rumbleEnabled && _profile.ctrlPartnerEnabled)
                {sysinternalsIOControllerPartner.rumble(_profile.rumble.c_str());}
                // Si le da al serial
                if (_profile.serialEnabled)
                {printf("%s\n", expandOutputFormat(_profile.serial, _level, _code.c_str(), _message).c_str());} // \n: sin eso las lineas salen pegadas
                // Si le da al buffer (la clave es la ruta del log principal, igual que reloadBuffer lo lee de la SD)
                if (_profile.bufferEnabled)
                {appendBuffer(resolvePath("logs/log_" + std::to_string(ExtConfig::RunId::get()) + ".log"), expandOutputFormat(_profile.buffer, _level, _code.c_str(), _message));}
            }
            void secexec(){
                // Si le da la SD (al archivo secundario, no al main)
                if (_profile.usdEnabled)
                {appendFile(_filepath.c_str(), expandOutputFormat(_profile.usd, _level, _code.c_str(), _message));}
                // Si le da el string
                if (_profile.stringEnabled)
                {if (_profile.stringPath) *_profile.stringPath = expandOutputFormat(_profile.string, _level, _code.c_str(), _message);} // Sin el if, un stringPath nulo cuelga el robot
                // Si le da al control master
                if (_profile.controllerEnabled && _profile.ctrlMasterEnabled)
                {sysinternalsIOControllerMaster.set_text(0, 0, expandOutputFormat(_profile.controller, _level, _code.c_str(), _message));}
                // Si le da al control partner
                if (_profile.controllerEnabled && _profile.ctrlPartnerEnabled)
                {sysinternalsIOControllerPartner.set_text(0, 0, expandOutputFormat(_profile.controller, _level, _code.c_str(), _message));}
                // Si le da rumble master
                if (_profile.rumbleEnabled && _profile.ctrlMasterEnabled)
                {sysinternalsIOControllerMaster.rumble(_profile.rumble.c_str());}
                // Si le da al control partner
                if (_profile.rumbleEnabled && _profile.ctrlPartnerEnabled)
                {sysinternalsIOControllerPartner.rumble(_profile.rumble.c_str());}
                // Si le da al serial
                if (_profile.serialEnabled)
                {printf("%s\n", expandOutputFormat(_profile.serial, _level, _code.c_str(), _message).c_str());} // \n: sin eso las lineas salen pegadas
                // Si le da al buffer (la clave es el nombre real del archivo secundario, ruta + "_" + runid como lo abre initFile, para que reloadBuffer lo pueda leer de la SD)
                if (_profile.bufferEnabled)
                {appendBuffer(resolvePath(_filepath + "_" + std::to_string(ExtConfig::RunId::get())), expandOutputFormat(_profile.buffer, _level, _code.c_str(), _message));}
            }

            // El que hace el flush al executor
            void flush(){
                if (_main) mainexec(); else secexec();
            }

            ~Log(){
                flush();
            }
    };
}
