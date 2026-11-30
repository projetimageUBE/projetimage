#ifndef CCLASSE_H
#define CCLASSE_H
using namespace std;
#include <string>

class CClasse
{
private:
    int id ;
    string name;
public:
    CClasse(int id, const string &nom);
    int getID() const;
    string getnom () const;
    void setnom( const string& nom );


};

#endif // CCLASSE_H
