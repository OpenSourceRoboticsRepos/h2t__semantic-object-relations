#include "ContactPoint.h"

using namespace semrel;

ContactPoint::ContactPoint()
{
    
}

ContactPoint::ContactPoint(ShapeID idA, ShapeID idB, 
                           const Eigen::Vector3f& position, 
                           const Eigen::Vector3f& normal, 
                           bool normalOnB) :
    idA(idA), idB(idB), position(position)
{
    normalOnB ? setNormalOnB(normal) : setNormalOnA(normal);
}

ShapeID ContactPoint::getIdA() const
{
    return idA;
}

void ContactPoint::setIdA(ShapeID id)
{
    this->idA = id;
}

ShapeID ContactPoint::getIdB() const
{
    return idB;
}

void ContactPoint::setIdB(ShapeID id)
{
    this->idB = id;
}

Eigen::Vector3f ContactPoint::getPosition() const
{
    return position;
}

void ContactPoint::setPosition(const Eigen::Vector3f& value)
{
    position = value;
}

Eigen::Vector3f ContactPoint::getNormalOnA() const
{
    return -normalOnB;
}

void ContactPoint::setNormalOnA(const Eigen::Vector3f& value)
{
    normalOnB = -value;
}

Eigen::Vector3f ContactPoint::getNormalOnB() const
{
    return normalOnB;
}

void ContactPoint::setNormalOnB(const Eigen::Vector3f& value)
{
    normalOnB = value;
}

namespace semrel
{

    std::ostream& operator<<(std::ostream& os, const ContactPoint& cp)
    {
        Eigen::IOFormat iofPos(6, 0, "", " ", "", "", "[", "]");
        Eigen::IOFormat iofNorm = iofPos;
        iofNorm.precision = 3;
        
        os << "ContactPoint (" << cp.idA << "--" << cp.idB
           << " at " << cp.position.format(iofPos)
           << " with normal " << cp.getNormalOnA().format(iofNorm) << " on A)";
        return os;
    }
    
}
