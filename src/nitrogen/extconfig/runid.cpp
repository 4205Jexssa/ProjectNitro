// Te amo oshinoko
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
//  para el manejo del ID de ejecución  //       runid.cpp      //
//              del programa            //                      //
//////////////////////////////////////////////////////////////////
// Internal Nitrogen File: ExtConfig uSD Module                 //
// Learn about nitrogen at:                                     //
//                   https://github.com/TEAM4205/ProjectNitro   //
//////////////////////////////////////////////////////////////////

#include "nitrogen/extconfig/runid.h"

int ExtConfig::RunId::get(){
    if (runid != -1) return runid; // Usa Caché (-1 = todavia no se leyo)
    if (!ExtConfig::exists(".runid")) { // Si no existe: hace que runid sea 0 y guarda el archivo.
        ExtConfig::RunId::next();
        return runid;
    }
    std::vector<uint8_t> rawfile = ExtConfig::read_all_bytes(".runid");
    if (rawfile.size() != sizeof(int)) { // Archivo corrupto (o sin SD): copiarlo desbordaria el int, asi que se trata como si no existiera
        ExtConfig::RunId::next();
        return runid;
    }
    memcpy(&ExtConfig::RunId::runid, rawfile.data(), rawfile.size()); // Copia la memoria del archivo a la memoria donde está el int, lit xd
    return runid;
}

void ExtConfig::RunId::reset(int run){
    ExtConfig::RunId::runid = run;
    ExtConfig::write_all_bytes(".runid", &ExtConfig::RunId::runid, sizeof(int));
}

void ExtConfig::RunId::next(){
    ExtConfig::RunId::reset(runid + 1);
}
