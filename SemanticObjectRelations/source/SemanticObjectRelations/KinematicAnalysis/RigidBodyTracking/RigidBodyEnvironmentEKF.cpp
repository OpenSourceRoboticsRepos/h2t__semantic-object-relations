#include "RigidBodyEnvironmentEKF.h"

#include <SemanticObjectRelations/KinematicAnalysis/FeatureTracking/FeatureDatabase.h>

#include <SemanticObjectRelations/KinematicAnalysis/Utils.h>

namespace kinrel
{

RigidBodyEnvironmentEKF::RigidBodyEnvironmentEKF(RigidBodyEKFParameters const* params, FeatureDatabase* featureDb)
    : RigidBodyEKF(Trajectory(), Twist::Zero(), params, featureDb)
{
    id = 0;
    pose = Eigen::Matrix4d::Identity();
    velocity = Twist::Zero();
    pose_covariance.setZero();
    velocity_covariance.setZero();

    //this->_motion_constraint = NO_MOTION;


    // To avoid segmentation fault because the features are as old as the rigid body
    // Why?
    trajectory.push_back(this->pose);
    trajectory.push_back(this->pose);
    trajectory.push_back(this->pose);
    trajectory.push_back(this->pose);
}

void RigidBodyEnvironmentEKF::predictState(double timeDelta)
{
    // We only support NO_MOTION prediction for the environment at the moment
    // if(this->_motion_constraint == NO_MOTION)
    {
        for (RigidBodyPrediction& prediction : predictions)
        {
            prediction.pose = pose;
        }
        return;
    }

#if 0
    switch(this->_computation_type)
    {

    case STATIC_ENVIRONMENT_ICP_TRACKER:
    {
        Twist predicted_delta_pose_vh = timeDelta * this->_velocity;
        this->predicted_pose_vh = predicted_delta_pose_vh.exp().toHomogeneousMatrix()*_pose;
        this->predicted_pose_bh = pose;
    }
        break;
    case STATIC_ENVIRONMENT_EKF_TRACKER:
    {
        RBFilter::predictState(time_interval_ns);
    }
        break;

    default:
        ROS_ERROR_STREAM_NAMED("StaticEnvironmentFilter.predictState","Wrong StaticEnvironment computation_type!");
        break;
    }
#endif
}

void RigidBodyEnvironmentEKF::correctState()
{
    // The problem is that the StaticEnvironmentFilter is created at the beggining when only one location per feature is available
    // There is no way to correct the state with only one location per feature
    static bool first_time = true;
    if(first_time)
    {
        this->trajectory.push_back(this->pose);
        first_time = false;
        return;
    }

    // if(this->_motion_constraint == NO_MOTION)
    {
        velocity = Twist::Zero();
        trajectory.push_back(pose);
        return;
    }

#if 0
    switch(this->_computation_type)
    {

    case STATIC_ENVIRONMENT_ICP_TRACKER:
    {
        // I follow the convention of "Introduction to robotics" by Craig
        // The first fram is the reference (left upper index) and the second frame is the referred (left lower index)
        // se -> static environment
        // set -> static environment at time t
        // Example: setnext_set_T is describes the frame "static environment at time t" wrt the frame "static environment at time tnext"
        tf::Transform set_setnext_Tf;
        this->estimateDeltaMotion(this->_supporting_features_ids, set_setnext_Tf);

        Eigen::Matrix4d set_setnext_T;
        set_setnext_Tf.getOpenGLMatrix(set_setnext_T.data());

        Twist set_setnext_Twist;
        TransformMatrix2Twist(set_setnext_T, set_setnext_Twist);

        this->_velocity = set_setnext_Twist/(this->_loop_period_ns/1e9);

        // Accumulate the new delta into the absolute pose of the static environment wrt the camera
        this->_pose = this->_pose*set_setnext_T;

        this->_trajectory.push_back(this->_pose);

        constrainMotion();
    }
        break;
    case STATIC_ENVIRONMENT_EKF_TRACKER:
    {
        RBFilter::correctState();

        constrainMotion();
    }
        break;

    default:
        ROS_ERROR_STREAM_NAMED("StaticEnvironmentFilter.correctState","Wrong StaticEnvironment computation_type!");
        break;
    }
#endif
}

void RigidBodyEnvironmentEKF::addSupportingFeature(int supporting_feat_id)
{
    this->supporting_features_ids.insert(supporting_feat_id);

    // Predict feature location based on velocity hypothesis

    FeaturePosition predicted_location_velocity = this->featureDb->get(supporting_feat_id)->lastLocation();
    pcl::PointXYZL predicted_feature_pcl = toPoint(predicted_location_velocity, supporting_feat_id);
    RigidBodyPrediction& prediction_velocity = predictions[RigidBodyPredictionStrategies::Velocity];
    prediction_velocity.measurement_pc->points.push_back(predicted_feature_pcl);
    prediction_velocity.measurement_map[supporting_feat_id] = predicted_location_velocity;

    // Predict feature location based on brake hypothesis (same as last)
    FeaturePosition predicted_location_brake = this->featureDb->get(supporting_feat_id)->lastLocation();
    predicted_feature_pcl = toPoint(predicted_location_brake, supporting_feat_id);
    RigidBodyPrediction& prediction_brake = predictions[RigidBodyPredictionStrategies::Brake];
    prediction_brake.measurement_pc->points.push_back(predicted_feature_pcl);
    prediction_brake.measurement_map[supporting_feat_id] = predicted_location_brake;
}

}
