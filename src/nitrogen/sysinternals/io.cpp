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
//        Script del Sysinternals       // sysinternals/        //
//     para las herramientas basicas    //        io.cpp        //
//               del modulo             //                      //
///////////////////////////////////////////////////////////////////
// Internal Nitrogen File: Sysinternals Logging Module          //
// Learn about nitrogen at:                                     //
//                   https://github.com/TEAM4205/ProjectNitro   //
///////////////////////////////////////////////////////////////////

// Includes
#include "nitrogen/sysinternals/io.h"
#include "nitrogen/utildef/extconfig.hpp"
#include "nitrogen/extconfig/runid.h"
#include <mutex>

bool Sysinternals::detail::initMain(){ // Abre el log principal
    if (mainLog) return true; // Ya estaba abierto (si no, se pierde el FILE* y queda abierto para siempre)
    int runid = ExtConfig::RunId::get();
    mainLog = fopen(resolvePath("logs/logs_" + std::to_string(runid)).c_str(), "a"); // resolvePath: si no, fopen no sabe que es la SD
    return mainLog != nullptr;
}

bool Sysinternals::detail::initFile(const char* path){ // Abre el archivo
    if (files.count(path)) return true; // Ya estaba abierto
    int runid = ExtConfig::RunId::get();
    FILE* f = fopen((resolvePath(path) + "_" + std::to_string(runid)).c_str(), "a");
    if (!f) return false; // Si no, files[path] quedaria en nullptr y appendFile escribiria a la nada
    files[path] = f;
    return true;
}

void Sysinternals::detail::appendMain(std::string text){ // Agrega en el main
    // Lambda: pros::Task no acepta argumentos extra. text y el FILE* se copian para que sobrevivan a la task
    // La linea se arma aca (no en la task) para que el timestamp sea de cuando se pidio, no de cuando corrio la task
    std::string line = buildLine(text);
    FILE* f = mainLog;
    pros::Task write([line, f]() { appender(f, line); }, 3, TASK_STACK_DEPTH_DEFAULT, "mainWriter");
}

void Sysinternals::detail::appendFile(const char* path, std::string text){ // Agrega en el secundario
    auto it = files.find(path); // find y no [], porque [] crea una entrada nullptr si no existe
    if (it == files.end()) return; // No esta abierto
    std::string line = buildLine(text);
    FILE* f = it->second; // Se copia el FILE*: la task no toca el map (no es thread safe)
    pros::Task write([line, f]() { appender(f, line); }, 3, TASK_STACK_DEPTH_DEFAULT, "fileWriter");
}

bool Sysinternals::detail::closeFile(const char* path){ // Cierra el archivo
    auto it = files.find(path);
    if (it == files.end()) return false;
    std::lock_guard<pros::Mutex> lock(mtx); // Espera a que termine de escribir lo que estaba escribiendo
    fclose(it->second);
    files.erase(it);
    return true; // Limitacion: una task ya lanzada pero que aun no corrio escribiria en un FILE* cerrado, cerrar al final
}

std::string Sysinternals::detail::timestamp(){ // Da el timestamp en texto
    std::uint32_t ms = pros::millis(); // Desde que arranco el programa
    char buf[24];
    // %02u/%03u rellenan con ceros. Los minutos no se limitan a 59 (pasar de 99 minutos solo agranda el texto)
    snprintf(buf, sizeof(buf), "[%02lu:%02lu.%03lu]", (unsigned long)(ms / 60000), (unsigned long)(ms / 1000 % 60), (unsigned long)(ms % 1000));
    return buf;
}

std::string Sysinternals::detail::buildLine(std::string in){ // Formatea el texto, el timestamp, y el \n
    return timestamp() + " " + in + "\n";
}

bool Sysinternals::detail::appender(FILE* file, std::string text){ // El escritor real
    if (!file) return false;
    std::lock_guard<pros::Mutex> lock(mtx); // Una sola task escribe a la vez
    bool ok = fputs(text.c_str(), file) >= 0;
    return fflush(file) == 0 && ok; // flush siempre: si el robot se apaga de golpe, no se pierde nada en el buffer
}
