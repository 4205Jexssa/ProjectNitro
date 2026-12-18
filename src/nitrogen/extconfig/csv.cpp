// Quiero amar sin pensar en que me harán. Que vea el alma, y no los ojos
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
//         Script del ExtConfig         // extconfig/           //
//      para el manejo de archivos      //       csv.cpp        //
//           de tablas (.csv)           //                      //
//////////////////////////////////////////////////////////////////
// Internal Nitrogen File: ExtConfig uSD Module                 //
// Learn about nitrogen at:                                     //
//                   https://github.com/TEAM4205/ProjectNitro   //
//////////////////////////////////////////////////////////////////

#include "nitrogen/extconfig/csv.h"

ExtConfig::CSV::Table ExtConfig::CSV::parse(const std::string& text, char sep){ // Convierte el texto de un .csv en tabla
    Table table;
    Row row; // La fila que se esta armando
    std::string field; // El campo que se esta armando
    bool quoted = false; // true mientras estemos adentro de unas "comillas"

    // Se recorre caracter por caracter, porque un campo entre comillas puede tener comas y saltos de linea
    // y un simple split por lineas lo rompería
    for (size_t i = 0; i < text.size(); i++){
        char c = text[i];

        if (quoted){
            if (c == '"'){
                if (i + 1 < text.size() && text[i + 1] == '"'){ field += '"'; i++; } // "" adentro de comillas = una comilla de verdad
                else quoted = false; // Estas comillas cierran el campo
            } else {
                field += c; // Adentro de comillas todo vale tal cual
            }
        }
        else if (c == '"' && field.empty()) quoted = true; // Comilla al inicio del campo: lo abre (una comilla en medio de un campo es una comilla normal)
        else if (c == sep){ // Fin del campo
            row.push_back(field);
            field.clear();
        }
        else if (c == '\n' || c == '\r'){ // Fin de la fila
            if (c == '\r' && i + 1 < text.size() && text[i + 1] == '\n') i++; // \r\n de Windows cuenta como un solo salto
            if (!row.empty() || !field.empty()){ // Si no hay nada, era una linea vacia y se ignora
                row.push_back(field);
                table.push_back(row);
            }
            row.clear();
            field.clear();
        }
        else field += c;
    }

    if (!row.empty() || !field.empty()){ // La ultima fila, si el archivo no termina en salto de linea
        row.push_back(field);
        table.push_back(row);
    }

    return table;
}

std::string ExtConfig::CSV::dump(const Table& table, char sep){ // Convierte la tabla en texto de .csv
    std::string out = "";
    for (const Row& row : table){
        for (size_t col = 0; col < row.size(); col++){
            if (col > 0) out += sep;

            const std::string& field = row[col];
            // Solo se usan comillas si hacen falta, para que el archivo quede limpio
            if (field.find_first_of(std::string("\"\r\n") + sep) == std::string::npos){
                out += field;
            } else {
                out += '"';
                for (char c : field){
                    if (c == '"') out += '"'; // Cada comilla se escribe doble
                    out += c;
                }
                out += '"';
            }
        }
        out += "\n";
    }
    return out;
}

ExtConfig::CSV::Table ExtConfig::CSV::read_all(cpath, char sep){ // Lee un .csv de la MicroSD
    return ExtConfig::CSV::parse(ExtConfig::read_all_string(path), sep); // Sin SD o sin archivo, el string queda vacio y la tabla tambien
}

bool ExtConfig::CSV::write_all(cpath, const Table& table, char sep){ // Escribe la tabla en un .csv (sobreescribe)
    return ExtConfig::write_all_string(path, ExtConfig::CSV::dump(table, sep));
}

bool ExtConfig::CSV::append_row(cpath, const Row& row, char sep){ // Agrega una fila al final
    return ExtConfig::append_string(path, ExtConfig::CSV::dump(Table{row}, sep));
}
