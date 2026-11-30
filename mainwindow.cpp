#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <QFileDialog>
#include <QPushButton>
#include <QDir>
#include <QFileInfo>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QPixmap>
#include <QListWidget>
#include "cimageview.h"
#include "cannotation.h"
#include "ctransformation.h"
#include <QDebug>
#include <QPen>
#include <QGraphicsTextItem>
#include <QFont>
#include <QInputDialog>
#include <QMessageBox>
#include <QLineEdit>
#include <QGraphicsRectItem>
#include <QBrush>
#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QSpinBox>
#include <QLabel>
#include <QPainter>
#include <QImage>
#include <QRandomGenerator>
#include <QFile>
#include <QTextStream>
#include <map>
#include <cmath>
#include <memory>
#include <vector>
#include <opencv2/opencv.hpp>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    connect(ui->pushButtonAugmenter, &QPushButton::clicked, this, &MainWindow::on_pushButtonAugmenter_clicked);
    connect(
        ui->btnAddClass,
        &QPushButton::clicked,
        this,
        &MainWindow::ajouterClasse
        );

    for (const CClasse& classe : m_classes)
    {
        ui->comboclasses->addItem(
            QString::fromStdString(classe.getnom()),
            classe.getID()
            );
    }

    m_scene = new QGraphicsScene(this);


    ui->graphicsView->setScene(m_scene);
    connect(ui->btnOpenFolder, &QPushButton::clicked,   this,   [this]()
            {
                QString dossier = QFileDialog::getExistingDirectory(
                    this,
                    "Choisir un dossier d'images"
                    );


                if (!dossier.isEmpty())
                {
                    m_dossierImages = dossier;

                    chargerClasses();
                    ui->listimages->clear();


                    m_imagesNonChargees.clear();
                    m_baseImages = CBaseimage();

                    QDir dir(dossier);

                    QStringList filtres = {
                        "*.jpg", "*.jpeg", "*.png", "*.bmp"
                    };

                    QFileInfoList fichiers = dir.entryInfoList(
                        filtres,
                        QDir::Files,
                        QDir::Name
                        );

                    for (const QFileInfo& fichier : fichiers)
                    {
                        m_baseImages.ajouterImage(
                            fichier.absoluteFilePath().toStdString()
                            );
                        int index = m_baseImages.getNombreImages() - 1;


                        if (!chargerAnnotations(index))
                        {
                            m_imagesNonChargees.insert(index);

                            QMessageBox::warning(
                                this,
                                "Erreur",
                                "Impossible de charger les annotations de "
                                    + fichier.fileName()
                                );

                        }

                        ui->listimages->addItem(fichier.fileName());
                    }

                    qDebug() << "Nombre d'images :"
                             << m_baseImages.getNombreImages();
                }

            });

    connect(ui->listimages,
            &QListWidget::currentRowChanged,
            this,
            &MainWindow::afficherImage);
    connect(ui->graphicsView,
            &CImageView::rectangleCreated,
            this,
            &MainWindow::ajouterAnnotation);
    connect(
        ui->graphicsView,
        &CImageView::rectangleModified,
        this,
        &MainWindow::modifierAnnotation
        );

    connect(
        ui->graphicsView,
        &CImageView::rectangleDeleted,
        this,
        &MainWindow::supprimerAnnotation
        );

    connect(
        ui->graphicsView,
        &CImageView::navigationRequested,
        this,
        &MainWindow::naviguerImages
        );
}


MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::afficherImage(int index)
{
    if (index < 0 ||
        index >= m_baseImages.getNombreImages())
    {
        m_scene->clear();
        return;
    }

    std::string chemin = m_baseImages.getImage(index);

    QPixmap image(QString::fromStdString(chemin));

    if (image.isNull())
        return;

    m_scene->clear();

    m_scene->addPixmap(image);

    const std::vector<CAnnotation> annotations =
        m_baseImages.getAnnotations(index);

    for (int i = 0; i < static_cast<int>(annotations.size()); i++)
    {
        dessinerAnnotation(annotations[i], i);
    }

    m_scene->setSceneRect(image.rect());

    ui->graphicsView->fitInView(
        m_scene->sceneRect(),
        Qt::KeepAspectRatio
        );
}



void MainWindow::ajouterAnnotation(const QRectF& rect)
{
    int index = ui->listimages->currentRow();

    if (index < 0 ||
        index >= m_baseImages.getNombreImages())
    {
        return;
    }

    if (ui->comboclasses->currentIndex() == -1)
    {
        QMessageBox::warning(
            this,
            "Attention",
            "Veuillez ajouter une classe."
            );

        afficherImage(index);
        return;
    }
    int classID = ui->comboclasses->currentData().toInt();

    CAnnotation annotation(
        classID,
        rect.x(),
        rect.y(),
        rect.width(),
        rect.height()
        );


    m_baseImages.ajouterAnnotation(index, annotation);
    if (!sauvegarderAnnotations(index))
    {
        QMessageBox::warning(
            this,
            "Erreur",
            "Impossible de sauvegarder les annotations."
            );
    }

    qDebug() << "Annotation ajoutee !";

    qDebug() << "Nombre d'annotations :"
             << m_baseImages.getAnnotations(index).size();
    afficherImage(index);
}


QColor MainWindow::couleurClasse(int classId) const
{
    int teinte = (classId * 137) % 360;

    return QColor::fromHsv(teinte, 230, 255);
}


QString MainWindow::nomClasse(int classId) const
{
    for (const CClasse& classe : m_classes)
    {
        if (classe.getID() == classId)
        {
            return QString::fromStdString(
                classe.getnom()
                );
        }
    }

    return "Inconnue";
}

void MainWindow::dessinerAnnotation(
    const CAnnotation& annotation,
    int indexAnnotation)
{
    int classId = annotation.getClassId();

    QColor couleur = couleurClasse(classId);

    QPen stylo(couleur, 2);
    stylo.setCosmetic(true);

    QGraphicsRectItem* rectangle = m_scene->addRect(
        annotation.getX(),
        annotation.getY(),
        annotation.getWidth(),
        annotation.getHeight(),
        stylo
        );

    rectangle->setFlag(
        QGraphicsItem::ItemIsSelectable, true
        );

    rectangle->setData(0, indexAnnotation);

    QGraphicsTextItem* texte =
        new QGraphicsTextItem(
            nomClasse(classId), rectangle
            );

    texte->setDefaultTextColor(couleur);

    texte->setFont(QFont("Arial", 12, QFont::Bold));

    texte->setFlag(
        QGraphicsItem::ItemIgnoresTransformations
        );

    texte->setPos(
        annotation.getX(),
        annotation.getY()
        );
}
void MainWindow::ajouterClasse()
{
    if (m_dossierImages.isEmpty())
    {
        QMessageBox::warning(
            this,
            "Attention",
            "Veuillez ouvrir un dossier d'images."
            );

        return;
    }

    QString cheminFichier =
        QDir(m_dossierImages).filePath("classes.txt");

    if (QFileInfo::exists(cheminFichier) && m_classes.empty())
    {
        QMessageBox::warning(
            this,
            "Attention",
            "Vérifiez le fichier classes.txt avant d'ajouter une classe."
            );

        return;
    }
    bool ok;

    QString nom = QInputDialog::getText(
        this,
        "Nouvelle classe",
        "Entrez le nom de la classe :",
        QLineEdit::Normal,
        "",
        &ok
        );

    nom = nom.trimmed();

    if (!ok || nom.isEmpty())
        return;

    for (const CClasse& classe : m_classes)
    {
        if (QString::fromStdString(classe.getnom())
                .compare(nom, Qt::CaseInsensitive) == 0)
        {
            QMessageBox::warning(
                this,
                "Attention",
                "Cette classe existe déjà."
                );

            return;
        }
    }

    int id = m_classes.size();

    m_classes.emplace_back(id, nom.toStdString());

    ui->comboclasses->addItem(nom, id);

    ui->comboclasses->setCurrentIndex(
        ui->comboclasses->count() - 1
        );
    sauvegarderClasses();
}

void MainWindow::sauvegarderClasses()
{
    if (m_dossierImages.isEmpty())
        return;

    QString cheminFichier =
        QDir(m_dossierImages).filePath("classes.txt");

    bool resultat = m_fileManager.sauvegarderClasses(
        cheminFichier.toStdString(),
        m_classes
        );

    if (!resultat)
    {
        QMessageBox::warning(
            this,
            "Erreur",
            "Impossible de sauvegarder les classes."
            );
    }
}

void MainWindow::chargerClasses()
{
    m_classes.clear();
    ui->comboclasses->clear();

    QString cheminFichier =
        QDir(m_dossierImages).filePath("classes.txt");

    if (!QFileInfo::exists(cheminFichier))
        return;

    bool resultat = m_fileManager.chargerClasses(
        cheminFichier.toStdString(),
        m_classes
        );

    if (!resultat)
    {
        QMessageBox::warning(
            this,
            "Erreur",
            "Impossible de charger les classes."
            );

        return;
    }

    for (const CClasse& classe : m_classes)
    {
        ui->comboclasses->addItem(
            QString::fromStdString(classe.getnom()),
            classe.getID()
            );
    }
}
bool MainWindow::sauvegarderAnnotations(int indexImage)
{
    if (indexImage < 0 ||
        indexImage >= m_baseImages.getNombreImages())
        return false;

    QString cheminImage = QString::fromStdString(
        m_baseImages.getImage(indexImage)
        );

    QPixmap image(cheminImage);

    if (image.isNull())
        return false;

    QFileInfo info(cheminImage);

    QString cheminFichier = info.absolutePath()
                            + "/" + info.completeBaseName() + ".txt";

    return m_fileManager.sauvgardeYOLO(
        cheminFichier.toStdString(),
        m_baseImages.getAnnotations(indexImage),
        image.width(),
        image.height()
        );
}

bool MainWindow::chargerAnnotations(int indexImage)
{
    if (indexImage < 0 ||
        indexImage >= m_baseImages.getNombreImages())
        return false;

    QString cheminImage = QString::fromStdString(
        m_baseImages.getImage(indexImage)
        );

    QPixmap image(cheminImage);

    if (image.isNull())
        return false;

    QFileInfo info(cheminImage);

    QString cheminFichier = info.absolutePath()
                            + "/" + info.completeBaseName() + ".txt";

    if (!QFileInfo::exists(cheminFichier))
        return true;

    std::vector<CAnnotation> annotations;

    bool resultat = m_fileManager.chargerYOLO(
        cheminFichier.toStdString(),
        annotations,
        image.width(),
        image.height()
        );

    if (!resultat)
        return false;

    for (const CAnnotation& annotation : annotations)
    {
        if (annotation.getClassId() < 0 ||
            annotation.getClassId() >=
                static_cast<int>(m_classes.size()))
            return false;
    }

    for (const CAnnotation& annotation : annotations)
    {
        m_baseImages.ajouterAnnotation(
            indexImage,
            annotation
            );
    }

    return true;
}
void MainWindow::modifierAnnotation(
    int indexAnnotation,
    const QRectF& rect)
{
    int indexImage = ui->listimages->currentRow();

    if (indexImage < 0 ||
        indexImage >= m_baseImages.getNombreImages())
        return;

    std::vector<CAnnotation> annotations =
        m_baseImages.getAnnotations(indexImage);

    if (indexAnnotation < 0 ||
        indexAnnotation >=
            static_cast<int>(annotations.size()))
        return;

    CAnnotation annotation =
        annotations[indexAnnotation];

    annotation.setPosition(
        rect.x(),
        rect.y()
        );

    annotation.setSize(
        rect.width(),
        rect.height()
        );

    m_baseImages.modifierAnnotation(
        indexImage,
        indexAnnotation,
        annotation
        );

    if (!sauvegarderAnnotations(indexImage))
    {
        QMessageBox::warning(
            this,
            "Erreur",
            "Impossible de sauvegarder la modification."
            );
    }

    actualiserIndicateur(indexImage);
}
void MainWindow::supprimerAnnotation(int indexAnnotation)
{
    int indexImage = ui->listimages->currentRow();

    if (indexImage < 0 ||
        indexImage >= m_baseImages.getNombreImages())
        return;

    if (indexAnnotation < 0 ||
        indexAnnotation >= static_cast<int>(
            m_baseImages.getAnnotations(indexImage).size()))
        return;

    m_baseImages.supprimerAnnotation(
        indexImage,
        indexAnnotation
        );

    if (!sauvegarderAnnotations(indexImage))
    {
        QMessageBox::warning(
            this,
            "Erreur",
            "Impossible de sauvegarder la suppression."
            );
    }

    afficherImage(indexImage);

    actualiserIndicateur(indexImage);
}

void MainWindow::actualiserIndicateur(int indexImage)
{
    if (indexImage < 0 ||
        indexImage >= ui->listimages->count() ||
        indexImage >= m_baseImages.getNombreImages())
        return;

    QListWidgetItem* item =
        ui->listimages->item(indexImage);

    int nombreAnnotations =
        m_baseImages.getAnnotations(indexImage).size();

    QFileInfo info(
        QString::fromStdString(
            m_baseImages.getImage(indexImage)
            )
        );

    if (m_imagesNonChargees.contains(indexImage))
    {
        item->setText(info.fileName() + " - Erreur");
        item->setForeground(QBrush(Qt::red));
    }
    else if (nombreAnnotations > 0)
    {
        item->setText(
            info.fileName() + " - Annotee (" +
            QString::number(nombreAnnotations) + ")"
            );

        item->setForeground(
            QBrush(QColor(0, 150, 0))
            );
    }
    else
    {
        item->setText(
            info.fileName() + " - Non annotee"
            );

        item->setForeground(QBrush(Qt::gray));
    }
}
void MainWindow::naviguerImages(int direction)
{
    int indexActuel = ui->listimages->currentRow();

    int nouvelIndex = indexActuel + direction;

    if (nouvelIndex >= 0 &&
        nouvelIndex < ui->listimages->count())
    {
        ui->listimages->setCurrentRow(nouvelIndex);
    }
}
void MainWindow::onPushButtonClicked()
{

}

void MainWindow::on_pushButtonAugmenter_clicked()
{
    if (m_baseImages.getNombreImages() <= 0)
    {
        QMessageBox::warning(
            this,
            "Attention",
            "Veuillez ouvrir un dossier d'images avant d'appliquer l'augmentation."
            );
        return;
    }

    QMessageBox modeBox(this);
    modeBox.setWindowTitle("Mode d'augmentation");
    modeBox.setText("Choisissez le mode d'augmentation :");
    auto *btnPreview = modeBox.addButton("Aperçu et 1 image", QMessageBox::AcceptRole);
    auto *btnBatch = modeBox.addButton("Génération par lot (N variantes)", QMessageBox::ActionRole);
    modeBox.addButton(QMessageBox::Cancel);
    modeBox.exec();

    if (modeBox.clickedButton() == nullptr || modeBox.clickedButton()->text() == "Annuler")
    {
        return;
    }

    auto *rng = QRandomGenerator::global();

    auto sampleVariant = [&](const cv::Mat &srcMat,
                             const std::vector<BoundingBox> &srcBoxes,
                             cv::Mat &outMat,
                             std::vector<BoundingBox> &outBoxes,
                             QString &summary) {
        outMat = srcMat.clone();
        outBoxes = srcBoxes;

        int flipMode = rng->bounded(3) - 1;
        double angle = (rng->bounded(241) - 120) / 10.0;
        double scale = (rng->bounded(26) + 90) / 100.0;
        double alpha = (rng->bounded(51) + 80) / 100.0;
        double beta = rng->bounded(61) - 30.0;
        int blurK = (rng->bounded(6) * 2) + 1;
        double noiseStd = (rng->bounded(21)) * 1.0;
        double hueShift = rng->bounded(71) - 35.0;

        cv::Rect cropRect;
        if (scale > 1.0)
        {
            int scaledW = static_cast<int>(std::round(outMat.cols * scale));
            int scaledH = static_cast<int>(std::round(outMat.rows * scale));
            int maxX = std::max(0, scaledW - outMat.cols);
            int maxY = std::max(0, scaledH - outMat.rows);
            int cx = maxX > 0 ? rng->bounded(maxX + 1) : 0;
            int cy = maxY > 0 ? rng->bounded(maxY + 1) : 0;
            cropRect = cv::Rect(cx, cy, outMat.cols, outMat.rows);
        }

        CTransformationPipeline pipeline;
        pipeline.add(std::make_shared<CFlipTransformation>(flipMode));
        pipeline.add(std::make_shared<CRotationTransformation>(angle));
        pipeline.add(std::make_shared<CScaleCropTransformation>(scale, cropRect));
        pipeline.add(std::make_shared<CBrightnessContrastTransformation>(alpha, beta));
        if (blurK > 1)
        {
            pipeline.add(std::make_shared<CGaussianBlurTransformation>(blurK));
        }
        if (noiseStd > 0.0)
        {
            pipeline.add(std::make_shared<CGaussianNoiseTransformation>(0.0, noiseStd));
        }
        pipeline.add(std::make_shared<CHueTransformation>(hueShift));

        pipeline.applyAll(outMat, outBoxes);

        QString flipLabel = (flipMode == 1) ? "H" : (flipMode == 0) ? "V" : "HV";
        summary = QString("Tirage — Miroir: %1 | Rot: %2° | Échelle: %3 | Contraste: %4 | Flou: %5 | Bruit: %6 | Teinte: %7°")
                      .arg(flipLabel)
                      .arg(angle, 0, 'f', 1)
                      .arg(scale, 0, 'f', 2)
                      .arg(alpha, 0, 'f', 2)
                      .arg(blurK)
                      .arg(noiseStd, 0, 'f', 0)
                      .arg(hueShift, 0, 'f', 0);
    };

    if (modeBox.clickedButton() == btnPreview)
    {
        int indexImage = ui->listimages->currentRow();
        if (indexImage < 0 || indexImage >= m_baseImages.getNombreImages())
        {
            QMessageBox::warning(
                this,
                "Attention",
                "Veuillez sélectionner une image avant d'appliquer l'aperçu."
                );
            return;
        }

        QString cheminSource = QString::fromStdString(m_baseImages.getImage(indexImage));
        cv::Mat sourceMat = cv::imread(cheminSource.toStdString(), cv::IMREAD_COLOR);
        if (sourceMat.empty())
        {
            QMessageBox::warning(
                this,
                "Erreur",
                "Impossible de charger l'image avec OpenCV."
                );
            return;
        }

        std::vector<BoundingBox> initialBoxes;
        const std::vector<CAnnotation> annotationsSource = m_baseImages.getAnnotations(indexImage);
        initialBoxes.reserve(annotationsSource.size());
        for (const CAnnotation& ann : annotationsSource)
        {
            int x = static_cast<int>(std::round(ann.getX()));
            int y = static_cast<int>(std::round(ann.getY()));
            int w = static_cast<int>(std::round(ann.getWidth()));
            int h = static_cast<int>(std::round(ann.getHeight()));
            if (w > 0 && h > 0)
            {
                initialBoxes.push_back({ ann.getClassId(), cv::Rect(x, y, w, h) });
            }
        }

        auto renderPreviewPixmap = [&](const cv::Mat &mat, const std::vector<BoundingBox> &boxes) -> QPixmap {
            cv::Mat rgb;
            cv::cvtColor(mat, rgb, cv::COLOR_BGR2RGB);
            QImage qimg(rgb.data, rgb.cols, rgb.rows, static_cast<int>(rgb.step), QImage::Format_RGB888);
            QPixmap px = QPixmap::fromImage(qimg.copy());

            QPainter painter(&px);
            painter.setFont(QFont("Arial", 12, QFont::Bold));
            for (const BoundingBox &b : boxes)
            {
                if (b.box.width > 0 && b.box.height > 0)
                {
                    QColor c = couleurClasse(b.classId);
                    painter.setPen(QPen(c, 2));
                    painter.drawRect(b.box.x, b.box.y, b.box.width, b.box.height);
                    painter.drawText(b.box.x, std::max(14, b.box.y - 4), nomClasse(b.classId));
                }
            }
            painter.end();
            return px.scaled(760, 480, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        };

        cv::Mat chosenMat;
        std::vector<BoundingBox> chosenBoxes;
        QString chosenSummary;
        sampleVariant(sourceMat, initialBoxes, chosenMat, chosenBoxes, chosenSummary);

        QDialog dlg(this);
        dlg.setWindowTitle("Prévisualisation de l'augmentation");
        dlg.resize(800, 600);

        auto *layout = new QVBoxLayout(&dlg);
        auto *imgLabel = new QLabel(&dlg);
        imgLabel->setAlignment(Qt::AlignCenter);
        imgLabel->setPixmap(renderPreviewPixmap(chosenMat, chosenBoxes));

        auto *infoLabel = new QLabel(chosenSummary, &dlg);
        infoLabel->setWordWrap(true);

        auto *btnRow = new QHBoxLayout();
        auto *btnReroll = new QPushButton("Nouveau tirage", &dlg);
        auto *btnGenerate = new QPushButton("Générer", &dlg);
        auto *btnCancel = new QPushButton("Annuler", &dlg);
        btnRow->addWidget(btnReroll);
        btnRow->addStretch();
        btnRow->addWidget(btnGenerate);
        btnRow->addWidget(btnCancel);

        layout->addWidget(imgLabel, 1);
        layout->addWidget(infoLabel);
        layout->addLayout(btnRow);

        connect(btnReroll, &QPushButton::clicked, &dlg, [&]() {
            sampleVariant(sourceMat, initialBoxes, chosenMat, chosenBoxes, chosenSummary);
            imgLabel->setPixmap(renderPreviewPixmap(chosenMat, chosenBoxes));
            infoLabel->setText(chosenSummary);
        });
        connect(btnGenerate, &QPushButton::clicked, &dlg, &QDialog::accept);
        connect(btnCancel, &QPushButton::clicked, &dlg, &QDialog::reject);

        if (dlg.exec() != QDialog::Accepted)
        {
            return;
        }

        QFileInfo infoSource(cheminSource);
        QString dossierSortie = m_dossierImages.isEmpty() ? infoSource.absolutePath() : m_dossierImages;
        QString cheminSortie = QDir(dossierSortie).filePath(
            infoSource.completeBaseName() + "_aug.png"
            );

        int suffixe = 1;
        while (QFileInfo::exists(cheminSortie))
        {
            cheminSortie = QDir(dossierSortie).filePath(
                infoSource.completeBaseName() + "_aug_" + QString::number(suffixe++) + ".png"
                );
        }

        if (!cv::imwrite(cheminSortie.toStdString(), chosenMat))
        {
            QMessageBox::warning(
                this,
                "Erreur",
                "Impossible d'enregistrer l'image augmentée."
                );
            return;
        }

        m_baseImages.ajouterImage(cheminSortie.toStdString());
        int nouvelIndex = m_baseImages.getNombreImages() - 1;

        for (const BoundingBox& b : chosenBoxes)
        {
            if (b.box.width > 0 && b.box.height > 0)
            {
                m_baseImages.ajouterAnnotation(
                    nouvelIndex,
                    CAnnotation(
                        b.classId,
                        static_cast<double>(b.box.x),
                        static_cast<double>(b.box.y),
                        static_cast<double>(b.box.width),
                        static_cast<double>(b.box.height)
                        )
                    );
            }
        }

        QFileInfo infoSortie(cheminSortie);
        ui->listimages->addItem(infoSortie.fileName());

        if (!sauvegarderAnnotations(nouvelIndex))
        {
            QMessageBox::warning(
                this,
                "Attention",
                "Image augmentée créée, mais impossible de sauvegarder le fichier YOLO."
                );
        }

        actualiserIndicateur(nouvelIndex);
        ui->listimages->setCurrentRow(nouvelIndex);

        QMessageBox::information(
            this,
            "Augmentation terminée",
            "Nouvelle image créée : " + infoSortie.fileName()
            );
        return;
    }

    QDialog cfgDlg(this);
    cfgDlg.setWindowTitle("Paramètres de génération par lot");
    auto *form = new QFormLayout(&cfgDlg);
    auto *spinN = new QSpinBox(&cfgDlg);
    spinN->setRange(1, 50);
    spinN->setValue(3);

    auto *spinTrain = new QSpinBox(&cfgDlg);
    spinTrain->setRange(0, 100);
    spinTrain->setValue(80);
    spinTrain->setSuffix(" %");

    form->addRow("Variantes par image (N) :", spinN);
    form->addRow("Répartition apprentissage (train) :", spinTrain);

    auto *btns = new QHBoxLayout();
    auto *btnOk = new QPushButton("Lancer", &cfgDlg);
    auto *btnNo = new QPushButton("Annuler", &cfgDlg);
    btns->addStretch();
    btns->addWidget(btnOk);
    btns->addWidget(btnNo);
    form->addRow(btns);

    connect(btnOk, &QPushButton::clicked, &cfgDlg, &QDialog::accept);
    connect(btnNo, &QPushButton::clicked, &cfgDlg, &QDialog::reject);

    if (cfgDlg.exec() != QDialog::Accepted)
    {
        return;
    }

    QString outBase = QFileDialog::getExistingDirectory(
        this,
        "Choisir le dossier de sortie de la base augmentée"
        );
    if (outBase.isEmpty())
    {
        return;
    }

    int nVariants = spinN->value();
    int trainPct = spinTrain->value();

    QDir outDir(outBase);
    outDir.mkpath("train");
    outDir.mkpath("val");

    if (!m_classes.empty())
    {
        m_fileManager.sauvegarderClasses(
            outDir.filePath("classes.txt").toStdString(),
            m_classes
            );
    }

    std::map<int, int> imageCountPerClass;
    std::map<int, int> boxCountPerClass;
    int totalTrain = 0;
    int totalVal = 0;

    int nbImages = m_baseImages.getNombreImages();
    for (int idx = 0; idx < nbImages; ++idx)
    {
        QString srcPath = QString::fromStdString(m_baseImages.getImage(idx));
        cv::Mat srcMat = cv::imread(srcPath.toStdString(), cv::IMREAD_COLOR);
        if (srcMat.empty())
        {
            continue;
        }

        std::vector<BoundingBox> srcBoxes;
        const std::vector<CAnnotation> anns = m_baseImages.getAnnotations(idx);
        srcBoxes.reserve(anns.size());
        for (const CAnnotation& ann : anns)
        {
            int x = static_cast<int>(std::round(ann.getX()));
            int y = static_cast<int>(std::round(ann.getY()));
            int w = static_cast<int>(std::round(ann.getWidth()));
            int h = static_cast<int>(std::round(ann.getHeight()));
            if (w > 0 && h > 0)
            {
                srcBoxes.push_back({ ann.getClassId(), cv::Rect(x, y, w, h) });
            }
        }

        QFileInfo finfo(srcPath);
        for (int v = 0; v < nVariants; ++v)
        {
            cv::Mat outMat;
            std::vector<BoundingBox> outBoxes;
            QString unusedSummary;
            sampleVariant(srcMat, srcBoxes, outMat, outBoxes, unusedSummary);

            bool isTrain = static_cast<int>(rng->bounded(100)) < trainPct;
            QString splitName = isTrain ? "train" : "val";
            if (isTrain)
            {
                ++totalTrain;
            }
            else
            {
                ++totalVal;
            }

            QString baseName = finfo.completeBaseName() + "_aug_" + QString::number(v + 1);
            QString imgOutPath = outDir.filePath(splitName + "/" + baseName + ".png");
            QString txtOutPath = outDir.filePath(splitName + "/" + baseName + ".txt");

            cv::imwrite(imgOutPath.toStdString(), outMat);

            std::vector<CAnnotation> yoloAnns;
            std::set<int> classesInImage;
            for (const BoundingBox& b : outBoxes)
            {
                if (b.box.width > 0 && b.box.height > 0)
                {
                    yoloAnns.emplace_back(
                        b.classId,
                        static_cast<double>(b.box.x),
                        static_cast<double>(b.box.y),
                        static_cast<double>(b.box.width),
                        static_cast<double>(b.box.height)
                        );
                    boxCountPerClass[b.classId]++;
                    classesInImage.insert(b.classId);
                }
            }
            for (int cid : classesInImage)
            {
                imageCountPerClass[cid]++;
            }

            m_fileManager.sauvgardeYOLO(
                txtOutPath.toStdString(),
                yoloAnns,
                outMat.cols,
                outMat.rows
                );
        }
    }

    QFile summaryFile(outDir.filePath("summary_classes.txt"));
    if (summaryFile.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        QTextStream out(&summaryFile);
        out << "Train images: " << totalTrain << "\n";
        out << "Val images: " << totalVal << "\n";
        out << "ClassId;ClassName;ImagesCount;BoxesCount\n";
        for (const auto& pair : imageCountPerClass)
        {
            int cid = pair.first;
            out << cid << ";"
                << nomClasse(cid) << ";"
                << pair.second << ";"
                << boxCountPerClass[cid] << "\n";
        }
    }

    QPixmap histPx(720, 420);
    histPx.fill(Qt::white);
    QPainter hp(&histPx);
    hp.setRenderHint(QPainter::Antialiasing);
    hp.setPen(Qt::black);
    hp.setFont(QFont("Arial", 13, QFont::Bold));
    hp.drawText(20, 30, QString("Histogramme par classe (Train: %1 | Val: %2)").arg(totalTrain).arg(totalVal));

    int maxVal = 1;
    for (const auto& pair : imageCountPerClass)
    {
        if (pair.second > maxVal)
        {
            maxVal = pair.second;
        }
    }

    int baseY = 350;
    int maxBarH = 270;
    int xPos = 60;
    int barW = 55;
    int gap = 35;

    hp.setFont(QFont("Arial", 10));
    for (const auto& pair : imageCountPerClass)
    {
        int cid = pair.first;
        int cnt = pair.second;
        int barH = static_cast<int>(std::round((static_cast<double>(cnt) / maxVal) * maxBarH));
        QColor col = couleurClasse(cid);

        hp.fillRect(xPos, baseY - barH, barW, barH, col);
        hp.setPen(Qt::black);
        hp.drawRect(xPos, baseY - barH, barW, barH);
        hp.drawText(xPos, baseY - barH - 6, QString::number(cnt));
        hp.drawText(xPos - 5, baseY + 18, nomClasse(cid).left(10));

        xPos += barW + gap;
    }
    hp.end();

    QDialog histDlg(this);
    histDlg.setWindowTitle("Récapitulatif et histogramme des classes");
    histDlg.resize(750, 470);
    auto *hLay = new QVBoxLayout(&histDlg);
    auto *hLbl = new QLabel(&histDlg);
    hLbl->setPixmap(histPx);
    auto *btnClose = new QPushButton("Fermer", &histDlg);
    hLay->addWidget(hLbl);
    hLay->addWidget(btnClose);
    connect(btnClose, &QPushButton::clicked, &histDlg, &QDialog::accept);
    histDlg.exec();
}