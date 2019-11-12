#include "SpatialRelations.h"

#include <ostream>

#include <boost/algorithm/string.hpp>


using namespace semrel;



std::vector<SpatialRelations::Type> SpatialRelations::makeRelationTypes()
{
    return {    Type::contact,

                Type::static_above,
                Type::static_below,
                Type::static_left_of,
                Type::static_right_of,
                Type::static_behind_of,
                Type::static_in_front_of,
                // Type::static_around,
                Type::static_inside,
                Type::static_surround,

                Type::dynamic_moving_together,
                Type::dynamic_halting_together,
                Type::dynamic_fixed_moving_together,
                Type::dynamic_getting_close,
                Type::dynamic_moving_apart,
                Type::dynamic_stable,
    };
}

std::map<SpatialRelations::Type, std::string> SpatialRelations::makeRelationNames()
{
    std::map<Type, std::string> names;

    names[SpatialRelations::Type::contact] = "contact";

    names[SpatialRelations::Type::static_above] = "(static) above";
    names[SpatialRelations::Type::static_below] = "(static) below";
    names[SpatialRelations::Type::static_left_of] = "(static) left of";
    names[SpatialRelations::Type::static_right_of] = "(static) right of";
    names[SpatialRelations::Type::static_behind_of] = "(static) behind of";
    names[SpatialRelations::Type::static_in_front_of] = "(static) in front of";
    names[SpatialRelations::Type::static_inside] = "(static) inside";
    names[SpatialRelations::Type::static_surround] = "(static) surround";

    names[SpatialRelations::Type::dynamic_moving_together] = "(dynamic) moving together";
    names[SpatialRelations::Type::dynamic_halting_together] = "(dynamic) halting together";
    names[SpatialRelations::Type::dynamic_fixed_moving_together] = "(dynamic) fixed moving together";
    names[SpatialRelations::Type::dynamic_getting_close] = "(dynamic) getting close";
    names[SpatialRelations::Type::dynamic_moving_apart] = "(dynamic) moving apart";
    names[SpatialRelations::Type::dynamic_stable] = "(dynamic) stable";
    return names;
}


const std::vector<SpatialRelations::Type> SpatialRelations::types = makeRelationTypes();
const std::map<SpatialRelations::Type, std::string> SpatialRelations::names = makeRelationNames();


SpatialRelations::SpatialRelations() :
    _bitset(0)
{
    // pass
}


SpatialRelations::SpatialRelations(int serialised_relations) :
    _bitset(static_cast<unsigned long long>(serialised_relations))
{
    // pass
}

bool SpatialRelations::get(SpatialRelations::Type type) const
{
    return _bitset.test(static_cast<std::size_t>(type));
}

void SpatialRelations::set(SpatialRelations::Type type, bool value)
{
    _bitset.set(static_cast<std::size_t>(type), value);
}


SpatialRelations::SpatialRelations(const relations_bitset& relations_bitset) :
    _bitset(relations_bitset)
{
    // pass
}


int SpatialRelations::toInt() const
{
    // This is safe as long as an int can hold the bitset (generally speaking, <= 32 bit)
    return static_cast<int>(_bitset.to_ulong());
}

void SpatialRelations::fromInt(int serialised)
{
    _bitset = relations_bitset{static_cast<unsigned long long>(serialised)};
}

SpatialRelations::operator int() const
{
    return toInt();
}


SpatialRelations&
SpatialRelations::operator=(int serialised_relations)
{
    fromInt(serialised_relations);
    return *this;
}


SpatialRelations
SpatialRelations::filter(const SpatialRelations& filterMask) const
{
    return _bitset bitand filterMask._bitset;
}


std::vector<std::string>
SpatialRelations::getStringList() const
{
    std::vector<std::string> v;
    for (Type t : types)
    {
        if (get(t))
        {
            v.push_back(names.at(t));
        }
    }
    return v;
}

std::ostream& semrel::operator<<(std::ostream& os, const SpatialRelations& rels)
{
    return os << boost::join(rels.getStringList(), " | ");
}
