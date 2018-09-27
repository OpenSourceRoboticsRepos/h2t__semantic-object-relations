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
    UncertainPose pose;
    UncertainVelocity velocity;
    Eigen::Vector3d centroid;
};

typedef std::vector<RigidBodyState> MultiRigidBodyState;

}
