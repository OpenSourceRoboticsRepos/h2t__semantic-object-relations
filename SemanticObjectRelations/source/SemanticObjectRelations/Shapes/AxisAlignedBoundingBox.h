#pragma once

#include <Eigen/Core>


namespace Eigen
{
    using Matrix32f = Eigen::Matrix<float, 3, 2>;
}


namespace semrel
{
    struct AxisAlignedBoundingBox
    {
        struct CenterProxy;

        /// Constructs an AABB centered at (0, 0, 0) with extents (1, 1, 1).
        AxisAlignedBoundingBox();

        AxisAlignedBoundingBox(const Eigen::Matrix32f& limits);

        const Eigen::Matrix32f limits() const;
        Eigen::Matrix32f& limits();
        void setLimits(const Eigen::Matrix32f& value);

        const Eigen::Vector3f min() const;
        Eigen::Matrix32f::ColXpr min();
        void setMin(const Eigen::Vector3f& value);

        const Eigen::Vector3f max() const;
        Eigen::Matrix32f::ColXpr max();
        void setMax(const Eigen::Vector3f& value);

        const Eigen::Vector3f center() const;
        void setCenter(const Eigen::Vector3f& value);
        const Eigen::Vector3f extents() const;
        void setExtents(const Eigen::Vector3f& value);

        const Eigen::Vector2f limitsX() const;
        Eigen::Matrix32f::RowXpr limitsX();
        void setLimitsX(const Eigen::Vector2f& value);

        const Eigen::Vector2f limitsY() const;
        Eigen::Matrix32f::RowXpr limitsY();
        void setLimitsY(const Eigen::Vector2f& value);

        const Eigen::Vector2f limitsZ() const;
        Eigen::Matrix32f::RowXpr limitsZ();
        void setLimitsZ(const Eigen::Vector2f& value);

        float minX() const;
        float& minX();
        void setMinX(const float value);
        float maxX() const;
        float& maxX();
        void setMaxX(const float value);

        float minY() const;
        float& minY();
        void setMinY(const float value);
        float maxY() const;
        float& maxY();
        void setMaxY(const float value);

        float minZ() const;
        float& minZ();
        void setMinZ(const float value);
        float maxZ() const;
        float& maxZ();
        void setMaxZ(const float value);


    private:

        /**
         * @brief The limits structured as follows:
         *
         * @code
         *    min    max
         * [ min_x  max_x ]  <- x
         * [ min_y  max_y ]  <- y
         * [ min_z  max_z ]  <- z
         * @endcode
         */
        Eigen::Matrix32f _limits = Eigen::Matrix32f::Zero();

    };

}
