#include "SpatialRelations.h"


using namespace semrel;


std::vector<std::string> SpatialRelations::makeRelationNames()
{
    std::vector<std::string> names(SpatialRelations::num_relations);
    names[SpatialRelations::contact_bit] = "contact";
    names[SpatialRelations::static_above_bit] = "above";
    names[SpatialRelations::static_below_bit] = "below";
    names[SpatialRelations::static_left_of_bit] = "left of";
    names[SpatialRelations::static_right_of_bit] = "right of";
    names[SpatialRelations::static_behind_of_bit] = "behind of";
    names[SpatialRelations::static_in_front_of_bit] = "in front of";
    names[SpatialRelations::static_surround_bit] = "surround";
    names[SpatialRelations::dynamic_moving_together_bit] = "moving together";
    names[SpatialRelations::dynamic_halting_together_bit] = "halting together";
    names[SpatialRelations::dynamic_fixed_moving_together_bit] = "fixed moving together";
    names[SpatialRelations::dynamic_getting_close_bit] = "getting close";
    names[SpatialRelations::dynamic_moving_apart_bit] = "moving apart";
    names[SpatialRelations::dynamic_stable_bit] = "stable";
    return names;
}

const std::vector<std::string> SpatialRelations::relation_names = makeRelationNames();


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

SpatialRelations::operator int() const
{
    return toInt();
}


SpatialRelations&
SpatialRelations::operator=(int serialised_relations)
{
    _bitset = relations_bitset{static_cast<unsigned long long>(serialised_relations)};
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

    if (contact())
        v.push_back(relation_names[contact_bit]);
    if (static_above())
        v.push_back(relation_names[static_above_bit]);
    if (static_below())
        v.push_back(relation_names[static_below_bit]);
    if (static_left_of())
        v.push_back(relation_names[static_left_of_bit]);
    if (static_right_of())
        v.push_back(relation_names[static_right_of_bit]);
    if (static_behind_of())
        v.push_back(relation_names[static_behind_of_bit]);
    if (static_in_front_of())
        v.push_back(relation_names[static_in_front_of_bit]);
    if (static_surround())
        v.push_back(relation_names[static_surround_bit]);
    if (dynamic_moving_together())
        v.push_back(relation_names[dynamic_moving_together_bit]);
    if (dynamic_halting_together())
        v.push_back(relation_names[dynamic_halting_together_bit]);
    if (dynamic_fixed_moving_together())
        v.push_back(relation_names[dynamic_fixed_moving_together_bit]);
    if (dynamic_getting_close())
        v.push_back(relation_names[dynamic_getting_close_bit]);
    if (dynamic_moving_apart())
        v.push_back(relation_names[dynamic_moving_apart_bit]);
    if (dynamic_stable())
        v.push_back(relation_names[dynamic_stable_bit]);

    return v;
}



void
SpatialRelations::contact(bool set_reset)
{
    _bitset.set(contact_bit, set_reset);
}


bool
SpatialRelations::contact() const
{
    return _bitset.test(contact_bit);
}


void
SpatialRelations::static_above(bool set_reset)
{
    _bitset.set(static_above_bit, set_reset);
}


bool
SpatialRelations::static_above() const
{
    return _bitset.test(static_above_bit);
}


void
SpatialRelations::static_below(bool set_reset)
{
    _bitset.set(static_below_bit, set_reset);
}


bool
SpatialRelations::static_below() const
{
    return _bitset.test(static_below_bit);
}


void
SpatialRelations::static_left_of(bool set_reset)
{
    _bitset.set(static_left_of_bit, set_reset);
}


bool
SpatialRelations::static_left_of() const
{
    return _bitset.test(static_left_of_bit);
}


void
SpatialRelations::static_right_of(bool set_reset)
{
    _bitset.set(static_right_of_bit, set_reset);
}


bool
SpatialRelations::static_right_of() const
{
    return _bitset.test(static_right_of_bit);
}


void
SpatialRelations::static_behind_of(bool set_reset)
{
    _bitset.set(static_behind_of_bit, set_reset);
}


bool
SpatialRelations::static_behind_of() const
{
    return _bitset.test(static_behind_of_bit);
}


void
SpatialRelations::static_in_front_of(bool set_reset)
{
    _bitset.set(static_in_front_of_bit, set_reset);
}


bool
SpatialRelations::static_in_front_of() const
{
    return _bitset.test(static_in_front_of_bit);
}


void
SpatialRelations::static_inside(bool set_reset)
{
    _bitset.set(static_inside_bit, set_reset);
}


bool
SpatialRelations::static_inside() const
{
    return _bitset.test(static_inside_bit);
}


void
SpatialRelations::static_surround(bool set_reset)
{
    _bitset.set(static_surround_bit, set_reset);
}


bool
SpatialRelations::static_surround() const
{
    return _bitset.test(static_surround_bit);
}


void
SpatialRelations::dynamic_moving_together(bool set_reset)
{
    _bitset.set(dynamic_moving_together_bit, set_reset);
}


bool
SpatialRelations::dynamic_moving_together() const
{
    return _bitset.test(dynamic_moving_together_bit);
}


void
SpatialRelations::dynamic_halting_together(bool set_reset)
{
    _bitset.set(dynamic_halting_together_bit, set_reset);
}


bool
SpatialRelations::dynamic_halting_together() const
{
    return _bitset.test(dynamic_halting_together_bit);
}


void
SpatialRelations::dynamic_fixed_moving_together(bool set_reset)
{
    _bitset.set(dynamic_fixed_moving_together_bit, set_reset);
}


bool
SpatialRelations::dynamic_fixed_moving_together() const
{
    return _bitset.test(dynamic_fixed_moving_together_bit);
}


void
SpatialRelations::dynamic_getting_close(bool set_reset)
{
    _bitset.set(dynamic_getting_close_bit, set_reset);
}


bool
SpatialRelations::dynamic_getting_close() const
{
    return _bitset.test(dynamic_getting_close_bit);
}


void
SpatialRelations::dynamic_moving_apart(bool set_reset)
{
    _bitset.set(dynamic_moving_apart_bit, set_reset);
}


bool
SpatialRelations::dynamic_moving_apart() const
{
    return _bitset.test(dynamic_moving_apart_bit);
}


void
SpatialRelations::dynamic_stable(bool set_reset)
{
    _bitset.set(dynamic_stable_bit, set_reset);
}


bool
SpatialRelations::dynamic_stable() const
{
    return _bitset.test(dynamic_stable_bit);
}

