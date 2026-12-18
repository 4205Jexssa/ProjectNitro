// Hace siglos yo no veía Nagatoro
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

static constexpr size_t READ_CHUNK = 1024; // Tamaño de cada bloque al leer por partes (si es muy chico se abre el archivo muchas veces, si es muy grande se lee de mas)

std::vector<std::string> ExtConfig::Text::read_lines(const char* path, size_t max, bool from_end) { // Lee y separa el archivo por lineas (max = 0: todas. from_end: las ultimas max, en su orden original)

    std::string input; // El texto a separar
    if (!max){
        input = ExtConfig::read_all_string(path); // Sin max: todo el archivo (con el tope de MAX_READ)
    } else if (!from_end){
        // Con max desde el inicio: se leen bloques hasta juntar max saltos de linea (= max lineas completas) y se para. No importa lo grande que sea el archivo
        size_t newlines = 0;
        long offset = 0;
        while (newlines < max){
            std::string chunk = ExtConfig::read_range(path, offset, READ_CHUNK);
            if (chunk.empty()) break; // Se acabo el archivo (o hubo un error)
            offset += static_cast<long>(chunk.size());
            newlines += std::count(chunk.begin(), chunk.end(), '\n');
            input += chunk;
        }
    } else {
        // Con max desde el final: se leen bloques de atras hacia adelante, y cada uno se pega ANTES de lo ya leido
        // Se necesitan max+1 saltos de linea: max para separar las lineas, mas uno por si el archivo termina en \n (ese no cuenta)
        long offset = ExtConfig::size(path); // Donde termina lo que falta por leer
        size_t newlines = 0;
        while (offset > 0 && newlines <= max){
            long n = offset < static_cast<long>(READ_CHUNK) ? offset : static_cast<long>(READ_CHUNK); // El ultimo bloque (el del inicio del archivo) puede ser mas corto
            offset -= n;
            std::string chunk = ExtConfig::read_range(path, offset, static_cast<size_t>(n));
            if (chunk.size() != static_cast<size_t>(n)) return {}; // Si falta un pedazo el texto quedaria con un hueco: mejor nada
            newlines += std::count(chunk.begin(), chunk.end(), '\n');
            input.insert(0, chunk); // insert al inicio copia lo anterior, pero son pocos KB (solo los de las max lineas)
        }
    }

    // Complicado de usar pero lo explico:
    // el std::remove de adentro, lo que hace es: coger la memoria del string (first y last, los dos primeros argumentos), y coge el value (\r), y pone lo que no es value (letras normales) al inicio
    // ese std::remove devuelve cual es ultimo caracter que no es value dentro de esa memoria que movió (osea, el nuevo fin del string)
    // y el input.erase lo que hace es coger un rango de bytes y recortarlos
    // por eso, se coge el final real, y el nuevo final (std::remove) y se le pasa al input.erase, para que lo recorte y se disminuya el tamaño del string real
    input.erase(std::remove(input.begin(), input.end(), '\r'), input.end());   

    // Si piden las ultimas, se camina el texto DESDE EL FINAL contando \n hasta encontrar donde empiezan, y se descarta todo lo de antes
    // Asi no se separan (ni se guardan en el vector) lineas que despues se tirarian
    if (from_end && max){
        size_t end = input.size();
        if (end && input[end - 1] == '\n') end--; // El \n final no abre una linea nueva (getline tampoco la cuenta)
        size_t count = 0; // \n vistos hasta ahora
        for (size_t i = end; i > 0; ){
            i--;
            if (input[i] == '\n' && ++count == max){ input.erase(0, i + 1); break; } // Aqui empieza la linea numero "max" contando desde el final
        }
        // Si el for termina sin el break, hay menos de max lineas: se deja todo el texto
    }

    std::vector<std::string> lines;

    std::istringstream stream(input); // Crea un stream (flujo de datos que se puede leer por bloques), como un archivo
    std::string line; // linea temporal

    // Getline da lo que encuentra del stream HASTA un \n
    // Y se puede usar en while porque cuando ya no queda nada en el stream da false
    // Getline copia lo que ve del stream, al string de line
    // El (!max || ...) corta apenas se juntan max lineas (si max es 0, no hay limite). Con from_end el texto ya viene recortado, asi que cuadra solo
    while ((!max || lines.size() < max) && std::getline(stream, line)){ // Mientras todavía hayan lineas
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


