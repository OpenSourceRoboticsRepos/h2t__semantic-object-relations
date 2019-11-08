#pragma once


// STD/STL
#include <bitset>
#include <vector>


namespace semrel
{

    class SpatialRelations
    {
    public:

        /// Default constructor where no relation is active.
        SpatialRelations();

        /// Constructs a relations object from a serialised relations integer.
        SpatialRelations(int serialised);


        /// Serialises the relations object into an integer.
        int toInt() const;

        /// Serialise the relations object into an integer.
        operator int() const;
        /// Assign the deserialised relations of the right hand side.
        SpatialRelations& operator=(int);

        /// Get the names of the active relations.
        std::vector<std::string> getStringList() const;


        /**
         * @brief Filter the relations by the given mask.
         * @param filterMask Mask to be applied as filter.
         * @return New instance of relations, filtered by `filterMask`.
         */
        SpatialRelations filter(const SpatialRelations& filterMask) const;


        void contact(bool);
        bool contact() const;
        void static_above(bool);
        bool static_above() const;
        void static_below(bool);
        bool static_below() const;
        void static_left_of(bool);
        bool static_left_of() const;
        void static_right_of(bool);
        bool static_right_of() const;
        void static_behind_of(bool);
        bool static_behind_of() const;
        void static_in_front_of(bool);
        bool static_in_front_of() const;
        void static_inside(bool);
        bool static_inside() const;
        void static_surround(bool);
        bool static_surround() const;
        void dynamic_moving_together(bool);
        bool dynamic_moving_together() const;
        void dynamic_halting_together(bool);
        bool dynamic_halting_together() const;
        void dynamic_fixed_moving_together(bool);
        bool dynamic_fixed_moving_together() const;
        void dynamic_getting_close(bool);
        bool dynamic_getting_close() const;
        void dynamic_moving_apart(bool);
        bool dynamic_moving_apart() const;
        void dynamic_stable(bool);
        bool dynamic_stable() const;


    private:
        // STATIC DEFINITIONS

        // Constants for relations.
        static const unsigned int contact_bit = 0;
        static const unsigned int static_above_bit = 1;
        static const unsigned int static_below_bit = 2;
        static const unsigned int static_left_of_bit = 3;
        static const unsigned int static_right_of_bit = 4;
        static const unsigned int static_behind_of_bit = 5;
        static const unsigned int static_in_front_of_bit = 6;
        // removed because already implicitly encoded:  around = above or below or right or left or behind ...
        // static const unsigned int static_around_bit = 7;
        static const unsigned int static_inside_bit = 8;
        static const unsigned int static_surround_bit = 9;
        static const unsigned int dynamic_moving_together_bit = 10;
        static const unsigned int dynamic_halting_together_bit = 11;
        static const unsigned int dynamic_fixed_moving_together_bit = 12;
        static const unsigned int dynamic_getting_close_bit = 13;
        static const unsigned int dynamic_moving_apart_bit = 14;
        static const unsigned int dynamic_stable_bit = 15;

        static const unsigned int num_relations = 16;

        /// Typedef for a bitset large enough to hold all relations.
        using relations_bitset = std::bitset<num_relations>;

        static const std::vector<std::string> relation_names;
        static std::vector<std::string> makeRelationNames();


    private:

        /// @brief Implementation-relevant constructor to construct a relations object from a bitset.
        SpatialRelations(const relations_bitset&);


        /**
         * @brief Active relations represented by a bitset, where HI means
         * that the given relation is active, and LO that a given relation is
         * not active.
         */
        relations_bitset _bitset;

    };

}
