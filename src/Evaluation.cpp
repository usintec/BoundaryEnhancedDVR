#include "Evaluation.h"

#include <iostream>
#include <fstream>
#include <cmath>
#include <numeric>

// Ground Truth Storage
void Evaluation::setGroundTruth(
    const std::vector<unsigned char> &mask,
    const std::vector<float> &boundary)
{
    gtMask = mask;

    gtBoundary = boundary;
}
// Evaluate One Rendering Method
EvaluationResult Evaluation::evaluate(
    const std::string &method,
    const std::vector<unsigned char> &renderMask,
    const std::vector<float> &renderBoundary,
    const std::vector<float> &renderImage,
    const std::vector<float> &referenceImage,
    const std::vector<float> &tumorPixels,
    const std::vector<float> &backgroundPixels,
    double fps)
{
    EvaluationResult result;

    result.method = method;

    result.boundaryDice =
        computeBoundaryDice(
            gtMask,
            renderMask);

    result.bpi =
        computeBPI(
            gtBoundary,
            renderBoundary);

    result.cnr =
        computeCNR(
            tumorPixels,
            backgroundPixels);

    result.ssim =
        computeSSIM(
            renderImage,
            referenceImage);

    result.fps = fps;

    return result;
}
// Store Result
void Evaluation::addResult(
    const EvaluationResult &result)
{
    results.push_back(result);
}
double Evaluation::computeBoundaryDice(
    const std::vector<unsigned char> &gt,
    const std::vector<unsigned char> &render)
{
    double intersection = 0.0;
    double gtCount = 0.0;
    double renderCount = 0.0;

    for (size_t i = 0; i < gt.size(); i++)
    {
        // Guard against mismatched sizes: iterate only over the common range.
        if (i >= render.size())
            break;

        if (gt[i])
            gtCount++;
        if (render[i])
            renderCount++;

        if (gt[i] && render[i])
            intersection++;
    }

    return (2.0 * intersection) /
           (gtCount + renderCount + 1e-6);
}

double Evaluation::computeBPI(
    const std::vector<float> &gt,
    const std::vector<float> &render)
{
    double gtSum = 0.0;
    double renderSum = 0.0;

    for (float v : gt)
        gtSum += std::abs(v);

    for (float v : render)
        renderSum += std::abs(v);

    return renderSum / (gtSum + 1e-6);
}

double Evaluation::computeCNR(
    const std::vector<float> &tumor,
    const std::vector<float> &background)
{
    auto mean =
        [](const std::vector<float> &v)
    {
        return std::accumulate(
                   v.begin(),
                   v.end(),
                   0.0) /
               v.size();
    };

    double mt = mean(tumor);
    double mb = mean(background);

    double st = 0.0;
    double sb = 0.0;

    for (float v : tumor)
        st += (v - mt) * (v - mt);

    for (float v : background)
        sb += (v - mb) * (v - mb);

    st = sqrt(st / tumor.size());
    sb = sqrt(sb / background.size());

    return fabs(mt - mb) /
           sqrt(st * st + sb * sb + 1e-6);
}

double Evaluation::computeSSIM(
    const std::vector<float> &A,
    const std::vector<float> &B)
{
    const double C1 = 0.01 * 0.01;
    const double C2 = 0.03 * 0.03;

    double meanA = 0;
    double meanB = 0;

    for (size_t i = 0; i < A.size(); i++)
    {
        meanA += A[i];
        meanB += B[i];
    }

    meanA /= A.size();
    meanB /= B.size();

    double varA = 0;
    double varB = 0;
    double cov = 0;

    for (size_t i = 0; i < A.size(); i++)
    {
        varA += (A[i] - meanA) * (A[i] - meanA);
        varB += (B[i] - meanB) * (B[i] - meanB);

        cov +=
            (A[i] - meanA) *
            (B[i] - meanB);
    }

    varA /= A.size();
    varB /= B.size();
    cov /= A.size();

    return (
               (2 * meanA * meanB + C1) *
               (2 * cov + C2)) /
           ((meanA * meanA + meanB * meanB + C1) *
            (varA + varB + C2));
}

void Evaluation::printTable() const
{
    std::cout << "\n";

    std::cout
        << "===============================================================\n";

    std::cout
        << "Method\t\tBDS\tBPI\tCNR\tSSIM\tFPS\n";

    std::cout
        << "===============================================================\n";

    for (const auto &r : results)
    {
        std::cout
            << r.method << "\t"
            << r.boundaryDice << "\t"
            << r.bpi << "\t"
            << r.cnr << "\t"
            << r.ssim << "\t"
            << r.fps
            << "\n";
    }
}

void Evaluation::saveCSV(
    const std::string &filename) const
{
    std::ofstream file(filename);

    file
        << "Method,"
        << "BoundaryDice,"
        << "BPI,"
        << "CNR,"
        << "SSIM,"
        << "FPS\n";

    for (const auto &r : results)
    {
        file
            << r.method << ","
            << r.boundaryDice << ","
            << r.bpi << ","
            << r.cnr << ","
            << r.ssim << ","
            << r.fps
            << "\n";
    }

    file.close();
}