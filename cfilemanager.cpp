
#include "cfilemanager.h"
#include "cannotation.h"
#include <fstream>
#include <iomanip>
#include <sstream>
#include <cmath>
#include <utility>
#include <string>
#include <vector>

using namespace std;

CFileManager::CFileManager()
{
}

// Sauvegarder les annotations au format YOLO
bool CFileManager::sauvgardeYOLO(
    const string& cheminFichier,
    const vector<CAnnotation>& annotations,
    int largeur,
    int hauteur
    ) const
{
    if (largeur <= 0 || hauteur <= 0)
        return false;

    // Vérifier les annotations avant d'ouvrir le fichier
    for (const CAnnotation& annotation : annotations)
    {
        double x = annotation.getX();
        double y = annotation.getY();
        double w = annotation.getWidth();
        double h = annotation.getHeight();

        if (annotation.getClassId() < 0 ||
            !isfinite(x) || !isfinite(y) ||
            !isfinite(w) || !isfinite(h) ||
            w <= 0 || h <= 0 ||
            x < 0 || y < 0 ||
            x + w > largeur ||
            y + h > hauteur)
        {
            return false;
        }
    }

    ofstream fichier(cheminFichier);

    if (!fichier.is_open())
        return false;

    fichier << fixed << setprecision(6);

    for (const CAnnotation& annotation : annotations)
    {
        double x = annotation.getX();
        double y = annotation.getY();
        double w = annotation.getWidth();
        double h = annotation.getHeight();

        // Conversion pixels vers YOLO
        double centreX = (x + w / 2.0) / largeur;
        double centreY = (y + h / 2.0) / hauteur;

        double largeurNorm = w / largeur;
        double hauteurNorm = h / hauteur;

        fichier << annotation.getClassId() << " "
                << centreX << " "
                << centreY << " "
                << largeurNorm << " "
                << hauteurNorm << "\n";
    }

    fichier.close();

    return fichier.good();
}


// Charger les annotations depuis un fichier YOLO
bool CFileManager::chargerYOLO(
    const string& cheminFichier,
    vector<CAnnotation>& annotations,
    int largeur,
    int hauteur
    ) const
{
    if (largeur <= 0 || hauteur <= 0)
        return false;

    ifstream fichier(cheminFichier);

    if (!fichier.is_open())
        return false;

    vector<CAnnotation> nouvellesAnnotations;
    string ligne;

    while (getline(fichier, ligne))
    {
        if (ligne.empty())
            continue;

        istringstream flux(ligne);

        int classId;

        double centreX, centreY;
        double largeurNorm, hauteurNorm;

        string extra;

        if (!(flux >> classId >> centreX >> centreY
              >> largeurNorm >> hauteurNorm) ||
            (flux >> extra))
        {
            return false;
        }

        // Vérification des coordonnées YOLO
        const double epsilon = 0.000001;

        if (classId < 0 ||
            !isfinite(centreX) ||
            !isfinite(centreY) ||
            !isfinite(largeurNorm) ||
            !isfinite(hauteurNorm) ||
            largeurNorm <= 0 ||
            hauteurNorm <= 0 ||
            centreX - largeurNorm / 2.0 < -epsilon ||
            centreY - hauteurNorm / 2.0 < -epsilon ||
            centreX + largeurNorm / 2.0 > 1 + epsilon ||
            centreY + hauteurNorm / 2.0 > 1 + epsilon)
        {
            return false;
        }

        // Conversion YOLO vers pixels
        float w = static_cast<float>(
            largeurNorm * largeur
            );

        float h = static_cast<float>(
            hauteurNorm * hauteur
            );

        float x = static_cast<float>(
            centreX * largeur - w / 2.0
            );

        float y = static_cast<float>(
            centreY * hauteur - h / 2.0
            );

        CAnnotation annotation(classId, x, y, w, h);

        nouvellesAnnotations.push_back(annotation);
    }

    if (fichier.bad())
        return false;

    annotations = std::move(nouvellesAnnotations);

    return true;
}

bool CFileManager::sauvegarderClasses(
    const std::string& cheminFichier,
    const std::vector<CClasse>& classes) const
{
    std::ofstream fichier(cheminFichier);

    if (!fichier.is_open())
        return false;

    for (const CClasse& classe : classes)
    {
        fichier << classe.getnom() << '\n';
    }

    fichier.close();

    return !fichier.fail();
}

bool CFileManager::chargerClasses(
    const std::string& cheminFichier,
    std::vector<CClasse>& classes) const
{
    std::ifstream fichier(cheminFichier);

    if (!fichier.is_open())
        return false;

    std::vector<CClasse> classesChargees;

    std::string nom;
    int id = 0;

    while (std::getline(fichier, nom))
    {
        if (nom.empty())
            return false;

        classesChargees.emplace_back(id, nom);

        id++;
    }

    if (fichier.bad())
        return false;

    classes = classesChargees;

    return true;
}
