#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#include "cbaseimage.h"
#include <QRectF>
#include "cfilemanager.h"
#include <QString>
#include <QMainWindow>
#include <QGraphicsScene>
#include "cclasse.h"
#include <vector>
#include <QColor>
#include <QSet>
using namespace std;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void onPushButtonClicked();

private:
    Ui::MainWindow *ui;
    CBaseimage m_baseImages;
    void ouvrirundossier();
    QGraphicsScene *m_scene;
    void afficherImage(int index);
    void ajouterAnnotation(const QRectF& rect);
    vector<CClasse> m_classes;
    QColor couleurClasse(int classId) const;
    QString nomClasse(int classId) const;
    void dessinerAnnotation( const CAnnotation& annotation,int indexAnnotation );
    CFileManager m_fileManager;
    QSet<int> m_imagesNonChargees;
    QString m_dossierImages;
    void sauvegarderClasses();
    void chargerClasses();
    void ajouterClasse();
    bool sauvegarderAnnotations(int indexImage);
    bool chargerAnnotations(int indexImage);
    void modifierAnnotation(  int indexAnnotation,const QRectF& rect );

    void supprimerAnnotation(int indexAnnotation);

    void naviguerImages(int direction);

    void actualiserIndicateur(int indexImage);

    void on_pushButtonAugmenter_clicked();
};
#endif // MAINWINDOW_H
