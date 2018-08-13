#pragma once

#include <ArmarXCore/observers/variant/Variant.h>

#include <SemanticObjectRelations/SupportAnalysis/SupportGraph.h>

#include <SemantiX/interface/SupportGraph.h>

namespace armarx
{

    namespace VariantType
    {
        const VariantTypeId SupportGraphVariant = SupportGraphVariant = Variant::addTypeName("::armarx::SupportGraphBase");
    }


    class SupportGraphVariant : virtual public SupportGraphBase
    {
        template <class BaseClass, class VariantClass> friend class GenericFactory;
        
    public:
        
        SupportGraphVariant();
        
        
        
    };
    
}
