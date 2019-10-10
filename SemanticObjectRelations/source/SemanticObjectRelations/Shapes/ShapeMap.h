#pragma once

#include <map>
#include <memory>
#include <vector>

#include "Shape.h"


namespace semrel
{
    // Forward declaration.
    class ShapeList;


    /// A map from shape ID to a shape pointer (of type `ShapePtrT`).
    template <class ShapePtrT>
    using ShapeMapT = std::map<ShapeID, ShapePtrT>;


    /**
     * @brief An owning map from shape ID to (unique) shape pointers.
     *
     * For any key `id` in a `shapeMap`, `shapeMap[id]->getID()` must equal `id`.
     */
    using ShapePtrMap = ShapeMapT<std::unique_ptr<Shape>>;

    /**
     * @brief A non-owning map from shape ID to (raw) shape pointers.
     */
    using ShapeMap = ShapeMapT<Shape*>;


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
    template <class ShapePtrT>
    std::ostream& operator <<(std::ostream& os, const ShapeMapT<ShapePtrT>& shapeMap)
    {
        os << "ShapeMap {";
        for (const auto& [id, shape] : shapeMap)
        {
            os << id << ": " << shape->tag() << ", ";
        }
        os << "}";
        return os;
    }


    // TEMPLATE HELPERS

    /**
     * @brief Get the raw pointer from `ptr`.
     *
     * This template helps to write functions taking any king of `ShapeMapT`.
     * Use `get_ptr()` on the shape map's value to retrieve a raw pointer
     * independent of the underlying pointer type.
     */
    template <class ShapePtrT>
    Shape* get_ptr(ShapePtrT& ptr)
    {
        // By default, return `ptr` itself, which works for raw pointers.
        return ptr;
    }
    /// Get the raw pointer of `ptr` (const).
    template <class ShapePtrT>
    const Shape* get_ptr(const ShapePtrT& ptr)
    {
        return ptr;
    }

    /// Return `ptr.get()`.
    template <> Shape* get_ptr<std::unique_ptr<Shape>>(std::unique_ptr<Shape>& ptr);
    template <> const Shape* get_ptr<std::unique_ptr<Shape>>(const std::unique_ptr<Shape>& ptr);

}


