#ifndef CANNOTATION_H
#define CANNOTATION_H

class CAnnotation
{
private:
    int m_classId;
    float m_x;
    float m_y;
    float m_width;
    float m_height;
public:
    CAnnotation(int classId, float x, float y,float width, float height);

    // Getters
    int getClassId() const;
    float getX() const;
    float getY() const;
    float getWidth() const;
    float getHeight() const;

    // Setters
    void setClassId(int classId);
    void setPosition(float x, float y);
    void setSize(float width, float height);

    // Vérification
    bool isValid() const;
};

#endif
