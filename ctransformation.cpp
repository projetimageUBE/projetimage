#include "ctransformation.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace {

std::vector<BoundingBox> clipAndFilterBoxes(const std::vector<BoundingBox> &boxes,
                                            const cv::Size &imgSize) {
    std::vector<BoundingBox> out;
    cv::Rect bounds(0, 0, imgSize.width, imgSize.height);
    for (const auto &b : boxes) {
        cv::Rect clipped = b.box & bounds;
        if (clipped.width > 1 && clipped.height > 1) {
            out.push_back({b.classId, clipped});
        }
    }
    return out;
}

std::vector<BoundingBox> transformBoxesAffine(const std::vector<BoundingBox> &boxes,
                                              const cv::Mat &m,
                                              const cv::Size &imgSize) {
    std::vector<BoundingBox> out;
    cv::Rect bounds(0, 0, imgSize.width, imgSize.height);
    for (const auto &b : boxes) {
        std::vector<cv::Point2f> pts = {
            {static_cast<float>(b.box.x), static_cast<float>(b.box.y)},
            {static_cast<float>(b.box.x + b.box.width), static_cast<float>(b.box.y)},
            {static_cast<float>(b.box.x + b.box.width), static_cast<float>(b.box.y + b.box.height)},
            {static_cast<float>(b.box.x), static_cast<float>(b.box.y + b.box.height)}
        };
        std::vector<cv::Point2f> dst;
        cv::transform(pts, dst, m);
        cv::Rect clipped = cv::boundingRect(dst) & bounds;
        if (clipped.width > 1 && clipped.height > 1) {
            out.push_back({b.classId, clipped});
        }
    }
    return out;
}

} // namespace

CFlipTransformation::CFlipTransformation(int flipCode) : m_flipCode(flipCode) {}

void CFlipTransformation::apply(cv::Mat &image, std::vector<BoundingBox> &boxes) const {
    if (image.empty()) return;
    cv::flip(image, image, m_flipCode);

    std::vector<BoundingBox> updated;
    for (auto &b : boxes) {
        int x = b.box.x;
        int y = b.box.y;
        int w = b.box.width;
        int h = b.box.height;
        if (m_flipCode == 1 || m_flipCode == -1) x = image.cols - (x + w);
        if (m_flipCode == 0 || m_flipCode == -1) y = image.rows - (y + h);
        updated.push_back({b.classId, cv::Rect(x, y, w, h)});
    }
    boxes = clipAndFilterBoxes(updated, image.size());
}

CRotationTransformation::CRotationTransformation(double angleDegreesClockwise)
    : m_angleDegrees(angleDegreesClockwise) {}

void CRotationTransformation::apply(cv::Mat &image, std::vector<BoundingBox> &boxes) const {
    if (image.empty()) return;
    cv::Point2f center(image.cols / 2.0f, image.rows / 2.0f);
    cv::Mat rot = cv::getRotationMatrix2D(center, -m_angleDegrees, 1.0);
    cv::warpAffine(image, image, rot, image.size());
    boxes = transformBoxesAffine(boxes, rot, image.size());
}

CScaleCropTransformation::CScaleCropTransformation(double scaleFactor, const cv::Rect &cropRect)
    : m_scaleFactor(scaleFactor), m_cropRect(cropRect) {}

void CScaleCropTransformation::apply(cv::Mat &image, std::vector<BoundingBox> &boxes) const {
    if (image.empty() || m_scaleFactor <= 0.0) return;

    cv::resize(image, image, cv::Size(), m_scaleFactor, m_scaleFactor);
    cv::Mat scaleMat = cv::Mat::zeros(2, 3, CV_64F);
    scaleMat.at<double>(0, 0) = m_scaleFactor;
    scaleMat.at<double>(1, 1) = m_scaleFactor;
    boxes = transformBoxesAffine(boxes, scaleMat, image.size());

    if (m_cropRect.width > 0 && m_cropRect.height > 0) {
        cv::Rect roi = m_cropRect & cv::Rect(0, 0, image.cols, image.rows);
        if (roi.width > 0 && roi.height > 0) {
            image = image(roi).clone();
            std::vector<BoundingBox> shifted;
            for (const auto &b : boxes) {
                shifted.push_back({b.classId, cv::Rect(b.box.x - roi.x, b.box.y - roi.y, b.box.width, b.box.height)});
            }
            boxes = clipAndFilterBoxes(shifted, image.size());
        }
    }
}

CBrightnessContrastTransformation::CBrightnessContrastTransformation(double alpha, double beta)
    : m_alpha(alpha), m_beta(beta) {}

void CBrightnessContrastTransformation::apply(cv::Mat &image, std::vector<BoundingBox> &) const {
    if (image.empty()) return;
    image.convertTo(image, image.type(), m_alpha, m_beta);
}

CGaussianBlurTransformation::CGaussianBlurTransformation(int kernelSize, double sigmaX)
    : m_kernelSize(kernelSize), m_sigmaX(sigmaX) {}

void CGaussianBlurTransformation::apply(cv::Mat &image, std::vector<BoundingBox> &) const {
    if (image.empty()) return;
    int k = std::max(1, m_kernelSize);
    if (k % 2 == 0) ++k;
    cv::GaussianBlur(image, image, cv::Size(k, k), m_sigmaX);
}

CGaussianNoiseTransformation::CGaussianNoiseTransformation(double mean, double stddev)
    : m_mean(mean), m_stddev(stddev) {}

void CGaussianNoiseTransformation::apply(cv::Mat &image, std::vector<BoundingBox> &) const {
    if (image.empty() || m_stddev <= 0.0) return;
    cv::Mat f, noise(image.size(), CV_32FC(image.channels()));
    image.convertTo(f, CV_32F);
    cv::RNG rng(42);
    rng.fill(noise, cv::RNG::NORMAL, m_mean, m_stddev);
    f += noise;
    f.convertTo(image, image.type());
}

CSaltPepperNoiseTransformation::CSaltPepperNoiseTransformation(double noiseRatio)
    : m_noiseRatio(std::clamp(noiseRatio, 0.0, 1.0)) {}

void CSaltPepperNoiseTransformation::apply(cv::Mat &image, std::vector<BoundingBox> &) const {
    if (image.empty() || m_noiseRatio <= 0.0) return;
    static std::mt19937 rng(42);
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    int ch = image.channels();
    for (int y = 0; y < image.rows; ++y) {
        uchar *row = image.ptr<uchar>(y);
        for (int x = 0; x < image.cols; ++x) {
            double r = dist(rng);
            if (r < m_noiseRatio * 0.5) {
                for (int c = 0; c < ch; ++c) row[x * ch + c] = 0;
            } else if (r < m_noiseRatio) {
                for (int c = 0; c < ch; ++c) row[x * ch + c] = 255;
            }
        }
    }
}

CHueTransformation::CHueTransformation(double hueShiftDegrees)
    : m_hueShiftDegrees(hueShiftDegrees) {}

void CHueTransformation::apply(cv::Mat &image, std::vector<BoundingBox> &) const {
    if (image.empty() || image.channels() != 3) return;
    cv::Mat hsv;
    cv::cvtColor(image, hsv, cv::COLOR_BGR2HSV);
    int delta = static_cast<int>(std::round((m_hueShiftDegrees / 360.0) * 180.0)) % 180;
    if (delta < 0) delta += 180;
    for (int y = 0; y < hsv.rows; ++y) {
        cv::Vec3b *row = hsv.ptr<cv::Vec3b>(y);
        for (int x = 0; x < hsv.cols; ++x) {
            row[x][0] = static_cast<uchar>((row[x][0] + delta) % 180);
        }
    }
    cv::cvtColor(hsv, image, cv::COLOR_HSV2BGR);
}

void CTransformationPipeline::add(std::shared_ptr<CTransformation> t) {
    if (t) m_steps.push_back(std::move(t));
}

void CTransformationPipeline::clear() {
    m_steps.clear();
}

void CTransformationPipeline::applyAll(cv::Mat &image, std::vector<BoundingBox> &boxes) const {
    for (const auto &t : m_steps) {
        if (t) t->apply(image, boxes);
    }
}