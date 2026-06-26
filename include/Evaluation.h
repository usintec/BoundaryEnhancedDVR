#pragma once

#include <vector>
#include <string>

struct EvaluationResult
{
    std::string method;

    double boundaryDice;
    double bpi;
    double cnr;
    double ssim;
    double fps;
};

class Evaluation
{
public:
    //-----------------------------------
    // Ground truth
    //-----------------------------------

    void setGroundTruth(
        const std::vector<unsigned char> &mask,
        const std::vector<float> &boundary);

    //-----------------------------------
    // Evaluation
    //-----------------------------------

    EvaluationResult evaluate(
        const std::string &method,
        const std::vector<unsigned char> &renderMask,
        const std::vector<float> &renderBoundary,
        const std::vector<float> &renderImage,
        const std::vector<float> &referenceImage,
        const std::vector<float> &tumorPixels,
        const std::vector<float> &backgroundPixels,
        double fps);

    //-----------------------------------
    // Storage
    //-----------------------------------

    void addResult(
        const EvaluationResult &result);

    //-----------------------------------
    // Reporting
    //-----------------------------------

    void printTable() const;

    void saveCSV(
        const std::string &filename) const;

    const std::vector<EvaluationResult> &getResults() const { return results; }

private:
    //-----------------------------------
    // Ground truth
    //-----------------------------------

    std::vector<unsigned char> gtMask;

    std::vector<float> gtBoundary;

    //-----------------------------------
    // Results
    //-----------------------------------

    std::vector<EvaluationResult> results;

    //-----------------------------------
    // Metrics
    //-----------------------------------

    double computeBoundaryDice(
        const std::vector<unsigned char> &gt,
        const std::vector<unsigned char> &render);

    double computeBPI(
        const std::vector<float> &gt,
        const std::vector<float> &render);

    double computeCNR(
        const std::vector<float> &tumor,
        const std::vector<float> &background);

    double computeSSIM(
        const std::vector<float> &A,
        const std::vector<float> &B);
};