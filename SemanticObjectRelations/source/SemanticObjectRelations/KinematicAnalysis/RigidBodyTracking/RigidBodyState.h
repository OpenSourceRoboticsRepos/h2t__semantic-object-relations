#pragma once

#include <SemanticObjectRelations/KinematicAnalysis/Utils.h>

#include <Eigen/Core>
#include <Eigen/Lgsm>

#include <vector>

namespace kinrel
{

typedef Eigen::Matrix<double, 6, 6> Covariance6D;

struct RigidBodyState
{
    int id;
    Displacement pose;
    Covariance6D poseCovariance;
    Twist velocity;
    Covariance6D velocityCovariance;
    Eigen::Vector3d centroid;
};

typedef std::vector<RigidBodyState> MultiRigidBodyState;

}
