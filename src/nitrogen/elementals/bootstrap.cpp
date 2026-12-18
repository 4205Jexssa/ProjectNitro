// De los scripts mas enredados y dificiles que veran en sus vidas
//////////////////////////////////////////////////////////////////
//   _   _ _ _                                //         _____  //
//  | \ | (_) |_ _ __ ___   __ _  ___ _ __    //   _   _|__  /  //
//  |  \| | | __| '__/ _ \ / _` |/ _ \ '_  \  //  | | / //_ <   //
//  | |\  | | |_| | | (_) | (_| |  __/ | | |  //  | |/ /__/ /   //
//  |_| \_|_|\__|_|  \___/ \__, |\___|_| |_|  //  |___/____/    //
//                         |___/              //                //
//////////////////////////////////////////////////////////////////
//                 Infinity 4205A, Jexssa 4205J                 //
//                          Polirobots                          //
//                  Arquitectura #3 - Override                  //
//                            gmaxd                             //
//////////////////////////////////////////////////////////////////
//                                      //                      //
//           ----------------           //     control.cpp      //
//                                      //                      //
//////////////////////////////////////////////////////////////////
// Internal Nitrogen File: Module initializer script            //
// Learn about nitrogen at:                                     //
//                   https://github.com/TEAM4205/ProjectNitro   //
//////////////////////////////////////////////////////////////////

#include "nitrogen/elementals/bootstrap.hpp"
#include "nitrogen/extconfig/cfg.h"
#include "nitrogen/extconfig/io.h"
#include "nitrogen/extconfig/runid.h"
#include "nitrogen/sysinternals/io.h"
#include "nitrogen/sysinternals/mainlog.h"
#include "nitrogen/sysinternals/otherlogs.h"
#include "pros/misc.h"
#include "main.h"


using NMM = NativeMenuManager;

// Las variables viven aqui (el header solo las declara con extern, si no cada .cpp tendria su copia)
NMM::Dialog Bootstrap::__menuSDDoesntExist = NMM::Dialog{"Missing MicroSD", "Do you want to continue\nWithout the SD resources?\n(30s timeout: <Yes>)", {"Yes", "No"}};
bool Bootstrap::__finished_notifySDDoesntExist = false;



/* 
[ Jexssa Override Notebook ]

    Que es el bootstrap?
El bootstrap es un script que se ejecuta al iniciar el robot, y es el que da la secuencia de inicializacion
y configuracion de los modulos. Es el primer script que se ejecuta, ya que funciona como un "lanzador" (launcher)
de los diferentes subsistemas.

Parte de un nivel base y va escalando las capas, cargando los modulos, y conectandolos, verificando que todos funcionen
correctamente. Si se detecta una incoherencia, en ciertos casos puede abrir un menu de boot option, o abortar la
ejecucion de los modulos de capas superiores, dejandolo en un modo seguro para el funcionamiento elemental del robot.


    Contexto
Nitrogen está dividido en modulos, subsistemas que se encargan de funciones especificas. Cada modulo tiene su propio
script y funcionamiento, y muchos de ellos se adhieren al sistema de hooks, o corren en una tarea de hilo independiente.
Para que todo esto se active, cada modulo tiene que inicializarse con ::initialize(), y para eso, el bootstrap es el
que se encarga de llamar a todos los modulos, en el orden y con las dependencias correctas.

Asimismo, se encarga de otras tareas secundarias (como los .runid y logs) complementarias del momento del booteo.
Esto con el fin de automatizar la inicializacion del robot, y que el usuario no tenga que preocuparse de nada relacionado
con la plantilla, y pueda enfocarse en la logica de su programa.


    Punto de entrada
En initialize, se llama a Nitrogen::initialize() (de Nitrogen.cpp, el script umbrella), que a su vez llama a bootstrap.cpp.
Bootstrap.cpp es el encargado de desplegar toda la secuencia y capas de los modulos.

Esta secuencia corre en el hilo principal de PROS.
Corre durante el initialize() de PROS. Mientras el initialize() de PROS no termine todas sus tareas, no entra en ninguna
de las otras fases (autonomous, opcontrol, etc). Por eso nunca queda limitado nada.
Duracion aproximada de 1-2 segundos.

El bootstrap se descarga completamente al terminar, retornando 0 y retomando a la fase seleccionada. Todo se loggea en
usd/logs/boot/{runid}_boot.log.


    Modos de arranque
El robot tiene diferentes modos de arranque, esto tanto para poder analizar y tomar control de la operacion, como para tener un
respaldo (modo binary) en tal caso los modulos fallen, dejando un sistema minimo vivo en momento de competencia.

El modo de arranque normal desactiva la pantalla completamente y corre silenciosamente, sin mostrar ningun log si no es
necesario.

El modo de arranque normal con pantalla de carga es un modo de arranque que muestra un log. Está desactivado por defecto
debido al rendimiento, sin embargo, puede activarse en el .ipc (Initial Program Config), o en el constructor de
Nitrogen::initialize().

El modo de preboot ocurre cuando el arranque falla en un punto y el bootstrap tiene ambiguedades. En este modo, el bootstrap
muestra, en LLEMU, un menú de opciones para que el usuario seleccione que hacer. Luego de esto, regresa al arranque normal.

El modo de arranque binario ocurre cuando el arranque falla en un punto, o se decide forzar el arranque binario. En este modo,
el bootstrap aborta todas las tareas y hooks de los modulos hipervisores, y deja el sistema minimo vivo, junto con los modulos
pasivos en su estado desacoplado. Esto permite que el robot siga funcionando, usando el codigo nativo de PROS.


    Secuencia de arranque
1. Comprobar la MicroSD, que es la que contiene muchos archivos necesarios para la plantilla. En ausencia de esta, se bootea
   en modo binario.
2. Carga ExtConfig para la lectura de los archivos siguientes.
3. Lee .ipc y carga la configuracion de arranque general y especifica.
4. Carga los modulos y subsistemas, capa a capa.
5. Precarga lo elemental en RAM: perfiles, modos de control, autonomos, acciones, hooks, etc.
6. Apaga LLEMU (si aplica) y activa Molotov
7. Termina de escribir el .ipc (si aplica) y retorna 0

    Initialize Return Status
0: Todo ha salido correctamente
1: Booteado en modo seguro
2: Booteado con configuraciones sobreescritas
*/



// Logchunks
int Bootstrap::firstLogChunks(int code){ // Escribe los primeros logs a la MicroSD
    Sysinternals::MainLog::log_info("NITRO0", "Welcome to Nitrogen v3...");
    Sysinternals::MainLog::log_info("BOOT0", "Loading Library...");
    Sysinternals::MainLog::log_info("EXT0", "Checking SD...");
    Sysinternals::MainLog::log_info("EXT1", "SD Checked!");
    Sysinternals::MainLog::log_info("EXT2", "Checking for config rebase...");
    if (code == 2){
        Sysinternals::MainLog::log_warn("EXT3", "Rebase Configurations Found!");
        Sysinternals::MainLog::log_warn("EXT4", "Booting in Rebase Mode!");
    } else {
        Sysinternals::MainLog::log_info("EXT5", "All in its default state");
    }
    Sysinternals::MainLog::log_info("RID0", "Loading Runid...");
    Sysinternals::MainLog::log_info("RID1", "Running as %d !", ExtConfig::RunId::get());
    Sysinternals::MainLog::log_info("SINT0", "Initializing Mainlog...");
    Sysinternals::MainLog::log_info("SINT1", "Mainlog started at /usd/logs/log_%s.log", std::to_string(ExtConfig::RunId::get()).c_str());
    if (code == 2){
        Sysinternals::MainLog::log_warn("SINT3", "Checking rebase...");
        Sysinternals::MainLog::log_warn("SINT4", "Overriden Mainlog Profile configs");
        Sysinternals::MainLog::log_warn("SINT5", "Overriden Mainlog maxsize buffer");
        Sysinternals::MainLog::log_warn("SINT6", "Warning! Override mode allows default settings to be overwritten by external files. Use these configurations with caution, as they are unprotected and could break something mid-match and crash the device. Please consult the documentation for what you are overriding before use at: https://team4205.github.io/NitrogenDocs/");

    }
    Sysinternals::MainLog::log_info("SINT2", "Sysinternals succesfully setted! Flush mode is now enabled!");
    return 0;
}

// ExtConfig
int Bootstrap::initExtconfig(){ // Verifica la integridad de la MicroSD (para usar ExtConfig)
    return ExtConfig::available();
}

ExtConfig::Configs::Map rebaseConfigs;

int Bootstrap::configOverridePaths(){ // Verifica si hay un archivo de overrides, y si existe, los configura
    if (!ExtConfig::exists(".rebase")) return 0;
    rebaseConfigs = ExtConfig::Configs::load(".rebase");
    return 1;
}


// Sysinternals
int Bootstrap::initSysinternals(){ // Inicia los logs principal del Sysinternals
    Sysinternals::detail::initMain();
    Sysinternals::MainLog::enable_log_buffer();
    Sysinternals::MainLog::set_log_buffer_max_size(128);
    return 0;
}

int Bootstrap::overrideMainlogConfig(){ // Si es posible, sobreescribe la configuracion de los perfiles por defecto
    std::string infoPath = ExtConfig::Configs::get(rebaseConfigs, "sysinternals.mainlog.profiles.info", "");
    std::string warnPath = ExtConfig::Configs::get(rebaseConfigs, "sysinternals.mainlog.profiles.warn", "");
    std::string errorPath = ExtConfig::Configs::get(rebaseConfigs, "sysinternals.mainlog.profiles.error", "");
    std::string criticPath = ExtConfig::Configs::get(rebaseConfigs, "sysinternals.mainlog.profiles.critic", "");
    size_t maxBufferSize = (size_t)ExtConfig::Configs::get_int(rebaseConfigs, "sysinternals.mainlog.maxBufferSize", 128);
    if (infoPath != "") {Sysinternals::MainLog::load_profile_from_file(Sysinternals::enums::Level::INFO, infoPath.c_str());}
    if (warnPath != "") {Sysinternals::MainLog::load_profile_from_file(Sysinternals::enums::Level::WARN, warnPath.c_str());}
    if (errorPath != "") {Sysinternals::MainLog::load_profile_from_file(Sysinternals::enums::Level::ERROR, errorPath.c_str());}
    if (criticPath != "") {Sysinternals::MainLog::load_profile_from_file(Sysinternals::enums::Level::CRITIC, criticPath.c_str());}
    Sysinternals::MainLog::set_log_buffer_max_size(maxBufferSize);
    return 0;
}

/*
[ Etapas exactas de inicializacion ]

1. [extconfig_check] Verifica si existe la MicroSD (Inicia ExtConfig)
    a. Si no existe, arroja la advertencia para continuar en modo seguro
        En modo seguro, se salta al paso 7 [finally]
2. [extconfig_rebase] Verifica si existe un .rebase, y si es asi, carga la configuracion
3. [runid] Obtiene el run actual, y settea el proximo runid 
4. [sysinternals_init] Crea el log principal
5. [sysinternals_override] Si existe el rebase, hace override
    a. Si no hay rebase, se salta esta parte directamente al paso 6 [log_firstchunk]
6. [log_firstchunk] Loguea el primer chunk de como está llendo todo
7. [finally] Termina y devuelve
*/

int Bootstrap::initialize(){ // La funcion principal de Booteo. Devuelve el status.
    int returning = 0;
    bool secureboot = false;
    bool rebase = false;
    int extconfig_rebase_result = 0; // Arriba para que el goto no salte su inicializacion

    ////////// 1. [extconfig_check] //////////
    extconfig_check:
    if (!Bootstrap::initExtconfig()){
        Bootstrap::notifySDDoesntExist();
        returning = 1;
        secureboot = true;
        goto finally; // 7. [finally]
    } 

    ////////// 2. [extconfig_rebase] //////////
    extconfig_rebase:
    extconfig_rebase_result = Bootstrap::configOverridePaths();

    if (extconfig_rebase_result){ returning = 2; rebase = true; }

    ////////// 3. [runid] //////////
    runid:
    ExtConfig::RunId::get();
    ExtConfig::RunId::next();

    ////////// 4. [sysinternals_init] //////////
    sysinternals_init:
    Bootstrap::initSysinternals();

    if (!rebase) goto log_firstchunk; // 6. [log_firstchunk]
    ////////// 5. [sysinternals_override] //////////
    sysinternals_override:
    Bootstrap::overrideMainlogConfig();

    ////////// 6. [log_firstchunk] //////////
    log_firstchunk:
    Bootstrap::firstLogChunks(returning);

    ////////// 7. [finally] //////////
    finally:
        Sysinternals::MainLog::log_info("BOOT1", "Nitrogen loaded succesfully!");
    return returning;
}


void Bootstrap::notifySDDoesntExist(){ // Notifica si continuar sin MicroSD
    pros::Controller master(pros::E_CONTROLLER_MASTER);
    master.set_text(0, 0, "BOOT SD ERROR!");
    NMM::show(Bootstrap::__menuSDDoesntExist);
    int st = pros::millis();
    int et = pros::millis();
    while (NMM::is_menu_busy()){
        et = pros::millis();
        if (et-st > 30000) break;
        pros::delay(50);
    }
    if (NMM::get_last_menu_response().selected > 0){
        quit();
    } else {
        NMM::shutdown();
        master.clear_line(0);
    }
}

