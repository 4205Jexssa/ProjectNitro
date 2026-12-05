///////////////////////////////////////////////////////////////////
//   _   _ _ _                                //         __      //
//  | \ | (_) |_ _ __ ___   __ _  ___ _ __    //        / /_     //
//  |  \| | | __| '__/ _ \ / _` |/ _ \ '_  \  //       / __ \    //
//  | |\  | | |_| | | (_) | (_| |  __/ | | |  //    _ / / / /    //
//  |_| \_|_|\__|_|  \___/ \__, |\___|_| |_|  //   (_)_/ /_/     //
//                         |___/              //                 //
///////////////////////////////////////////////////////////////////
// Header de:      extconfig/csv.cpp                             //
// Funcion:        Lectura de archivos .csv (tablas)             //
// Declaraciones:  definiciones, funciones y otros               //
///////////////////////////////////////////////////////////////////

#pragma once
#include "main.h"
#include "nitrogen/extconfig/io.h"
#include <string>
#include "nitrogen/utildef/extconfig.hpp"
#include <vector>

// Formato de un .csv: una fila por linea, campos separados por sep (coma por defecto).
// Un campo con sep, comillas o saltos de linea va entre "comillas", y una comilla adentro se escribe doble ("").
// Las lineas vacias se ignoran. No hay encabezados especiales: la fila 0 es una fila mas.

namespace ExtConfig::CSV {
    using Row = std::vector<std::string>; // Una fila: sus campos
    using Table = std::vector<Row>; // Toda la tabla: table[fila][columna]

    Table parse(const std::string& text, char sep = ','); // Convierte el texto de un .csv en tabla
    std::string dump(const Table& table, char sep = ','); // Convierte la tabla en texto de .csv

    Table read_all(cpath, char sep = ','); // Lee un .csv de la MicroSD (tabla vacia si no se puede leer)
    bool write_all(cpath, const Table& table, char sep = ','); // Escribe la tabla en un .csv (sobreescribe)
    bool append_row(cpath, const Row& row, char sep = ','); // Agrega una fila al final (ideal para registrar datos mientras corre el robot)
}
