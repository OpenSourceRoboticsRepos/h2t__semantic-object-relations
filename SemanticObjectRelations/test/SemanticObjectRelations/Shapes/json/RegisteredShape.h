#pragma once

#include <SemanticObjectRelations/Shapes.h>
#include <SemanticObjectRelations/Shapes/json.h>

#include "tools.h"


namespace semrel::test
{

    class RegisteredShape : public Shape
    {
    public:

        using Shape::Shape;

        RegisteredShape(const Eigen::Vector3f& position, const Eigen::Quaternionf& orientation,
                        int customData, ShapeID id);


        // Shape interface
        Eigen::Vector3f getPosition() const override { return position; }
        void setPosition(const Eigen::Vector3f& position) override { this->position = position; }

        Eigen::Quaternionf getOrientation() const override { return orientation; }
        void setOrientation(const Eigen::Quaternionf& orientation) override { this->orientation = orientation; }

        TriMesh getTriMeshLocal() const override { return {}; }
        float getBoundingSphereRadius() const override { return 1; }
        std::shared_ptr<btCollisionShape> getBulletCollisionShape(float margin) const override { (void) margin; return nullptr; }
        void addMargin(float margin) override { (void) margin; }


        Eigen::Vector3f position;
        Eigen::Quaternionf orientation;

        int customData;

    private:

        static const int _registration_dummy;

    };


    void to_json(nlohmann::json& j, const RegisteredShape& rhs);
    void from_json(const nlohmann::json& j, RegisteredShape& rhs);




    template <>
    RegisteredShape makeShape<RegisteredShape>();

    void check_equal_derived(const RegisteredShape& lhs, const RegisteredShape& rhs);

}

