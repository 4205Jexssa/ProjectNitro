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
//          Script del ExtConfig        // extconfig/           //
//       para el manejo avanzado de     //       text.cpp       //
//           archivos de texto          //                      //
//////////////////////////////////////////////////////////////////
// Internal Nitrogen File: ExtConfig uSD Module                 //
// Learn about nitrogen at:                                     //
//                   https://github.com/TEAM4205/ProjectNitro   //
//////////////////////////////////////////////////////////////////

#include "nitrogen/extconfig/text.h"

std::string ExtConfig::Text::read_all(cpath){ // Lee todo el archivo (wrapper)
    return ExtConfig::read_all_string(path);
}

std::vector<std::string> ExtConfig::Text::read_lines(cpath) { // Lee y separa el archivo por lineas
    
    std::string input = ExtConfig::read_all_string(path); // El texto completo a leer
    
    // Complicado de usar pero lo explico:
    // el std::remove de adentro, lo que hace es: coger la memoria del string (first y last, los dos primeros argumentos), y coge el value (\r), y pone lo que no es value (letras normales) al inicio
    // ese std::remove devuelve cual es ultimo caracter que no es value dentro de esa memoria que movió (osea, el nuevo fin del string)
    // y el input.erase lo que hace es coger un rango de bytes y recortarlos
    // por eso, se coge el final real, y el nuevo final (std::remove) y se le pasa al input.erase, para que lo recorte y se disminuya el tamaño del string real
    input.erase(std::remove(input.begin(), input.end(), '\r'), input.end());   

    std::vector<std::string> lines;

    std::istringstream stream(input); // Crea un stream (flujo de datos que se puede leer por bloques), como un archivo
    std::string line; // linea temporal

    // Getline da lo que encuentra del stream HASTA un \n
    // Y se puede usar en while porque cuando ya no queda nada en el stream da false
    // Getline copia lo que ve del stream, al string de line
    while (std::getline(stream, line)){ // Mientras todavía hayan lineas
        lines.push_back(line); // Guarda la linea en lines
    }

    return lines;
}

bool ExtConfig::Text::write_all(cpath, const std::string& text) { // Sobreescribe todo el archivo
    return ExtConfig::write_all_string(path, text);
}

bool ExtConfig::Text::write_lines(cpath, std::vector<std::string> text){ // Sobreescribe todo el archivo, separando por lineas con el vector
    // Al principio, ibamos a usar un stream (ofstream), pero por las recomendaciones de los foros, nos quedaremos con las funciones nativas de C
    std::string txfinal = "";
    for (int line = 0; line < text.size(); line++){
        txfinal = txfinal + text[line] + "\n";
    }
    return ExtConfig::write_all_string(path, txfinal);
}


bool ExtConfig::Text::write_line(const char *path, const std::string &text, int line){ // Sobreescribe una linea entera
    std::vector<std::string> file;
    file = ExtConfig::Text::read_lines(path);
    if (line < 1 || line > static_cast<int>(file.size())) return false; // Esa linea no existe (las lineas empiezan en 1)
    file[line - 1] = text;
    return ExtConfig::Text::write_lines(path, file);
}

bool ExtConfig::Text::append_text(const char *path, const std::string &text, bool addLinescape){ // Agrega un texto al final del archivo
    if (addLinescape){ return ExtConfig::append_string(path, text + "\n"); }
    else { return  ExtConfig::append_string(path, text); } 
}

bool ExtConfig::Text::append_line(const char *path, const std::string &text, int line){  // Agrega una linea en la posicion que el usuario desee. El numero es el indice donde iría ubicado en el vector. Si es -1, empieza a contar desde el final
    std::vector<std::string> file;
    file = ExtConfig::Text::read_lines(path);

    int index;
    if (line >= 0){
        if (line <= file.size()) index = line; else index = file.size(); 
    } else {
        if (abs(line) <= file.size()) index = file.size() + 1 + line; else index = 0;
    }
    // Se usa file.begin() + index para apuntar al indice que queremos, empezando desde el primer puntero
    file.insert(file.begin() + index, text);
    return ExtConfig::Text::write_lines(path, file);
}


