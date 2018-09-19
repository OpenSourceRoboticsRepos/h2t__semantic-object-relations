#pragma once

#include <SemanticObjectRelations/KinematicAnalysis/Utils.h>

#include <Eigen/Core>
#include <vector>

namespace kinrel
{

typedef Eigen::Matrix<double, 6, 6> Covariance6D;

struct RigidBodyState
{
    int id;
    Displacement pose;
    Matrix6d poseCovariance;
    Twist velocity;
    Matrix6d velocityCovariance;
    Eigen::Vector3d centroid;
};

typedef std::vector<RigidBodyState> MultiRigidBodyState;

}
