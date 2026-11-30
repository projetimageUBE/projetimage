#ifndef CBASEIMAGE_H
#define CBASEIMAGE_H
#include <string>
#include <vector>
#include "cannotation.h"
using namespace std;

class CBaseimage
{
private:
    // Chemins des images
    vector<string> m_images;

    // Annotations associées à chaque image
    vector<vector<CAnnotation>> m_annotations;
public:
    CBaseimage();    
    void ajouterImage(const string& chemin);
    int getNombreImages() const;

    string getImage(int index) const;
    void supprimerAnnotation(int indexImage, int indexAnnotation);

    void ajouterAnnotation(int indexImage,const CAnnotation& annotation);
    vector<CAnnotation> getAnnotations(int indexImage) const;
    void modifierAnnotation( int indexImage, int indexAnnotation,
        const CAnnotation& annotation
        );
};


#endif
