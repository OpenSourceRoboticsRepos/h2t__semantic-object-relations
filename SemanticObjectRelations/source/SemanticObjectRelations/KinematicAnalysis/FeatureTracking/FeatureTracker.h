#pragma once

#include "Feature.h"

#include <opencv2/core/core.hpp>
#include <pcl/point_cloud.h>
#include <pcl/point_types.h>

#include <boost/optional.hpp>

#include <set>

namespace kinrel
{

struct FeatureTrackingParameters
{
    float cameraFx = 518.85790117450188f;
    float cameraFy = 519.46961112127485f;
    float cameraCx = 325.58244941119034f;
    float cameraCy = 253.73616633400465f;
    int cameraWidth = 640;
    int cameraHeight = 480;

    int minNumberOfFeatures = 0;
    int maxNumberOfFeatures = 250;

    float maxAllowedDepth = -1.0f;
    float minAllowedDepth = -1.0f;

    float cannyLowThreshold = 20;
    int cannyRatio = 3;
    int cannyKernelSize = 3;

    int erosionSizeTracking = 1;
    int erosionSizeDetecting = 2;

    float minFeatureQuality = 0.01f;

    float maxInterframeJump = 0.04f;
    int trackingWindowSize = 21;
};

typedef pcl::PointCloud<pcl::PointXYZRGBA> ColoredPointCloud;

struct FeatureTrackerMeasurement
{
    cv::Mat rgb;
    cv::Mat depth;
    ColoredPointCloud::Ptr pointCloud;
    double timestamp = 0.0;
};

struct FeatureTrackerPrediction
{
    FeaturePointCloud::Ptr state;
    double timestamp = 0.0;
};

class FeatureTracker
{
public:
    explicit FeatureTracker(FeatureTrackingParameters const& params = FeatureTrackingParameters());

    FeatureTrackerPrediction processFrame(FeatureTrackerMeasurement const& measurement,
                                          boost::optional<FeatureTrackerPrediction> const& prediction);

private:
    void predictMeasurement();

    void correctState(cv::Mat const& depth, ColoredPointCloud const& pointCloud);

    void processDepthImage(cv::Mat const& depthImg);

    void detectNewFeatures(ColoredPointCloud const& pointCloud);
    void trackFeatures(ColoredPointCloud const& pointCloud);

    int compare3DCoords();

private:
    FeatureTrackingParameters params;

    FeaturePointCloud::Ptr higherLevelPrediction = nullptr;

    // All these vectors are parallel arrays
    std::vector<cv::Point2f> predictedMeasurements[2];

    // Current
    cv::Mat currentGrayImage;
    std::vector<int> currentFeatureIDs;
    std::vector<FeaturePosition> correctedBelief;
    std::vector<cv::Point2f> correctedMeasurement;

    // Previous
    cv::Mat previousGrayImage;
    std::vector<int> previousFeatureIDs;
    std::vector<FeaturePosition> previousBelief;
    std::vector<cv::Point2f> previousMeasurement;

    std::set<int> receivedPredictionIDs;

    cv::Mat featureDetectionMask;
    cv::Mat featureTrackingMask;
    cv::Mat predictedFeatureMask;

    int featureIDGenerator = 0;
};

}
