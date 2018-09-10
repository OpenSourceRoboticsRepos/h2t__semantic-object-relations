#include "FeatureTracker.h"

#include <opencv2/imgproc/imgproc.hpp>
#include <opencv2/video/tracking.hpp>

namespace kinrel
{


FeatureTracker::FeatureTracker(const FeatureTrackingParameters &params)
    : params(params)
{
    imagePlaneProjection(0, 0) = params.cameraFx;
    imagePlaneProjection(0, 1) = 0.0;
    imagePlaneProjection(0, 2) = params.cameraCx;
    imagePlaneProjection(0, 3) = 0.0;
    imagePlaneProjection(1, 0) = params.cameraFy;
    imagePlaneProjection(1, 1) = params.cameraCy;
    imagePlaneProjection(1, 2) = 0.0;
    imagePlaneProjection(1, 3) = 0.0;
    imagePlaneProjection(2, 0) = 1.0;
    imagePlaneProjection(2, 1) = 0.0;
    imagePlaneProjection(2, 2) = 0.0;
    imagePlaneProjection(2, 3) = 0.0;

    predictedFeatureMask = cv::Mat::zeros(params.cameraHeight, params.cameraWidth, CV_8UC1);

    int numberOfFeatures = params.maxNumberOfFeatures;

    currentFeatureIDs.resize(numberOfFeatures, -1);
    featureStatus.resize(numberOfFeatures, false);

    correctedMeasurement.resize(numberOfFeatures, cv::Point2f(-1., -1.));
    correctedBelief.resize(numberOfFeatures, FeaturePosition(-1., -1., -1.));
    previousBelief.resize(numberOfFeatures, FeaturePosition(-1., -1., -1.));
    currentFeatureIDs.resize(numberOfFeatures, 0);
    previousFeatureIDs = currentFeatureIDs;
    featureStatus.resize(numberOfFeatures, false);

    // Initialize pcl point clouds
    pcl::PointXYZL init_feature;
    init_feature.x = -1.f;
    init_feature.y = -1.f;
    init_feature.z = -1.f;
    init_feature.label = 0;
    currentState.reset(new  pcl::PointCloud<pcl::PointXYZL>());
    currentState->points.resize(numberOfFeatures, init_feature);

    // The predicted states are always 2
    // The first element of the predicted states is obtained from the internal state model that predicts that the locations of the
    // features in the next step will be the locations of the features in the last step
    predictedStates[0] = currentState;
}

void FeatureTracker::processFrame(cv::Mat rgb, cv::Mat depth, const pcl::PointCloud<pcl::PointXYZRGBA>::Ptr &pointCloud, double timestamp)
{
    setMeasurement(rgb, depth, pointCloud, timestamp);
    predictState(currentMeasurementTimestamp - previousMeasurementTimestamp);
    predictMeasurement();
    correctState();
}

void FeatureTracker::setHigherLevelPrediction(const pcl::PointCloud<pcl::PointXYZL>::Ptr& state, double timestamp)
{
    predictedStates[1] = state;
    predictedStateReceivedTimestamp = timestamp;
    useHigherLevelPrediction = true;
}

void FeatureTracker::setMeasurement(cv::Mat rgb, cv::Mat depth, const pcl::PointCloud<pcl::PointXYZRGBA>::Ptr &pointCloud, double timestamp)
{
    if (rgb.type() != CV_8UC3)
    {
        throw std::runtime_error("Expected an RGB image but got an image of type: "
                                 + std::to_string(rgb.type()) + ", channels: "
                                 + std::to_string(rgb.channels()));
    }
    if (depth.type() != CV_32FC1)
    {
        throw std::runtime_error("Expected a depth image (float) but got an image of type:  "
                                 + std::to_string(depth.type())
                                 + ", channels: " + std::to_string(depth.channels()));
    }
    currentDepth = depth;
    currentPointCloud = pointCloud;
    previousMeasurementTimestamp = currentMeasurementTimestamp;
    currentMeasurementTimestamp = timestamp;

    previousMeasurement = correctedMeasurement;

    if (!currentGrayImage.data)
    {
        currentGrayImage = cv::Mat(rgb.rows, rgb.cols, CV_8UC1);
    }
    if (!previousGrayImage.data)
    {
        previousGrayImage = cv::Mat(rgb.rows, rgb.cols, CV_8UC1);
    }

    currentGrayImage.copyTo(previousGrayImage);
    cv::cvtColor(rgb, currentGrayImage, cv::COLOR_RGB2GRAY);

    this->previousFeatureIDs = this->currentFeatureIDs;
    this->previousBelief = this->correctedBelief;
}

void FeatureTracker::predictState(double deltaT)
{
    // The predicted state based on current state is the current state itself (based on continuity prior: the features in
    // current step will be very close to where they were in the step before)
    predictedStates[0] = currentState;
}

void FeatureTracker::predictMeasurement()
{
    // We have two predictions for the measurements, one using each predicted state

    // First predicted measurement:
    // Uses the first predicted state, which is the same that the previous state (no feature motion)
    // Therefore, we could project the 3D features back to the image, but for the sake of accuracy and computation time, we just take
    // the previous "refined" measurement
    predictedMeasurements[0] = correctedMeasurement;

    // Second predicted measurement:
    // If we received from the higher level (RBT) a prediction about the next feature 3D locations, we project them to the image plane

    // By copying the previous vector of 2D feature locations we assure an initial value for tracking the features
    predictedMeasurements[1] = correctedMeasurement;

    if (firstFrame || !predictedStates[1])
        return;

    //double loopPeriod = 1.0 / params.processingFps;
    //double timeSinceUpperPrediction = predictedStateReceivedTimestamp - currentMeasurementTimestamp;
    if (!useHigherLevelPrediction)
        return;

    // Initialize variables
    receivedPredictionIDs.clear();
    predictedFeatureMask = cv::Scalar(0);
    Eigen::Vector4d predicted_feat_3d_eigen = Eigen::Vector4d(0., 0., 0., 1.);
    Eigen::Vector3d predicted_feat_2d_eigen = Eigen::Vector3d(0., 0., 0.);
    cv::Point predicted_feat_2d_cv_int = cvPoint(0, 0);
    cv::Point2f predicted_feat_2d_cv_f = cvPoint2D32f(0.f, 0.f);
    double predicted_distance_to_sensor = 0.;

    for (pcl::PointXYZL const& predicted_feat_3d_pcl : predictedStates[1]->points)
    {
        // Find the index of this feature in the vector of current features
        int predicted_feat_idx = std::find(currentFeatureIDs.begin(),
                                           currentFeatureIDs.end(),
                                           predicted_feat_3d_pcl.label)
                - currentFeatureIDs.begin();

        // There is a current point with this idx
        if (predicted_feat_idx < params.maxNumberOfFeatures)
        {
            receivedPredictionIDs.insert(predicted_feat_3d_pcl.label);
            // Convert the predicted feature from PCL point into Eigen vector homogeneous coordinates
            predicted_feat_3d_eigen.x() = predicted_feat_3d_pcl.x;
            predicted_feat_3d_eigen.y() = predicted_feat_3d_pcl.y;
            predicted_feat_3d_eigen.z() = predicted_feat_3d_pcl.z;

            // Estimate the distance of the predicted feature to the sensor
            predicted_distance_to_sensor = sqrt(predicted_feat_3d_pcl.x * predicted_feat_3d_pcl.x +
                                                predicted_feat_3d_pcl.y * predicted_feat_3d_pcl.y +
                                                predicted_feat_3d_pcl.z * predicted_feat_3d_pcl.z);

            // Project the predicted feature from 3D space into the image plane
            predicted_feat_2d_eigen = imagePlaneProjection * predicted_feat_3d_eigen;

            // Convert the predicted feature from image coordinates to pixel coordinates
            predicted_feat_2d_cv_f.x = predicted_feat_2d_eigen.x() / predicted_feat_2d_eigen.z();
            predicted_feat_2d_cv_f.y = predicted_feat_2d_eigen.y() / predicted_feat_2d_eigen.z();

            // Estimate the pixel (round the float pixel coordinates to the closest integer value)
            predicted_feat_2d_cv_int.x = cvRound(predicted_feat_2d_cv_f.x);
            predicted_feat_2d_cv_int.y = cvRound(predicted_feat_2d_cv_f.y);

            // If the predicted feature is inside the image limits
            // 1: We store this feature as prediction to help the tracker (it will use this locations as starting point)
            // 2: We clear a circular area around its location in the tracking mask. The tracker (as part of the correction of the predicted state)
            // will search for the feature only in this area of the image
            if (predicted_feat_2d_cv_int.x >= 0 && predicted_feat_2d_cv_int.x < params.cameraWidth
                    && predicted_feat_2d_cv_int.y >= 0 && predicted_feat_2d_cv_int.y < params.cameraHeight)
            {
                predictedMeasurements[1][predicted_feat_idx] = predicted_feat_2d_cv_int;
                // The radius of the circle in the mask is inversely proportional to the depth of the predicted location
                // Motion of close 3-D points (small depth) will translate in large motion in image plane -> large RGB searching area for
                // the feature
                // Motion of distanced 3-D points (large depth) will translate in smaller motion in image plane -> small RGB searching area
                // for the feature
                // TODO: There are two other variables that should be taken into account when defining the searching area:
                //        1: Uncertainty in the RBM: If the motion is very uncertain, the searching area should be larger. If the motion is
                //        very certain, the feature location should be very close to the predicted one
                //        2: Velocity of the RB: Large velocities are more difficult to track, and thus, the searching area should be larger.
                int correction_search_area_radius = std::max(3, (int)(8.0 / predicted_distance_to_sensor));
                cv::circle(predictedFeatureMask, predicted_feat_2d_cv_int, correction_search_area_radius, cvScalar(255, 255, 255, 0), -1, 8, 0);
            }
        }
    }
}

void FeatureTracker::correctState()
{
    //this->_ProcessOcclusionMaskImg();

    processDepthImage();

    if (firstFrame)
    {
        // Detect new features in the image
        detectNewFeatures();
        firstFrame = false;
    }
    else
    {
        trackFeatures();
    }

    // Copy the result
    for (int num_feats = 0; num_feats < params.maxNumberOfFeatures; num_feats++)
    {
        currentState->points[num_feats].label = currentFeatureIDs[num_feats];
        currentState->points[num_feats].x = correctedBelief[num_feats].x();
        currentState->points[num_feats].y = correctedBelief[num_feats].y();
        currentState->points[num_feats].z = correctedBelief[num_feats].z();
    }
}

void FeatureTracker::processDepthImage()
{
    cv::Mat depthImg = currentDepth;

    // Grayscale images with the same dimensions as the depth image
    cv::Mat depthMat(depthImg.rows, depthImg.cols, CV_8UC1);
    cv::Mat aux1Mat(depthImg.rows, depthImg.cols, CV_8UC1);

    // Find the minimum and maximum distances
    // Exclude points that contain infinity values
    double minVal, maxVal;
    cv::Point minpt,maxpt;

    // FIXME: Can we remove this conditional compilation for OpenCV versions?
#if(CV_MAJOR_VERSION == 2)
    float infinity = std::numeric_limits<float>::infinity();
    cv::minMaxLoc(depthImg, &minVal, &maxVal, &minpt, &maxpt, depthImg != infinity);
#elif(CV_MAJOR_VERSION==3)
    cv::minMaxLoc(depthImg, &minVal, &maxVal, &minpt, &maxpt, cv::Mat(depthImg == depthImg) );
#else
#error CV major version is not 2 or 3
#endif

    // If we set a ROI we use it
    if(params.maxAllowedDepth > 0)
    {
        maxVal = std::min(maxVal, (double)params.maxAllowedDepth);
    }

    //TODO: Sometimes there are noisy points very close to the sensor. If we use the minipum in the image we will span
    // the values to this minimum value -> ignore it
    // If we set a ROI we use it
    if(params.minAllowedDepth > 0)
    {
        minVal = std::max((double)params.minAllowedDepth, minVal);
    }

    depthImg.convertTo(aux1Mat, CV_8U, 255.0/(maxVal - minVal), -minVal * 255.0/(maxVal - minVal));

    aux1Mat.setTo(0, depthImg > maxVal);
    aux1Mat.setTo(0, depthImg < minVal);


    // Filter OUT large distances and disappeared points and edges
    // _depth_map contains 255 for the values that are not 0
    cv::threshold(aux1Mat, depthMat, 0, 255, cv::THRESH_BINARY);

    // Reduce noise with a kernel 3x3
    cv::blur(aux1Mat, aux1Mat, cv::Size(3, 3));


    // Detect Canny edges
    cv::Mat cannyEdges;
    cv::Canny(aux1Mat, cannyEdges,
              params.cannyLowThreshold,
              params.cannyLowThreshold * params.cannyRatio,
              params.cannyKernelSize, false);

    // Invert the resulting edges: edges are 0, not edges are 255
    cv::threshold(cannyEdges, cannyEdges, 0, 255, cv::THRESH_BINARY_INV);

    cv::bitwise_and(depthMat, cannyEdges, featureDetectionMask);

    // If the occlusion mask was received, we merge it with the estimated mask
    // TODO: We can get an occlusion mask for the robot
    //if (this->_occlusion_msk_img_rcvd)
    //{
    //    this->_feats_detection_msk_mat = this->_feats_detection_msk_mat & _occlusion_msk_mat;
    //}

    // Erode EROSION_SIZE_TRACKING pixel for the tracking mask
    cv::Mat erosionElementTracking = cv::getStructuringElement(
                cv::MORPH_RECT, cv::Size(2 * params.erosionSizeTracking + 1,
                                         2 * params.erosionSizeTracking + 1),
                cv::Point(params.erosionSizeTracking,
                          params.erosionSizeTracking)
                );
    cv::erode(this->featureDetectionMask, this->featureTrackingMask, erosionElementTracking);

    // We draw a circle around every detected feature so that we try to look in the vicinity of last detection
    // ^This comment is totally wrong! We draw a circle around the feature so that we do not detect new features in the vicinity
    for (std::size_t n = 0; n < this->correctedMeasurement.size(); n++)
    {
        if (this->featureStatus[n])
        {
            cv::circle(this->featureDetectionMask, this->correctedMeasurement[n],
                        2, // RADIUS
                       //params.trackingWindowSize,
                       CV_RGB(0, 0, 0), -1, 8, 0);
        }
    }

    // Erode EROSION_SIZE_DETECTING pixel for the detecting mask
    cv::Mat erosionElementDetecting = cv::getStructuringElement(
                cv::MORPH_RECT,
                cv::Size(2 * params.erosionSizeDetecting + 1,
                         2 * params.erosionSizeDetecting + 1),
                cv::Point(params.erosionSizeDetecting, params.erosionSizeDetecting)
                );
    cv::erode(featureDetectionMask, featureDetectionMask, erosionElementDetecting);


    //        // Focus the detection of new features into the areas of the image where the depth changed
    //        // TODO: Detect also areas of color changes
    //        if(this->_attention_to_motion)
    //        {
    //            // First time
    //            if(this->_previous_time_of_motion_detection == ros::Time(0))
    //            {
    //                this->_previous_depth_mat = this->_depth_img_ptr->image;
    //                this->_previous_time_of_motion_detection = ros::Time::now();
    //            }
    //            else
    //            {
    //                if((ros::Time::now() - this->_previous_time_of_motion_detection).toSec() > this->_min_time_to_detect_motion)
    //                {
    //                    cv::Mat depth_difference;

    //                    // Absolute difference between the previous and the current depth maps
    //                    cv::absdiff(this->_depth_img_ptr->image, this->_previous_depth_mat, depth_difference);

    //                    // Threshold the absolute difference to the minimum depth to consider motion
    //                    if(this->_depth_img_ptr->encoding == "32FC1")
    //                    {
    //                        this->_depth_difference_mask = (depth_difference > (double)(this->_min_depth_difference));
    //                    }else{
    //                        this->_depth_difference_mask = (depth_difference > (uint16_t)(this->_min_depth_difference*1000));
    //                    }


    //                    // Set to zero areas close to edges
    //                    cv::bitwise_and(this->_feats_tracking_msk_mat, this->_depth_difference_mask, this->_depth_difference_mask);

    //                    int area_size = cv::countNonZero(this->_depth_difference_mask);

    //                    if(area_size > this->_min_area_size_pixels)
    //                    {
    //                        cv::bitwise_and(this->_feats_detection_msk_mat, this->_depth_difference_mask,this->_feats_detection_msk_mat);
    //                        this->_use_motion_mask = true;
    //                    }
    //                    else
    //                    {
    //                        this->_use_motion_mask = false;
    //                    }

    //                    this->_previous_time_of_motion_detection = ros::Time::now();
    //                    this->_previous_depth_mat = this->_depth_img_ptr->image;
    //                }
    //                else if(this->_use_motion_mask)
    //                {
    //                    cv::bitwise_and(this->_feats_detection_msk_mat, this->_depth_difference_mask,this->_feats_detection_msk_mat);
    //                }
    //            }
    //        }
}

static int retrieve3DCoords(std::vector<cv::Point2f> const& points_in_2d,
                     pcl::PointCloud<pcl::PointXYZRGBA> const& pointCloud,
                     std::vector<bool>* points_status,
                     std::vector<Eigen::Vector3f>* points_in_3d)
{
    int features_without_3d_ctr = 0;

    for (size_t features_idx = 0; features_idx < points_in_2d.size();
         features_idx++)
    {
        if ((*points_status)[features_idx])
        {
            // Get the pixel index
            std::size_t xIdx = cvRound(points_in_2d[features_idx].x);
            std::size_t yIdx = cvRound(points_in_2d[features_idx].y);
            if (xIdx < pointCloud.width && yIdx < pointCloud.height)
            {
                int idx = yIdx * pointCloud.width + xIdx;

                float x_coord = pointCloud.points[idx].x;
                float y_coord = pointCloud.points[idx].y;
                float z_coord = pointCloud.points[idx].z;

                // If the data from Kinect for this feature is RIGHT
                if (!std::isnan(x_coord) && !std::isnan(y_coord) && !std::isnan(z_coord))
                {
                    (*points_in_3d)[features_idx] = FeaturePosition(x_coord, y_coord, z_coord);
                }
                else
                {
                    (*points_in_3d)[features_idx] = FeaturePosition(-1.0f, -1.0f, -1.0f);
                    (*points_status)[features_idx] = false;
                    features_without_3d_ctr++;
                }
            }
            else
            {
                (*points_in_3d)[features_idx] = FeaturePosition(-1.0f, -1.0f, -1.0f);
                (*points_status)[features_idx] = false;
                features_without_3d_ctr++;
            }
        }
    }
    return features_without_3d_ctr;
}

void FeatureTracker::detectNewFeatures()
{
    int detected_good_features = 0;
    double min_distance = 30;
    double min_feat_quality = params.minFeatureQuality;
    int num_new_features_to_detect = std::count(this->featureStatus.begin(), this->featureStatus.end(), false);

    // Repeat the detection until the desired minimum number of features is detected (maximum 5 times)
    int repetition_counter = 0;
    do
    {
        // FIXME: We do something very similar in the process depth image, where the feature detecting mask is
        // created initially. Do we need to do this here again?
        {
            for (std::size_t n = 0; n < this->correctedMeasurement.size(); n++)
            {
                if (this->featureStatus[n])
                {
                    cv::circle(this->featureDetectionMask, this->correctedMeasurement[n], 2*params.erosionSizeDetecting, CV_RGB(0, 0, 0), -1, 8, 0);
                }
            }
        }

        //If we try to detect very few features (1 or 2) the probability that we cannot retrieve their 3D location
        //is high, and then even if we reduce the neccessary quality level, we do not get valid features
        int minNewFeaturesToDetect = 40;
        num_new_features_to_detect = std::max(2*num_new_features_to_detect, minNewFeaturesToDetect);

        // DETECTION /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        std::vector<cv::Point2f> new_features;
        cv::goodFeaturesToTrack(currentGrayImage, new_features, num_new_features_to_detect, min_feat_quality, min_distance, this->featureDetectionMask);


        std::vector<bool> new_feats_status;
        new_feats_status.resize(num_new_features_to_detect, true);
        std::vector<FeaturePosition> new_features_3d;
        new_features_3d.resize(num_new_features_to_detect, FeaturePosition(-1., -1., -1.));

        retrieve3DCoords(new_features, *currentPointCloud, &new_feats_status, &new_features_3d);

        for (int old_feats_idx = 0; old_feats_idx < params.maxNumberOfFeatures; old_feats_idx++)
        {
            if (this->featureStatus[old_feats_idx])
            {
                continue;
            }


            for (size_t new_feats_idx = 0; new_feats_idx < new_features.size();new_feats_idx++)
            {
                if (new_feats_status[new_feats_idx])
                {
                    this->currentFeatureIDs[old_feats_idx] = this->feature_id_counter++;
                    this->correctedMeasurement[old_feats_idx] = new_features[new_feats_idx];
                    this->correctedBelief[old_feats_idx] = new_features_3d[new_feats_idx];
                    this->featureStatus[old_feats_idx] = true;
                    new_feats_status[new_feats_idx] = false;
                    detected_good_features++;
                    break;
                }
            }
        }
        min_feat_quality /= 2.0;
        min_feat_quality = std::max(min_feat_quality, 0.0001);
        num_new_features_to_detect = std::count(this->featureStatus.begin(), this->featureStatus.end(), false);
        repetition_counter++;
    }
    // FIXME: Something is wrong with this condition
    while (num_new_features_to_detect > (params.maxNumberOfFeatures - params.minNumberOfFeatures) && repetition_counter < 5);
}

void FeatureTracker::trackFeatures()
{
    // Track features
    std::vector<std::vector<uchar>> feat_tracked;
    feat_tracked.resize(2);

    std::vector<float> feat_quality[2];

    // Track using the previous locations
    cv::calcOpticalFlowPyrLK(
                this->previousGrayImage,
                currentGrayImage,
                this->previousMeasurement,
                this->predictedMeasurements[0],
            feat_tracked[0],
            feat_quality[0],
            cv::Size(params.trackingWindowSize, params.trackingWindowSize),
            2,
            cv::TermCriteria(cv::TermCriteria::COUNT + cv::TermCriteria::EPS,
                             40,
                             0.01),
            cv::OPTFLOW_USE_INITIAL_FLOW + cv::OPTFLOW_LK_GET_MIN_EIGENVALS,
            //0,
            params.minFeatureQuality/2.0);

    int num_lost_features_tracking = 0;

    // If we had a recent prediction about the next feature locations
    bool received_useful_prediction = false;
    std::vector<bool> using_predicted_location;
    using_predicted_location.resize(params.maxNumberOfFeatures, false);
    //double time_since_last_prediction = currentMeasurementTimestamp - predictedStateReceivedTimestamp;
    //float loopPeriod = 1.0 / params.processingFps;
    if(useHigherLevelPrediction)
    {
        received_useful_prediction = true;
        // Track using the predictions
        cv::calcOpticalFlowPyrLK(
                    previousGrayImage,
                    currentGrayImage,
                    previousMeasurement,
                    predictedMeasurements[1],
                feat_tracked[1],
                feat_quality[1],
                cv::Size(params.trackingWindowSize, params.trackingWindowSize),
                1,
                cv::TermCriteria(cv::TermCriteria::COUNT + cv::TermCriteria::EPS,
                                 30,
                                 0.01),
                cv::OPTFLOW_USE_INITIAL_FLOW + cv::OPTFLOW_LK_GET_MIN_EIGENVALS,
                params.minFeatureQuality/2.0);

        // Select the tracked location with lower error
        int using_pred = 0;
        int using_prev = 0;
        for (int feat_idx = 0; feat_idx < params.maxNumberOfFeatures; feat_idx++)
        {
            // Both trackers found the point -> Select the one with lower error
            if (feat_tracked[0][feat_idx] && feat_tracked[1][feat_idx])
            {
                this->correctedMeasurement[feat_idx] =
                        (feat_quality[1][feat_idx] <= feat_quality[0][feat_idx] ?
                            this->predictedMeasurements[1][feat_idx] :
                        this->predictedMeasurements[0][feat_idx]);

                // Count the tracked point used
                if (feat_quality[1][feat_idx] <= feat_quality[0][feat_idx])
                    using_pred++;
                else
                    using_prev++;
            }
            // Only the tracker with predictions could track it
            else if (feat_tracked[1][feat_idx])
            {
                this->correctedMeasurement[feat_idx] = this->predictedMeasurements[1][feat_idx];
                using_predicted_location[feat_idx] = true;
            }
            // Only the tracker with previous could track it
            else if (feat_tracked[0][feat_idx])
            {
                this->correctedMeasurement[feat_idx] = this->predictedMeasurements[0][feat_idx];
            }
            // Both lost the feature
            else
            {
                this->currentFeatureIDs[feat_idx] = 0;
                this->featureStatus[feat_idx] = false;
                num_lost_features_tracking++;
            }
        }
//        std::cout << "PointFeatureTracker.TrackFeatures: Using "
//                  << using_pred << " predicted and "
//                  << using_prev << " previous Locations." << std::endl;
    }
    else
    {
        std::cout << "PointFeatureTracker.measurementCallback: "
                  << "The prediction from higher level can NOT be used to predict next measurement before correction."
                  << std::endl;

        for (int feat_idx = 0; feat_idx < params.maxNumberOfFeatures; feat_idx++)
        {
            // If the tracker with previous could track it
            if (feat_tracked[0][feat_idx])
            {
                this->correctedMeasurement[feat_idx] = this->predictedMeasurements[0][feat_idx];
            }
            // Both lost the feature
            else
            {
                this->currentFeatureIDs[feat_idx] = 0;
                this->featureStatus[feat_idx] = false;
                num_lost_features_tracking++;
            }
        }
    }

    // 1) Check if the tracked features are in a tracking allowed region and if they could be tracked
    int num_lost_features_mask = 0;
    for (int feat_idx = 0; feat_idx < params.maxNumberOfFeatures; feat_idx++)
    {
        if (this->featureStatus[feat_idx])
        {
            auto point = this->correctedMeasurement[feat_idx];
            if (!this->featureTrackingMask.at<uchar>(point.y,point.x))
            {
                this->currentFeatureIDs[feat_idx] = 0;
                this->featureStatus[feat_idx] = false;
                num_lost_features_mask++;
            }
        }
    }

    // 2) If we are using predictions: check if the tracked features are in a predicted region
    int num_lost_features_prediction_mask = 0;
    if(received_useful_prediction)
    {
        for (int feat_idx = 0; feat_idx < params.maxNumberOfFeatures; feat_idx++)
        {
            if (this->featureStatus[feat_idx]
                    && receivedPredictionIDs.count(currentFeatureIDs[feat_idx]) > 0
                    && using_predicted_location[feat_idx])
            {
                auto point = correctedMeasurement[feat_idx];
                if (!predictedFeatureMask.at<uchar>(point.y, point.x))
                {
                    this->currentFeatureIDs[feat_idx] = 0;
                    this->featureStatus[feat_idx] = false;
                    num_lost_features_prediction_mask++;
                }
            }
        }
    }

    int num_lost_features_retrieve_3d =
            retrieve3DCoords(correctedMeasurement, *currentPointCloud, &featureStatus, &correctedBelief);

    int num_lost_features_compare_3d = compare3DCoords();

    int sumLost = num_lost_features_tracking + num_lost_features_mask + num_lost_features_prediction_mask + num_lost_features_retrieve_3d + num_lost_features_compare_3d;
    if (sumLost > 10)
    {
        std::cout << "FeatureTracker._TrackFeatures: "
                  << "Lost features: " << sumLost
                  << "(" << num_lost_features_tracking << " because of tracking, "
                  << num_lost_features_mask << " because of masking, "
                  << num_lost_features_prediction_mask << " because of out of prediction,"
                  << num_lost_features_retrieve_3d << " because of not having 3D data, "
                  << num_lost_features_compare_3d << " because of jumping in 3D)"
                  << std::endl;
    }

    detectNewFeatures();
}

int FeatureTracker::compare3DCoords()
{
    int jumping_features_ctr = 0;

    for (int features_idx = 0; features_idx < params.maxNumberOfFeatures; features_idx++)
    {
        if (previousFeatureIDs[features_idx] == currentFeatureIDs[features_idx]
                && featureStatus[features_idx])
        {
            FeaturePosition current_coord = correctedBelief[features_idx];
            FeaturePosition previous_coord = previousBelief[features_idx];

            float interframe_distance = (current_coord - previous_coord).norm();
            if (interframe_distance >= params.maxInterframeJump)
            {
                correctedBelief[features_idx] = FeaturePosition(-1.0f, -1.0f, -1.0f);
                currentFeatureIDs[features_idx] = 0;
                featureStatus[features_idx] = false;
                jumping_features_ctr++;
            }
        }
    }
    return jumping_features_ctr;
}


}
