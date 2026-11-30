
#include "cbaseimage.h"
using namespace std;

CBaseimage::CBaseimage()
{
}

void CBaseimage::ajouterImage(const string& chemin)
{
    m_images.push_back(chemin);
    m_annotations.push_back({});
}

int CBaseimage::getNombreImages() const
{
    return static_cast<int>(m_images.size());
}

string CBaseimage::getImage(int index) const
{
    return m_images.at(index);
}

void CBaseimage::ajouterAnnotation( int indexImage, const CAnnotation& annotation)
{
    m_annotations.at(indexImage).push_back(annotation);
}

vector<CAnnotation> CBaseimage::getAnnotations( int indexImage) const
{
    return m_annotations.at(indexImage);
}

void CBaseimage::supprimerAnnotation(
    int indexImage,
    int indexAnnotation)
{
    if (indexImage < 0 ||
        indexImage >= getNombreImages())
        return;

    if (indexAnnotation < 0 ||
        indexAnnotation >= m_annotations[indexImage].size())
        return;

    m_annotations[indexImage].erase(
        m_annotations[indexImage].begin()
        + indexAnnotation
        );
}
void CBaseimage::modifierAnnotation(
    int indexImage,
    int indexAnnotation,
    const CAnnotation& annotation)
{
    if (indexImage < 0 ||
        indexImage >= static_cast<int>(m_images.size()))
        return;

    if (indexAnnotation < 0 ||
        indexAnnotation >= static_cast<int>(
            m_annotations[indexImage].size()))
        return;

    m_annotations[indexImage][indexAnnotation] =
        annotation;
}