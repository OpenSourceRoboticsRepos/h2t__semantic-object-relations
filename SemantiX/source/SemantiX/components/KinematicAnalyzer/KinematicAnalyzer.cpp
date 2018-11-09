/*
 * This file is part of ArmarX.
 *
 * ArmarX is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * ArmarX is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 * @package    SemantiX::ArmarXObjects::KinematicAnalyzer
 * @author     Fabian Paus ( fabian dot paus at kit dot edu )
 * @date       2018
 * @copyright  http://www.gnu.org/licenses/gpl-2.0.txt
 *             GNU General Public License
 */

#include "KinematicAnalyzer.h"

#include <RobotAPI/libraries/core/Pose.h>
#include <VisionX/tools/OpenCVUtil.h>


using namespace armarx;

struct Color
{
    int r;
    int g;
    int b;
};

Color COLORS[] =
{
    { 0, 0, 0 },
    { 255, 0, 0 },
    { 0, 255, 0 },
    { 0, 0, 255 },
    { 255, 255, 0 },
    { 255, 0, 255 },
    { 0, 255, 255 },
    { 255, 255, 255 },
};
static int COLORS_SIZE = sizeof(COLORS)/sizeof(COLORS[0]);

static DrawColor draw(Color color)
{
    DrawColor result{color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, 0.5f};
    return result;
}


const int KinematicAnalyzer::INPUT_IMAGE_COUNT;
const int KinematicAnalyzer::RESULT_IMAGE_COUNT;

void KinematicAnalyzer::onInitPointCloudAndImageProcessor()
{
    imageProviderName = getProperty<std::string>("ImageProviderName");
    usingImageProvider(imageProviderName);
    usingPointCloudProvider(imageProviderName);
}

void KinematicAnalyzer::onConnectPointCloudAndImageProcessor()
{
    // Initialize VisionX stuff

    // FIXME: We have to call getImageProvider since only this method fills
    //        the necessary data structure (imageProviderInfoMap)
    // This is very unexpected since calling a getter method should not be
    // required because of its side effects...
    visionx::ImageProviderInfo info = getImageProvider(imageProviderName);
    visionx::ImageProviderInterfacePrx imageProvider = info.proxy;

    if (info.numberImages < 2)
    {
        throw LocalException() << "Expected two images but got " << info.numberImages << " images";
    }
    visionx::ImageFormatInfo format = info.imageFormat;

    int width = format.dimension.width;
    int height = format.dimension.height;
    for (int i = 0; i < INPUT_IMAGE_COUNT; ++i)
    {
        inputImages[i] = &inputImageData[i];
        inputImages[i]->Set(width, height, CByteImage::eRGB24);
    }

    int imageSize = format.dimension.width *  format.dimension.height * format.bytesPerPixel;
    int totalSize = RESULT_IMAGE_COUNT * imageSize;
    // We set the timestamp in the process() method
    resultMetaInfo = new MetaInfoSizeBase(totalSize, totalSize, 0);

    enableResultImages(RESULT_IMAGE_COUNT, format.dimension, visionx::eRgb);
    for (int i = 0; i < RESULT_IMAGE_COUNT; ++i)
    {
        resultImages[i] = &resultImageData[i];
        resultImages[i]->Set(width, height, CByteImage::eRGB24);
    }

    visionx::MetaPointCloudFormatPtr pcFormat = getPointCloudFormat(imageProviderName);
    if (pcFormat->type != visionx::eColoredPoints)
    {
        throw LocalException() << "Unexpected point cloud type. Expected colored points but got: " << pcFormat->type;
    }
    int pcWidth = pcFormat->width;
    int pcHeight = pcFormat->height;
    pointCloud.reset(new pcl::PointCloud<pcl::PointXYZRGBA>(pcWidth, pcHeight));

    // Initialize debug visualization
    debugDrawer = getTopic<DebugDrawerInterfacePrx>(getProperty<std::string>("DebugDrawerTopicName").getValue());
    debugObserver = getTopic<DebugObserverInterfacePrx>(getProperty<std::string>("DebugObserverName").getValue());

    debugDrawer->clearLayer("KinRel");
}

void KinematicAnalyzer::process()
{
    ARMARX_VERBOSE << "waiting for images";
    if (!waitForImages(imageProviderName))
    {
        ARMARX_WARNING << "Timeout while waiting for images from " << imageProviderName;
        return;
    }
    if (!waitForPointClouds(imageProviderName))
    {
        ARMARX_WARNING << "Timeout while waiting for point clouds from " << imageProviderName;
        return;
    }

    // Get images including the metaInfo which contains the timestamp of the image to synchronize the robot clone
    ARMARX_VERBOSE << "getting images";
    armarx::MetaInfoSizeBasePtr inputMetaInfo;
    int imagesReceived = getImages(imageProviderName, inputImages, inputMetaInfo);
    if (imagesReceived < INPUT_IMAGE_COUNT)
    {
        ARMARX_WARNING << "Expected " << INPUT_IMAGE_COUNT << " but got " << imagesReceived;
        return;
    }

    if (!getPointClouds<pcl::PointXYZRGBA>(imageProviderName, pointCloud))
    {
        ARMARX_WARNING << "Could not get point cloud from " << imageProviderName;
        return;
    }

    // Compute results
    CByteImage* bgrImage = inputImages[0];
    CByteImage* weirdArmarXDetphImage = inputImages[1];
    cv::Mat colorImage(bgrImage->height, bgrImage->width, CV_8UC3, bgrImage->pixels);
    cv::Mat depthInMeters = visionx::convertWeirdArmarXToDepthInMeters(weirdArmarXDetphImage);

    // ArmarX timestamp to SI conversion
    long timestampInMicroseconds = inputMetaInfo->timeProvided;
    double timestamp = timestampInMicroseconds * 1.0e-6;

    // Do kinematic analysis
    onNextFrame(colorImage, depthInMeters, pointCloud, timestamp);

    // Copy images to result
    visionx::copyCvMatToIVT(colorImage, resultImages[0]);
    visionx::copyCvDepthToGrayscaleIVT(depthInMeters, resultImages[1]);

    // The result images use the same timestamp as the input images
    resultMetaInfo->timeProvided = inputMetaInfo->timeProvided;
    provideResultImages(resultImages, resultMetaInfo);
}

void KinematicAnalyzer::onNextFrame(cv::Mat color, cv::Mat depthInMeters,
                                    pcl::PointCloud<pcl::PointXYZRGBA>::Ptr const& pointCloud,
                                    double timestamp)
{
    // Do kinematic analysis
    kinrel::FeatureTrackerMeasurement featureTrackerMeasurement;
    featureTrackerMeasurement.rgb = color;
    featureTrackerMeasurement.depth = depthInMeters;
    featureTrackerMeasurement.pointCloud = pointCloud;
    featureTrackerMeasurement.timestamp = timestamp;

    kinrel::FeatureTrackerState featureTrackerState = featureTracker.process(featureTrackerMeasurement, rigidBodyPrediction);

    kinrel::RigidBodyTrackerResult rigidBodyResult = rigidBodyTracker.process(featureTrackerState, kinematicPrediction);

    // Prediction from rigid body tracker to feature tracker
    rigidBodyPrediction = rigidBodyResult.measurementPrediction;

    kinrel::MultiJointTrackerResult jointResult = jointTracker.process(rigidBodyResult.state, timestamp);

    // Prediction from joint tracker to rigid body tracker
    kinematicPrediction = jointResult.measurementPrediction;

    visualizeState(featureTrackerState, rigidBodyResult, jointResult);
}

void KinematicAnalyzer::visualizeState(kinrel::FeatureTrackerState const& featureTrackerState,
                                       kinrel::RigidBodyTrackerResult const& rigidBodyResult,
                                       kinrel::MultiJointTrackerResult const& jointResult)
{
    float drawScale = 1000.0f;
    kinrel::MultiJointState const& joints = *jointResult.state;
    for (auto& pair : joints)
    {
        int referenceBodyID = pair.first.first;
        if (referenceBodyID != 0)
        {
            continue;
        }

        kinrel::CombinedJointFilter const& cfilter = pair.second;

        StringVariantBaseMap probabilities;
        StringVariantBaseMap states;
        for (kinrel::JointFilter const* filter: cfilter.filters())
        {
            std::string typeName = kinrel::toString(filter->getType());
            probabilities[typeName] = new Variant(filter->getProbabilityOfJointFilter());

            states[typeName + "_q"] = new Variant(filter->joint_state);
            states[typeName + "_qv"] = new Variant(filter->joint_velocity);
            states[typeName + "_phi"] = new Variant(filter->joint_orientation_phi);
            states[typeName + "_theta"] = new Variant(filter->joint_orientation_theta);
            Eigen::Matrix2d cov = filter->uncertainty_joint_orientation_phitheta;
            states[typeName + "_cov_phi"] = new Variant(cov(0, 0));
            states[typeName + "_cov_theta"] = new Variant(cov(1, 1));
            Eigen::Vector3f position = filter->joint_position.cast<float>();
            states[typeName + "_x"] = new Variant(position.x());
            states[typeName + "_y"] = new Variant(position.y());
            states[typeName + "_z"] = new Variant(position.z());
        }
        std::string probChannelName = "Joint_" + std::to_string(cfilter.id) + "_Prob";
        debugObserver->setDebugChannel(probChannelName, probabilities);
        std::string stateChannelName = "Joint_" + std::to_string(cfilter.id) + "_State";
        debugObserver->setDebugChannel(stateChannelName, states);

        kinrel::JointFilter const& filter = *cfilter.filters()[kinrel::JointTypes::Revolute];
        //kinrel::JointFilter const& filter = cfilter.getMostProbableJointFilter();
        kinrel::JointType type = filter.getType();

        int jointId = filter.joint_id;
        int colorIndex = (jointId + 1) % COLORS_SIZE;
        DrawColor color = draw(COLORS[colorIndex]);
        switch (filter.getType())
        {
        case kinrel::JointType::Prismatic:
        {
            auto& pf = static_cast<kinrel::PrismaticJointFilter const&>(filter);
            Eigen::Vector3f position = drawScale * pf.joint_position.cast<float>();
            Eigen::Vector3f orientation = pf.joint_orientation.cast<float>();
            float state = (float)pf.joint_state;

            if (state < 0.0f)
            {
                state = -state;
                orientation = -orientation;
            }

            debugDrawer->removeCircleVisu("KinRel", "Circle_" + std::to_string(jointId));
            debugDrawer->setArrowVisu("KinRel", "Arrow" + std::to_string(jointId),
                                      new armarx::Vector3(position), new Vector3(orientation),
                                      color, drawScale * state, drawScale * 0.005f);

        } break;

        case kinrel::JointType::Revolute:
        {
            auto& rf = static_cast<kinrel::RevoluteJointFilter const&>(filter);
            Eigen::Vector3f position = drawScale * rf.joint_position.cast<float>();
            Eigen::Vector3f orientation = rf.joint_orientation.cast<float>();
            float state = (float)rf.joint_state;

            // Project onto x-z-plane
            float alpha = -position.y() / orientation.y();
            Eigen::Vector3f projectedPos = position + alpha * orientation;
            debugDrawer->setArrowVisu("KinRel", "Arrow" + std::to_string(jointId),
                                      new armarx::Vector3(projectedPos),
                                      new Vector3(orientation),
                                      color, drawScale * 0.4f,
                                      drawScale * 0.01f);

            debugDrawer->setCircleArrowVisu("KinRel", "Circle_" + std::to_string(jointId),
                                            new Vector3(projectedPos),
                                            new Vector3(orientation),
                                            drawScale * 0.4f,
                                            0.5 + state / (2 * M_PI),
                                            drawScale * 0.01f, color);
        } break;

        case kinrel::JointType::Disconnected:
        {
            // Do not visualize
            debugDrawer->removeCircleVisu("KinRel", "Circle_" + std::to_string(jointId));
            debugDrawer->removeArrowVisu("KinRel", "Arrow" + std::to_string(jointId));
        } break;

        default:
        {
            ARMARX_WARNING << "filter type is not visualized: " << kinrel::toString(type);
        }
        }
    }

    {
        DebugDrawerLineSet lines;
        for (auto& filterP : rigidBodyTracker.kalmanFilters)
        {
            kinrel::RigidBodyEKF const& filter = *filterP;
            auto const& predicted = filter.getBestPredictedMeasurement();

            // Feature trajectories
            lines.points.clear();
            lines.intensities.clear();
            auto color = COLORS[filter.id % COLORS_SIZE];
            DrawColor drawColor{color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, 0.5f};
            lines.colorFullIntensity = drawColor;
            lines.colorNoIntensity = drawColor;
            lines.lineWidth = 1.0f;
            int trailingCount = 30;
            for (pcl::PointXYZL const& point : predicted->points)
            {
                auto* feature = rigidBodyTracker.getFeature(point.label);
                if (feature)
                {
                    auto& trajectory = feature->trajectory;
                    int trajectoryBeginIndex = std::max((int)trajectory.size() - trailingCount, 0);
                    kinrel::FeaturePosition last = drawScale * trajectory.front();
                    bool first = true;
                    for (std::size_t index = trajectoryBeginIndex; index < trajectory.size(); ++index)
                    {
                        kinrel::FeaturePosition point = trajectory[index];
                        if (std::isfinite(point.x()) && std::isfinite(point.y()) && std::isfinite(point.z()))
                        {
                            point *= drawScale;
                            if (!first)
                            {
                                lines.points.push_back(DebugDrawerPointCloudElement{last.x(), last.y(), last.z()});
                                lines.points.push_back(DebugDrawerPointCloudElement{point.x(), point.y(), point.z()});
                                lines.intensities.push_back(1.0f);
                            }
                            last = point;
                            first = false;
                        }
                        else
                        {
                            ARMARX_WARNING << "Feature not finite: " << filter.id << " " << feature->id
                                           << " pos: " << point;
                        }
                    }
                }
            }
            debugDrawer->setLineSetVisu("KinRel", "Features_" + std::to_string(filter.id), lines);

            lines.points.clear();
            lines.intensities.clear();
            lines.lineWidth = 4.0f;
            drawColor.a = 1.0f;
            lines.colorFullIntensity = drawColor;
            lines.colorNoIntensity = drawColor;
            kinrel::FeaturePosition last = drawScale * filter.initial_location_of_centroid.cast<float>();
            bool first = true;
            int trajectoryBeginIndex = std::max((int)filter.trajectory.size() - trailingCount, 0);
            for (std::size_t index = trajectoryBeginIndex; index < filter.trajectory.size(); ++index)
            {
                kinrel::Displacement const& pose = filter.trajectory[index];

                kinrel::FeaturePosition point = pose.translation().cast<float>();

                if (std::isfinite(point.x()) && std::isfinite(point.y()) && std::isfinite(point.z()))
                {
                    point *= drawScale;
                    if (!first)
                    {
                        lines.points.push_back(DebugDrawerPointCloudElement{last.x(), last.y(), last.z()});
                        lines.points.push_back(DebugDrawerPointCloudElement{point.x(), point.y(), point.z()});
                        lines.intensities.push_back(1.0f);
                    }
                    last = point;
                    first = false;
                }
                else
                {
                    ARMARX_WARNING << "Body trajectory not finite: " << filter.id
                                   << " pos: " << point;
                }

            }

            kinrel::Displacement const& currentPose = filter.trajectory.back();
            Eigen::Vector3f currentPosition = drawScale * currentPose.translation().cast<float>();
            Eigen::Matrix3f currentOrientation = currentPose.rotation().toRotationMatrix().cast<float>();
            debugDrawer->setSphereVisu("KinRel", "Sphere_" + std::to_string(filter.id),
                                       new Vector3(currentPosition), drawColor, drawScale * 0.02f);
            // Coord system is too big to see anything
            debugDrawer->setPoseVisu("KinRel", "Coord_" + std::to_string(filter.id),
                                     new Pose(currentOrientation, currentPosition));

            debugDrawer->setLineSetVisu("KinRel", "Pose_" + std::to_string(filter.id), lines);
        }
    }

}

armarx::PropertyDefinitionsPtr KinematicAnalyzer::createPropertyDefinitions()
{
    return armarx::PropertyDefinitionsPtr(new KinematicAnalyzerPropertyDefinitions(
                                      getConfigIdentifier()));
}

