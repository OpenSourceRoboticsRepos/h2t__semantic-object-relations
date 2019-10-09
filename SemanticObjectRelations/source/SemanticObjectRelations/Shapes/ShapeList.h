#pragma once

#include <vector>

#include "Shape.h"


namespace semrel
{


/**
 * @brief A list of Shapes.
 *
 * A container class for Shape instances extended with some utility functions
 * for searching by ShapeID and stream output. Technically, this is a
 * std::vector of std::unique_ptrs to Shape instances. It is designed to be
 * the single unique place where Shape instances are kept.
 *
 * As publicly inheriting from std::vector (and other STL containers)
 * is highly discouraged [1], this class privately inherits from std::vector
 * and forwards most of std::vector's interface.
 *
 * [1] https://stackoverflow.com/questions/4353203/thou-shalt-not-inherit-from-stdvector
 */
class ShapeList : private std::vector<std::unique_ptr<Shape>>
{
public:

    // Inherit constructor.
    using vector::vector;
    // Inherit operator=().
    using vector::operator=;


    // Forwarding of std::vector's interface.
    using vector::assign;
    using vector::at;
    using vector::back;
    using vector::begin;
    using vector::cbegin;
    using vector::cend;
    using vector::clear;
    using vector::crbegin;
    using vector::crend;
    using vector::emplace;
    using vector::emplace_back;
    using vector::empty;
    using vector::end;
    using vector::erase;
    using vector::front;
    using vector::insert;
    using vector::pop_back;
    using vector::push_back;
    using vector::rbegin;
    using vector::rend;
    using vector::reserve;
    using vector::resize;
    using vector::shrink_to_fit;
    using vector::size;
    using vector::operator[];


    /// Indicate whether the shape list contains a shape with the given ID.
    bool containsShapeID(ShapeID id) const;

    /// Search the list for a shape with the given ID and return a pointer to it.
    /// Returns nullptr if there is no shape with the given ID.
    Shape* findShapeByID(ShapeID id);
    const Shape* findShapeByID(ShapeID id) const;

    /// Write a human readable string representation of this ShapeList to os.
    friend std::ostream& operator <<(std::ostream& os, const ShapeList& shapeList);
};

}


