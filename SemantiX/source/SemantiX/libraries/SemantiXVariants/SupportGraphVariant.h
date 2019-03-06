#pragma once

#include <ArmarXCore/observers/variant/Variant.h>

#include <SemanticObjectRelations/SupportAnalysis/SupportGraph.h>

#include <SemantiX/interface/SupportGraph.h>

namespace armarx
{

    namespace VariantType
    {
        const VariantTypeId SupportVertexVariant = Variant::addTypeName("::armarx::SupportVertexBase");
        const VariantTypeId SupportEdgeVariant = Variant::addTypeName("::armarx::SupportEdgeBase");
        const VariantTypeId SupportGraphVariant = Variant::addTypeName("::armarx::SupportGraphBase");
    }

    
    class SupportVertexVariant : virtual public SupportVertexBase
    {
        template <class BaseClass, class VariantClass> friend class GenericFactory;
        
    public:
        
        SupportVertexVariant();
        SupportVertexVariant(long shapeID, bool udEnabled, float udSupportAreaRatio, bool udSafe);
        explicit SupportVertexVariant(const semrel::SupportGraph::ConstVertex& vertex);

        /**
         * @brief Converts this to a `semrel::SupportVertex`.
         * The object pointer is set to nullptr.
         */
        semrel::SupportVertex toVertexAttrib() const;
        
        // VariantDataClass interface
        virtual Ice::ObjectPtr ice_clone() const override;
        virtual VariantDataClassPtr clone(const Ice::Current& = Ice::emptyCurrent) const override;
        virtual std::string output(const Ice::Current& = Ice::emptyCurrent) const override;
        virtual Ice::Int getType(const Ice::Current& = Ice::emptyCurrent) const override;
        virtual bool validate(const Ice::Current& = Ice::emptyCurrent) override;
        
        // Serializable interface
        virtual void serialize(const ObjectSerializerBasePtr& serializer, const Ice::Current& = Ice::emptyCurrent) const override;
        virtual void deserialize(const ObjectSerializerBasePtr& serializer, const Ice::Current& = Ice::emptyCurrent) override;
    };

    using SupportVertexVariantPtr = IceInternal::Handle<SupportVertexVariant>;
    
    
    class SupportEdgeVariant : virtual public SupportEdgeBase
    {
        template <class BaseClass, class VariantClass> friend class GenericFactory;
        
    public:
        
        SupportEdgeVariant();
        SupportEdgeVariant(long sourceID, long targetID, bool verticalSeparatingPlane, bool fromUncertaintyDetection);
        explicit SupportEdgeVariant(const semrel::SupportGraph::ConstEdge& edge);

        semrel::SupportEdge toEdgeAttrib() const;
        
        // VariantDataClass interface
        virtual Ice::ObjectPtr ice_clone() const override;
        virtual VariantDataClassPtr clone(const Ice::Current& = Ice::emptyCurrent) const override;
        virtual std::string output(const Ice::Current& = Ice::emptyCurrent) const override;
        virtual Ice::Int getType(const Ice::Current& = Ice::emptyCurrent) const override;
        virtual bool validate(const Ice::Current& = Ice::emptyCurrent) override;
        
        // Serializable interface
        virtual void serialize(const ObjectSerializerBasePtr& serializer, const Ice::Current& = Ice::emptyCurrent) const override;
        virtual void deserialize(const ObjectSerializerBasePtr& serializer, const Ice::Current& = Ice::emptyCurrent) override;
    };

    using SupportEdgeVariantPtr = IceInternal::Handle<SupportEdgeVariant>;
    

    class SupportGraphVariant : virtual public SupportGraphBase
    {
        template <class BaseClass, class VariantClass> friend class GenericFactory;
        
    public:
        
        SupportGraphVariant();
        SupportGraphVariant(const SupportVertexBaseList& vertices, const SupportEdgeBaseList& edges);
        explicit SupportGraphVariant(const semrel::SupportGraph& supportGraph);

        /**
         * @brief toSupportGraph
         * @param objects
         * @return 
         */
        semrel::SupportGraph toSupportGraph(semrel::ShapeList& objects) const;
        
        // VariantDataClass interface
        virtual Ice::ObjectPtr ice_clone() const override;
        virtual VariantDataClassPtr clone(const Ice::Current& = Ice::emptyCurrent) const override;
        virtual std::string output(const Ice::Current& = Ice::emptyCurrent) const override;
        virtual Ice::Int getType(const Ice::Current& = Ice::emptyCurrent) const override;
        virtual bool validate(const Ice::Current& = Ice::emptyCurrent) override;
        
        
        // Serializable interface
        virtual void serialize(const ObjectSerializerBasePtr& serializer, const Ice::Current& = Ice::emptyCurrent) const override;
        virtual void deserialize(const ObjectSerializerBasePtr& serializer, const Ice::Current& = Ice::emptyCurrent) override;
        
    };
    
    using SupportGraphVariantPtr = IceInternal::Handle<SupportGraphVariant>;
    
}
