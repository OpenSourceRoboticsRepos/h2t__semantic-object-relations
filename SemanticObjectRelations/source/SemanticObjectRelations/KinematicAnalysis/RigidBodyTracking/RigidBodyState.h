#pragma once

#include <Eigen/Core>
#include <Eigen/Lgsm>

#include <vector>

namespace kinrel
{

typedef Eigen::Matrix<double, 6, 6> Covariance6D;

struct RigidBodyState
{
    int id;
    // Why do represent the pose as a twist?
    // FIXME: Try to use a Matrix4f instead
    //Eigen::Twistd pose;
    Eigen::Displacementd pose;
    Covariance6D poseCovariance;
    Eigen::Twistd velocity;
    Covariance6D velocityCovariance;
    Eigen::Vector3d centroid;
};

typedef std::vector<RigidBodyState> MultiRigidBodyState;

}
