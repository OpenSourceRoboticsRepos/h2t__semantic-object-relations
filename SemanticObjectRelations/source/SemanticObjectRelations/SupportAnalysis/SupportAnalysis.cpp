#include "SupportAnalysis.h"

#include <SemanticObjectRelations/Hooks/Log.h>

#include <boost/graph/transpose_graph.hpp>

namespace semrel
{

std::ostream& operator <<(std::ostream& os, const std::set<ShapeID>& idSet)
{
    os << "{ ";
    for (ShapeID id : idSet)
    {
        os << id << " ";
    }
    os << "}";
    return os;
}

SupportAnalysisVisualizerPtr SupportAnalysis::visualizer( 
        new SupportAnalysisVisualizer());

void SupportAnalysis::setVisualizer(SupportAnalysisVisualizerPtr&& visualizer)
{
    SupportAnalysis::visualizer = std::move(visualizer);
}

SupportAnalysisVisualizer& SupportAnalysis::visu()
{
    return *visualizer;
}


SupportAnalysis::SupportAnalysis(bool enableUncertaintyDetection) :
    uncertaintyDetectionEnabled(enableUncertaintyDetection)
{
}


SupportGraph SupportAnalysis::performSupportAnalysis(
        const ShapeList& objects, std::set<ShapeID> safeObjectIDs) const
{
    SR_LOG_INFO << "=== STARTING SUPPORT ANALYSIS ===";
    
    SR_LOG_INFO << "-- Determining act relation --";
    SupportGraph actGraph = geometricReasoning.performGeometricReasoning(objects);

    SR_LOG_INFO << "-- Building support graph from act graph --";
    SupportGraph supportGraph = buildSupportGraph(actGraph);
    
    if (uncertaintyDetectionEnabled)
    {
        SR_LOG_INFO << "-- Uncertainty Detection --";
        if (safeObjectIDs.empty())
        {
            insertUnsupportedObjects(supportGraph, safeObjectIDs);
        }
        SR_LOG_INFO << "-- (Safe object IDs: " << safeObjectIDs << ")";
        
        supportGraph = uncertaintyDetection.performUncertaintyDetection(
                    supportGraph, safeObjectIDs);
    }

    SupportAnalysis::visu().drawSupportGraph(supportGraph);
    
    SR_LOG_INFO << "=== SUPPORT ANALYSIS FINISHED ===";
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

void SupportAnalysis::insertUnsupportedObjects(
        const SupportGraph& supportGraph, std::set<ShapeID>& ids)
{
    for (SupportGraph::ConstVertex v : supportGraph.vertices())
    {
        if (v.inDegree() == 0)
        {
            ids.insert(v.object().getID());
        }
    }
}

}
