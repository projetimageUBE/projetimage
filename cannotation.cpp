#include "cannotation.h"
#include <cmath>

// Constructeur
CAnnotation::CAnnotation(int classId, float x, float y,float width, float height)
{
    m_classId = classId;
    m_x = x;
    m_y = y;
    m_width = width;
    m_height = height;
}

// Getters
int CAnnotation::getClassId() const
{
    return m_classId;
}

float CAnnotation::getX() const
{
    return m_x;
}

float CAnnotation::getY() const
{
    return m_y;
}

float CAnnotation::getWidth() const
{
    return m_width;
}

float CAnnotation::getHeight() const
{
    return m_height;
}

// Setters
void CAnnotation::setClassId(int classId)
{
    m_classId = classId;
}

void CAnnotation::setPosition(float x, float y)
{
    m_x = x;
    m_y = y;
}

void CAnnotation::setSize(float width, float height)
{
    m_width = width;
    m_height = height;
}

// Vérification
bool CAnnotation::isValid() const
{
    return m_classId >= 0 &&
           std::isfinite(m_x) &&
           std::isfinite(m_y) &&
           std::isfinite(m_width) &&
           std::isfinite(m_height) &&
           m_width > 0 &&
           m_height > 0;
}
