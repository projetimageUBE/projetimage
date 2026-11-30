#include "mainwindow.h"
#include "cbaseimage.h"
#include "cfilemanager.h"
#include "cclasse.h"
#include "cannotation.h"
#include "ctransformation.h"
#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMap>
#include <QRandomGenerator>
#include <QString>
#include <QTextStream>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <map>
#include <memory>
#include <set>
#include <vector>
#include <opencv2/opencv.hpp>

namespace {

int runHeadlessBatch(const QString &configPath)
{
    QFile cfgFile(configPath);
    if (!cfgFile.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        std::cerr << "Cannot open config file: " << configPath.toStdString() << "\n";
        return 1;
    }

    QMap<QString, QString> cfg;
    QTextStream in(&cfgFile);
    while (!in.atEnd())
    {
        QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith('#'))
        {
            continue;
        }
        int eq = line.indexOf('=');
        if (eq > 0)
        {
            QString key = line.left(eq).trimmed();
            QString val = line.mid(eq + 1).trimmed();
            cfg.insert(key, val);
        }
    }

    QString inputDir = cfg.value("input_dir");
    QString outputDir = cfg.value("output_dir");
    int nVariants = std::max(1, cfg.value("variants", "3").toInt());
    int trainPct = std::clamp(cfg.value("train_percent", "80").toInt(), 0, 100);

    if (inputDir.isEmpty() || outputDir.isEmpty())
    {
        std::cerr << "Config must specify input_dir and output_dir\n";
        return 1;
    }

    CFileManager fileManager;
    std::vector<CClasse> classes;
    QString classesPath = QDir(inputDir).filePath("classes.txt");
    if (QFileInfo::exists(classesPath))
    {
        fileManager.chargerClasses(classesPath.toStdString(), classes);
    }

    std::map<int, QString> classNames;
    for (const auto &c : classes)
    {
        classNames[c.getID()] = QString::fromStdString(c.getnom());
    }

    QDir srcDir(inputDir);
    QFileInfoList imageFiles = srcDir.entryInfoList(
        {"*.jpg", "*.jpeg", "*.png", "*.bmp"},
        QDir::Files,
        QDir::Name
        );

    if (imageFiles.isEmpty())
    {
        std::cerr << "No images found in: " << inputDir.toStdString() << "\n";
        return 1;
    }

    QDir outDir(outputDir);
    outDir.mkpath("train");
    outDir.mkpath("val");

    if (!classes.empty())
    {
        fileManager.sauvegarderClasses(outDir.filePath("classes.txt").toStdString(), classes);
    }

    auto *rng = QRandomGenerator::global();
    std::map<int, int> imageCountPerClass;
    std::map<int, int> boxCountPerClass;
    int totalTrain = 0;
    int totalVal = 0;

    for (const QFileInfo &finfo : imageFiles)
    {
        cv::Mat srcMat = cv::imread(finfo.absoluteFilePath().toStdString(), cv::IMREAD_COLOR);
        if (srcMat.empty())
        {
            continue;
        }

        std::vector<BoundingBox> srcBoxes;
        QString txtSrc = finfo.absolutePath() + "/" + finfo.completeBaseName() + ".txt";
        if (QFileInfo::exists(txtSrc))
        {
            std::vector<CAnnotation> anns;
            if (fileManager.chargerYOLO(txtSrc.toStdString(), anns, srcMat.cols, srcMat.rows))
            {
                for (const auto &ann : anns)
                {
                    int x = static_cast<int>(std::round(ann.getX()));
                    int y = static_cast<int>(std::round(ann.getY()));
                    int w = static_cast<int>(std::round(ann.getWidth()));
                    int h = static_cast<int>(std::round(ann.getHeight()));
                    if (w > 0 && h > 0)
                    {
                        srcBoxes.push_back({ann.getClassId(), cv::Rect(x, y, w, h)});
                    }
                }
            }
        }

        for (int v = 0; v < nVariants; ++v)
        {
            cv::Mat outMat = srcMat.clone();
            std::vector<BoundingBox> outBoxes = srcBoxes;

            int flipMode = rng->bounded(3) - 1;
            double angle = (rng->bounded(241) - 120) / 10.0;
            double scale = (rng->bounded(26) + 90) / 100.0;
            double alpha = (rng->bounded(51) + 80) / 100.0;
            double beta = rng->bounded(61) - 30.0;
            int blurK = (rng->bounded(6) * 2) + 1;
            double noiseStd = static_cast<double>(rng->bounded(21));
            double hueShift = static_cast<double>(rng->bounded(71) - 35);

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
            for (const auto &b : outBoxes)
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

            fileManager.sauvgardeYOLO(txtOutPath.toStdString(), yoloAnns, outMat.cols, outMat.rows);
        }
    }

    QFile summaryFile(outDir.filePath("summary_classes.txt"));
    if (summaryFile.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        QTextStream out(&summaryFile);
        out << "Train images: " << totalTrain << "\n";
        out << "Val images: " << totalVal << "\n";
        out << "ClassId;ClassName;ImagesCount;BoxesCount\n";
        for (const auto &pair : imageCountPerClass)
        {
            int cid = pair.first;
            auto it = classNames.find(cid);
            QString cname = (it != classNames.end()) ? it->second : "Inconnue";
            out << cid << ";" << cname << ";" << pair.second << ";" << boxCountPerClass[cid] << "\n";
        }
    }

    std::cout << "Done. Train: " << totalTrain << " | Val: " << totalVal << "\n";
    return 0;
}

} // namespace

int main(int argc, char *argv[])
{
    for (int i = 1; i < argc; ++i)
    {
        if (QString(argv[i]) == "--config" && i + 1 < argc)
        {
            QCoreApplication coreApp(argc, argv);
            return runHeadlessBatch(QString::fromLocal8Bit(argv[i + 1]));
        }
    }

    QApplication a(argc, argv);
    MainWindow w;
    w.show();
    return QApplication::exec();
}