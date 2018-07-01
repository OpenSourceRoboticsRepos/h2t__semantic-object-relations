#include "SupportAnalysis.h"

#include <SemanticObjectRelations/Hooks/Log.h>

#include <boost/graph/transpose_graph.hpp>

namespace semrel
{

SupportAnalysisVisualizerInterfacePtr SupportAnalysis::visualizer( 
        new SupportAnalysisVisualizerInterface());

void SupportAnalysis::setVisualizer(SupportAnalysisVisualizerInterfacePtr&& visualizer)
{
    SupportAnalysis::visualizer = std::move(visualizer);
}

SupportAnalysisVisualizerInterface& SupportAnalysis::visu()
{
    return *visualizer;
}


SupportAnalysis::SupportAnalysis(bool enableUncertaintyDetection) :
    uncertaintyDetectionEnabled(enableUncertaintyDetection)
{
}


SupportGraph SupportAnalysis::performSupportAnalysis(const ShapeList& objects) const
{
    SupportGraph actGraph = geometricReasoning.performGeometricReasoning(objects);

    SupportGraph supportGraph = buildSupportGraph(actGraph);

    if (uncertaintyDetectionEnabled)
    {
        supportGraph = uncertaintyDetection.performUncertaintyDetection(supportGraph);
    }

    return supportGraph;  
}

SupportGraph SupportAnalysis::buildSupportGraph(const SupportGraph& act) const
{
    RelationGraphBoost<SupportVertex, SupportEdge> suppBoost;
    boost::transpose_graph(act.asBoost(), suppBoost);
    SupportGraph supp(suppBoost);
    return supp;
}

void SupportAnalysis::setUncertaintyDetectionEnabled(bool enabled)
{
    uncertaintyDetectionEnabled = enabled;
}

void SupportAnalysis::setGravityVector(const Eigen::Vector3f& gravity)
{
    geometricReasoning.setGravityVector(gravity);
    uncertaintyDetection.setGravityVector(gravity);
}

void SupportAnalysis::setContactMargin(float margin)
{
    geometricReasoning.setContactMargin(margin);
}

void SupportAnalysis::setVertSepPlaneAngleMax(float angleMax)
{
    geometricReasoning.setVertSepPlaneAngleMax(angleMax);
}

void SupportAnalysis::setVertSepPlaneAssumeSupport(bool assumeSupport)
{
    geometricReasoning.setVertSepPlaneAssumeSupport(assumeSupport);
}

void SupportAnalysis::setSupportAreaRatioMin(float supportAreaRatioMin)
{
    uncertaintyDetection.setSupportAreaRatioMin(supportAreaRatioMin);
}

void SupportAnalysis::setFloorID(std::size_t floorID)
{
    uncertaintyDetection.setFloorID(floorID);
}

void SupportAnalysis::setFloorAgnostic()
{
    uncertaintyDetection.setFloorAgnostic();
}

}
