#pragma once

#include <SemanticObjectRelations/Shapes/Shape.h>

#include "SupportGraph.h"
#include "SupportPolygon.h"


namespace semrel
{

/// Exception class indicating that no floor could be found by
/// UncertaintyDetection::findFloor().
class NoFloorFound : public std::exception
{
public:
    NoFloorFound(const SupportGraph& supportGraph);
    ~NoFloorFound() throw() {}
    virtual const char* what() const throw() override;

private:
    std::string message;
};

/**
 * @brief The UncertaintyDetection class
 *
 * @param Gravity vector: (default: -Z)
 *      The vector of gravity (down).
 * @param Support area ratio min: (default: 0.7)
 *      Minimal support area ratio of an object to consider it safe.
 *      If an object's support area ratio is below this value, an edge
 *      will be added from all objects the unsafe object is supporting.
 * @param Floor ID / floor awareness: (default: false)
 *      Specify a single object which is safe without supporting objects,
 *      i.e. the "floor". This might be useful to avoid marking the lowest
 *      object as unsafe, which is usually fixed (e.g. a table, floor).
 *      Call setFloorID() to specify the floor object (before calling
 *      performUncertaintyDetection()). If setFloor() is not called,
 *      uncertainty detection will be performed floor-agnostic, i.e. not
 *      consider any object fixed. This is also achieved by calling
 *      setFloorAgnostic().
 *      @see UncertaintyDetection::findFloor()
 */
class UncertaintyDetection
{

public:

    /// Constructor.
    UncertaintyDetection(const Eigen::Vector3f& gravity = - Eigen::Vector3f::UnitZ(),
                         float supportAreaRatioMin = 0.7);



    /// Perform uncertainty detection, potentially adding edges to support graph.
    SupportGraph performUncertaintyDetection(const SupportGraph& supportGraph) const;


    // PARAMS

    /// Set the gravity vector.
    void setGravityVector(const Eigen::Vector3f& gravity);
    /// Set the support area ratio minimum for safe objects.
    void setSupportAreaRatioMin(float supportAreaRatioMin);

    
    // replace by option for "explicitly safe" objects
    
    /// Enable floor awareness and specify the floor ID.
    void setFloorID(ShapeID floorID);
    /// Disable floor awareness.
    void setFloorAgnostic();


    // HELPER

    /**
     * @brief Tries to determine the floor object (object which is safe
     * without supporting objects).
     *
     * The floor object is considered
     *  (1) the single object without in edges in the support graph (the "root"),
     *  (2) if there are more than one "roots", the biggest box of all "roots",
     *  (3) if there is no root, the biggest box.
     *
     * If no object is found to possibly be the floor, a NoFloorFound is
     * thrown. You might consider using your own method or prior knowledge
     * to determine the floor.
     *
     * @throws NoFloorFound if no potential floor object was found
     */
    static SupportGraph::VertexDescriptor findFloor(const SupportGraph& supportGraph);


private:

    /// Computes the support area ratio of
    void computeSupportAreaRatio(SupportGraph::Vertex vertex) const;

    bool floorAware = false;
    ShapeID floorID = ShapeID(-1);

    /// Unit vector pointing into the gravity direction.
    Eigen::Vector3f gravityDirection;

    /// Minimal support area ratio ratio of an object to consider it safe.
    float supportAreaRatioMin;

};

}
