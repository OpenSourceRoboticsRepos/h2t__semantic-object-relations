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

    //float processingFps = 5.0f;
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

public:
    // TODO: Which of these variables are actually needed by the next step?

    // Main feature tracking state
    FeaturePointCloud::Ptr higherLevelPrediction;

    std::vector<cv::Point2f> predictedMeasurements[2];
    std::vector<cv::Point2f> correctedMeasurement;
    std::vector<cv::Point2f> previousMeasurement;

    std::vector<FeaturePosition> correctedBelief;
    std::vector<FeaturePosition> previousBelief;

    std::vector<int> currentFeatureIDs;
    std::vector<int> previousFeatureIDs;

    std::set<int> receivedPredictionIDs;
    double predictedStateReceivedTimestamp = 0.0;
    bool useHigherLevelPrediction = false;

    double currentMeasurementTimestamp = 0.0;
    double previousMeasurementTimestamp = 0.0;

private:
    void setMeasurement(FeatureTrackerMeasurement const& measurement);

    void predictState(double deltaT);

    void predictMeasurement();

    void correctState();

    void setHigherLevelPrediction(FeatureTrackerPrediction const& prediction);

    void processDepthImage();

    void detectNewFeatures();
    void trackFeatures();

    int compare3DCoords();

private:
    FeatureTrackingParameters params;

    Eigen::Matrix<double, 3, 4> imagePlaneProjection;

    cv::Mat featureDetectionMask;
    cv::Mat featureTrackingMask;
    cv::Mat currentGrayImage;
    cv::Mat previousGrayImage;
    cv::Mat predictedFeatureMask;

    int featureIDGenerator = 0;

    cv::Mat currentDepth;
    ColoredPointCloud::Ptr currentPointCloud;
};

}
