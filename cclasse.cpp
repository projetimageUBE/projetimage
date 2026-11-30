#include "cclasse.h"
using namespace std;


CClasse::CClasse(int id, const string& nom): id(id), name(nom)
{
}

int CClasse::getID() const
{
    return id;
}

string CClasse::getnom() const
{
    return name;
}

void CClasse::setnom(const std::string& nom)
{
    name = nom;
}

