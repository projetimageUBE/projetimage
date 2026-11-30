
#ifndef CFILEMANAGER_H
#define CFILEMANAGER_H

#include <string>
#include <vector>
#include "cannotation.h"
#include "cclasse.h"
using namespace std;

class CFileManager
{
public:
    CFileManager();

    bool sauvgardeYOLO(
        const string& cheminFichier,
        const vector<CAnnotation>& annotations,
        int largeur,
        int hauteur
        ) const;

    bool chargerYOLO(
        const string& cheminFichier,
        vector<CAnnotation>& annotations,
        int largeur,
        int hauteur
        ) const;
    bool sauvegarderClasses(
        const std::string& cheminFichier,
        const std::vector<CClasse>& classes
        ) const;

    bool chargerClasses(
        const std::string& cheminFichier,
        std::vector<CClasse>& classes
        ) const;
};

#endif // CFILEMANAGER_H

