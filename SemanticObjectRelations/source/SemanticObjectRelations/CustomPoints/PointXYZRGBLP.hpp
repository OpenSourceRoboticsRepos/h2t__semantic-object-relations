//
// Created by christoph on 03.06.19.
//

#include "PointXYZRGBLP.h"

#include <Eigen/Core>
#include <ostream>

namespace pcl
{

    struct EIGEN_ALIGN16 _PointXYZRGBLP
    {
        PCL_ADD_POINT4D; // This adds the members x,y,z which can also be accessed using the point (which is float[4])
        PCL_ADD_RGB;
        PCL_ADD_NORMAL4D; // This adds the member normal[3] which can also be accessed using the point (which is float[4])
        union
        {
            struct
            {
                uint32_t label;
                // Aleatoric variability is the natural randomness in a process; corresponds to the existence uncertainty of the point
                float aleatoric;
                // Epistemic uncertainty is the scientific uncertainty in the model of the process. It is due to
                // limited data and knowledge. Corresponds to the label uncertainty
                float epistemic;
            };
            float data_c[4];
        };
        EIGEN_MAKE_ALIGNED_OPERATOR_NEW
    };

    PCL_EXPORTS std::ostream& operator << (std::ostream& os, const PointXYZRGBLP& p);
    struct EIGEN_ALIGN16 PointXYZRGBLP : public _PointXYZRGBLP
    {
        inline PointXYZRGBLP(const _PointXYZRGBLP& p)
        {
            x = p.x;
            y = p.y;
            z = p.z;
            data[3] = 1.0f;
            rgba = p.rgba;
            label = p.label;
            aleatoric = p.aleatoric;
            epistemic = p.epistemic;
        }

        inline PointXYZRGBLP()
        {
            x = y = z = 0.0f;
            data[3] = 1.0f;
            r = g = b = 0;
            a = 255;
            label = 0;
            aleatoric = 0.0f;
            epistemic = 0.0f;
        }
        inline PointXYZRGBLP(uint8_t _r, uint8_t _g, uint8_t _b, uint32_t _label)
        {
            x = y = z = 0.0f;
            data[3] = 1.0f;
            r = _r;
            g = _g;
            b = _b;
            a = 255;
            label = _label;
            aleatoric = 0.0f;
            epistemic = 0.0f;
        }

        friend std::ostream& operator << (std::ostream& os, const PointXYZRGBLP& p);
        EIGEN_MAKE_ALIGNED_OPERATOR_NEW
    };

}