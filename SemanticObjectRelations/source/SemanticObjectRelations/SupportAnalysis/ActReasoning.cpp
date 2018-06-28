#include "ActReasoning.h"

#include <SemanticObjectRelations/Hooks/Log.h>

#include "SupportAnalysis.h"

using namespace semrel;
using namespace Eigen;

ActReasoning::ActReasoning(const Vector3f& gravity, 
                           float verticalPlaneAngleMax) :
    vertSepPlaneAngleMax(verticalPlaneAngleMax)
{
    setGravityVector(gravity);
}

ActReasoning::Result ActReasoning::decideAct(
    const ShapePtr& objectA,
    const ShapePtr& objectB,
    const ContactPointList& contactPoints)
{
    // construct separating plane
    Hyperplane3f sepPlane = constructSeparatingPlane(contactPoints);

    float upDotNormal = up.dot(sepPlane.normal());

    // if necessary, flip plane so normal points upwards
    if (upDotNormal < 0)
    {
        sepPlane = Hyperplane3f(- sepPlane.normal(), - sepPlane.offset());
        upDotNormal *= -1;
    }

    std::size_t visuID = objectA->getID() + (objectB->getID() << 16);
    SupportAnalysis::visu().drawPlane(sepPlane, getCentroid(contactPoints),
                                       visuID - (visuID) % 3 + 2, 150.,
                                       50. /* 0 to disable normals */);

    // check for vertical plane <=> normal is horizontal <=> perpendicular to up

    // up * normal  = cos(theta)
    // => theta = arccos(up * normal) in [0 .. PI] (up * normal is positive)
    // theta is 90 deg if normal horizontal, and 0 if normal vertical

    float theta = acos(upDotNormal) * 180. / M_PI;

    float separatingPlaneAngle = 90 - theta;
    
    if (separatingPlaneAngle <= vertSepPlaneAngleMax)
    {
        // => vertical plane
        return VERT_SEP_PLANE;
    }


    // decide whether A or B is up
    float signedDistA = sepPlane.signedDistance(objectA->getPosition());
    float signedDistB = sepPlane.signedDistance(objectB->getPosition());
    if (signedDistA > 0 && signedDistB < 0)
    {
        return A_ACTS;
    }
    else if (signedDistA < 0 && signedDistB > 0)
    {
        return B_ACTS;
    }
    else
    {
        // both objects centers are on the same side of the plane
        // this can happen due to the contact margin
        // if the objects touch at a point far away of the center

        // in these cases, just use the contact normals
        // I think the normals always align

        int votesA = 0;
        int votesB = 0;
        for (const ContactPoint& cp : contactPoints)
        {
            Vector3f normalOnB = cp.getNormalOnB();

            // check wether normal is aligned with plane normal (points upwards)
            if (normalOnB.dot(sepPlane.normal()) > 0)
            {
                // aligned => normalOnB points to upper side => A is up
                votesA++;
            }
            else
            {
                votesB++;
            }
        }
        if (votesA > votesB)
        {
            return A_ACTS;
        }
        else if (votesA < votesB)
        {
            return B_ACTS;
        }
        else
        {
            // same votes => vertical sep plane
            // although I dont think this occurs because the normals are usually aligned
            return VERT_SEP_PLANE;
        }
    }
}

Hyperplane3f ActReasoning::constructSeparatingPlane(const ContactPointList& contactPoints)
{
    std::size_t numContacts = contactPoints.size();

    switch (numContacts)
    {
        case 0:
            throw std::logic_error("Got contact edge with 0 contact points.");
            break;

        case 1:
        {
            const ContactPoint& cp = contactPoints.front();
            return Hyperplane3f(cp.getNormalOnB(), cp.getPosition());
        }
        break;

        case 2:
        {
            const ContactPoint& cp1 = contactPoints[0];
            const ContactPoint& cp2 = contactPoints[1];

            Vector3f normal = (cp1.getNormalOnB() + cp2.getNormalOnB()).normalized();
            Vector3f position = 0.5 * (cp1.getPosition() + cp2.getPosition());

            return Hyperplane3f(normal, position);
        }
        break;

        case 3:
        {
            return Hyperplane3f::Through(contactPoints[0].getPosition(),
                                         contactPoints[1].getPosition(),
                                         contactPoints[2].getPosition());
        }
        break;

        default: // > 3
        {
            SR_LOG_DEBUG << numContacts << " contacts => Use SVD";

            // compute centroid
            Vector3f centroid(0, 0, 0);
            for (auto& cp : contactPoints)
            {
                centroid += cp.getPosition();
            }
            centroid /= numContacts;

            /* find SVD of A:
             * [                   ]
             * [ (c1-c) ... (cm-c) ] (3xm)
             * [                   ]
             *
             * Best normal is left singular vector of least singular value
             * according to: https://math.stackexchange.com/a/99317
             */

            // build A
            MatrixXf A(3, numContacts);
            for (std::size_t i = 0; i < numContacts; ++i)
            {
                A.col(i) = contactPoints[i].getPosition() - centroid;
            }

            // compute SVD
            JacobiSVD<MatrixXf> svd(A, ComputeFullU);

            // A is 3xm => U is 3x3, V is mxm
            Vector3f normal = svd.matrixU().col(2);

            return Hyperplane3f(normal, centroid);
        }
        break;
    }
}


void ActReasoning::setGravityVector(const Eigen::Vector3f& gravity)
{
    up = - gravity.normalized();
}

void ActReasoning::setVertSepPlaneAngleMax(float angleMax)
{
    vertSepPlaneAngleMax = angleMax;
}

Vector3f ActReasoning::getCentroid(const ContactPointList& contactPoints)
{
    Eigen::Vector3f centroid(0, 0, 0);
    for (const auto& cp : contactPoints)
    {
        centroid += cp.getPosition();
    }
    centroid /= contactPoints.size();
    return centroid;
}

