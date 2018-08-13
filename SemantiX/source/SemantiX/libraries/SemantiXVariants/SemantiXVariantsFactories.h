#pragma once

#include <ArmarXCore/core/system/FactoryCollectionBase.h>

#include "ShapeVariants.h"


namespace armarx
{
    namespace ObjectFactories
    {
        class ShapePrimitivesFactories : public FactoryCollectionBase
        {
        public:
            ObjectFactoryMap getFactories()
            {
                ObjectFactoryMap map;
                add<armarx::BoxBase, BoxVariant>(map);
                add<armarx::CylinderBase, CylinderVariant>(map);
                add<armarx::SphereBase, SphereVariant>(map);
                add<armarx::MeshShapeBase, MeshShapeVariant>(map);
                add<armarx::ShapeBaseList, ShapeVariantList>(map);
                return map;
            }
            static const FactoryCollectionBaseCleanUp ShapePrimitivesFactoriesVar;
        };
    }
}

