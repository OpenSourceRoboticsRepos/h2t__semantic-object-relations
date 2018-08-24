#pragma once

#include "Feature.h"

#include <opencv2/core/core.hpp>
#include <pcl/point_cloud.h>
#include <pcl/point_types.h>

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

    float minFeatureQuality = 0.005f;
    //float minFeatureQuality = 0.01f;

    float maxInterframeJump = 0.08f;
    int trackingWindowSize = 31;

    float processingFps = 5.0f;
};

typedef pcl::PointCloud<pcl::PointXYZRGBA> ColoredPointCloud;

class FeatureTracker
{
public:
    explicit FeatureTracker(FeatureTrackingParameters const& params = FeatureTrackingParameters());

    void processFrame(cv::Mat rgb, cv::Mat depth, ColoredPointCloud::Ptr const& pointCloud, double timestamp);

    void setHigherLevelPrediction(FeaturePointCloud::Ptr const& state, double timestamp);

public:
    // TODO: Which of these variables are actually needed by the next step?

    // Main feature tracking state
    FeaturePointCloud::Ptr currentState;
    FeaturePointCloud::Ptr predictedStates[2];

    std::vector<cv::Point2f> predictedMeasurements[2];
    std::vector<cv::Point2f> correctedMeasurement;
    std::vector<cv::Point2f> previousMeasurement;

    std::vector<FeaturePosition> correctedBelief;
    std::vector<FeaturePosition> previousBelief;

    // TODO: Convert to a bitset (and is this even necessary)
    std::vector<bool> featureStatus;
    std::vector<int> currentFeatureIDs;
    std::vector<int> previousFeatureIDs;

    std::set<int> receivedPredictionIDs;
    double predictedStateReceivedTimestamp = 0.0;
    bool useHigherLevelPrediction = false;

    double currentMeasurementTimestamp = 0.0;
    double previousMeasurementTimestamp = 0.0;

private:
    void setMeasurement(cv::Mat rgb, cv::Mat depth, pcl::PointCloud<pcl::PointXYZRGBA>::Ptr const& pointCloud, double timestamp);

    void predictState(double deltaT);

    void predictMeasurement();

    void correctState();

    void processDepthImage();

    void detectNewFeatures();
    void trackFeatures();

    int compare3DCoords();

private:
    FeatureTrackingParameters params;

    // Internal state
    bool firstFrame = true;

    Eigen::Matrix<double, 3, 4> imagePlaneProjection;

    cv::Mat featureDetectionMask;
    cv::Mat featureTrackingMask;
    cv::Mat currentGrayImage;
    cv::Mat previousGrayImage;
    cv::Mat predictedFeatureMask;

    int feature_id_counter = 0;

    cv::Mat currentDepth;
    ColoredPointCloud::Ptr currentPointCloud;
};

}
