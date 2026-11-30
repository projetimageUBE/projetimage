#ifndef CTRANSFORMATION_H
#define CTRANSFORMATION_H

#include <memory>
#include <vector>
#include <opencv2/opencv.hpp>

struct BoundingBox {
    int classId = 0;
    cv::Rect box;
};

class CTransformation {
public:
    virtual ~CTransformation() = default;
    virtual void apply(cv::Mat &image, std::vector<BoundingBox> &boxes) const = 0;
};

class CFlipTransformation : public CTransformation {
public:
    explicit CFlipTransformation(int flipCode);
    void apply(cv::Mat &image, std::vector<BoundingBox> &boxes) const override;

private:
    int m_flipCode;
};

class CRotationTransformation : public CTransformation {
public:
    explicit CRotationTransformation(double angleDegreesClockwise);
    void apply(cv::Mat &image, std::vector<BoundingBox> &boxes) const override;

private:
    double m_angleDegrees;
};

class CScaleCropTransformation : public CTransformation {
public:
    CScaleCropTransformation(double scaleFactor, const cv::Rect &cropRect = cv::Rect());
    void apply(cv::Mat &image, std::vector<BoundingBox> &boxes) const override;

private:
    double m_scaleFactor;
    cv::Rect m_cropRect;
};

class CBrightnessContrastTransformation : public CTransformation {
public:
    CBrightnessContrastTransformation(double alpha, double beta);
    void apply(cv::Mat &image, std::vector<BoundingBox> &boxes) const override;

private:
    double m_alpha;
    double m_beta;
};

class CGaussianBlurTransformation : public CTransformation {
public:
    explicit CGaussianBlurTransformation(int kernelSize, double sigmaX = 0.0);
    void apply(cv::Mat &image, std::vector<BoundingBox> &boxes) const override;

private:
    int m_kernelSize;
    double m_sigmaX;
};

class CGaussianNoiseTransformation : public CTransformation {
public:
    CGaussianNoiseTransformation(double mean = 0.0, double stddev = 15.0);
    void apply(cv::Mat &image, std::vector<BoundingBox> &boxes) const override;

private:
    double m_mean;
    double m_stddev;
};

class CSaltPepperNoiseTransformation : public CTransformation {
public:
    explicit CSaltPepperNoiseTransformation(double noiseRatio = 0.02);
    void apply(cv::Mat &image, std::vector<BoundingBox> &boxes) const override;

private:
    double m_noiseRatio;
};

class CHueTransformation : public CTransformation {
public:
    explicit CHueTransformation(double hueShiftDegrees);
    void apply(cv::Mat &image, std::vector<BoundingBox> &boxes) const override;

private:
    double m_hueShiftDegrees;
};

class CTransformationPipeline {
public:
    void add(std::shared_ptr<CTransformation> t);
    void clear();
    void applyAll(cv::Mat &image, std::vector<BoundingBox> &boxes) const;

private:
    std::vector<std::shared_ptr<CTransformation>> m_steps;
};

#endif