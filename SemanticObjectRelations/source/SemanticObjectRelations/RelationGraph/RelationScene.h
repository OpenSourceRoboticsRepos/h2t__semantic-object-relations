#pragma once

#include <SemanticObjectRelations/Shapes/Shapes.h>

#include "RelationGraph.h"


namespace semrel
{

    /**
     * @brief A `RelationGraph` bundled with objects it is pointing to.
     */
    template <class RelationGraphT>
    class RelationScene
    {
    public:

        /// Construct a RelationScene with no objects and empty graph.
        RelationScene() {}

        /**
         * @brief Construct a RelationScene with the given objects.
         * @param objects The objects. Moved into `*this`.
         */
        RelationScene(ShapeList&& objects) :
            _objects(std::move(objects)), _graph() {}

        /**
         * @brief Construct a RelationScene with the given objects.
         * @param objects The objects. Moved into `*this`.
         * @param graph The graph.
         */
        RelationScene(ShapeList&& objects, const RelationGraphT& graph) :
            _objects(std::move(objects)), _graph(graph) {}


        /// Access the objects.
        ShapeList& objects() { return _objects; }
        const ShapeList& objects() const { return _objects; }

        /// Access the graph.
        RelationGraphT& graph() { return _graph; }
        const RelationGraphT& graph() const { return _graph; }


    public:

        static ShapeList makeDummyObjects(const std::vector<ShapeID>& ids);


    private:

        /// The objects.
        ShapeList _objects;

        /// The graph.
        RelationGraphT _graph;

    };

}



