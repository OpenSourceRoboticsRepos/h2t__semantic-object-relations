#include "ContactPoint.h"

namespace semrel
{

ContactPoint::ContactPoint()
{
    
}

ContactPoint::ContactPoint(const Shape *shapeA, const Shape* shapeB,
                           const Eigen::Vector3f& position,
                           const Eigen::Vector3f& normal,
                           bool normalOnB)
    : shapeA(shapeA), shapeB(shapeB), position(position)
{
    normalOnB ? setNormalOnB(normal) : setNormalOnA(normal);
}

const Shape* ContactPoint::getShapeA() const
{
    return shapeA;
}

void ContactPoint::setShapeA(const Shape* shape)
{
    shapeA = shape;
}

const Shape* ContactPoint::getShapeB() const
{
    return shapeB;
}

void ContactPoint::setShapeB(const Shape* shape)
{
    shapeB = shape;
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

std::ostream& operator<<(std::ostream& os, const ContactPoint& cp)
{
    Eigen::IOFormat iofPos(6, 0, "", " ", "", "", "[", "]");
    Eigen::IOFormat iofNorm = iofPos;
    iofNorm.precision = 3;

    os << "ContactPoint (" << cp.shapeA->getID() << "--" << cp.shapeB->getID()
       << " at " << cp.position.format(iofPos)
       << " with normal " << cp.getNormalOnA().format(iofNorm) << " on A)";
    return os;
}

}
