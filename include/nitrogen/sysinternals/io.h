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
#include <cstdio>
#include <string>
#include <unordered_map>

namespace Sysinternals::detail {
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
}
