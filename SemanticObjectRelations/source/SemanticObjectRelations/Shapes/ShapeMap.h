#pragma once

#include <map>
#include <memory>
#include <vector>

#include "Shape.h"


namespace semrel
{
    // Forward declaration.
    class ShapeList;


    /**
     * @brief A map from shape ID to shape (unique pointers).
     *
     * This data structure owns the shape objects it points to.
     *
     * For any key `id` in a `shapeMap`, `shapeMap[id]->getID()` must equal `id`.
     */
    using ShapePtrMap = std::map<ShapeID, std::unique_ptr<Shape>>;

    /**
     * @brief A map from shape ID to shape pointer.
     *
     * The objects pointed to are *not owned* by this data structure.
     */
    using ShapeMap = std::map<ShapeID, Shape*>;


    /**
     * @brief Move the shapes from `shapes` to a `ShapeMap` and clear the
     * container.
     *
     * The pointers in the returned map will be the same as the one contained
     * in `shapes`.
     * If an ID occurs in more than one shape in `shapes`, the returned map
     * will have less elements than `shapes`.
     *
     * If necessary, use `std::move(shapes)` to pass `shapes`.
     *
     * @param shapes The shapes to be moved.
     */
    ShapePtrMap moveToShapePtrMap(ShapeList&& shapes);

    /**
     * @brief Construct a `ShapeMap` from the given `ShapeList`.
     *
     * If an ID occurs in more than one shape in `shapes`, the returned map
     * will have less elements than `shapes`.
     */
    ShapeMap toShapeMap(const ShapeList& shapes);
    ShapeMap toShapeMap(const ShapePtrMap& shapes);


    // OPERATORS

    /// Print a description of `shapeMap`'s contents to `os`.
    std::ostream& operator <<(std::ostream& os, const ShapePtrMap& shapeMap);
    /// Print a description of `shapeMap`'s contents to `os`.
    std::ostream& operator <<(std::ostream& os, const ShapeMap& shapeMap);

}


