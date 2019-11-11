#include "serialization.h"

#include <SemanticObjectRelations/Shapes/json.h>
#include <SemanticObjectRelations/RelationGraph/json.h>


using namespace semrel;


static void to_json_explicit(nlohmann::json& j, const SpatialRelations& rels)
{
    using Type = SpatialRelations::Type;
    j["contact"] = rels.get(Type::contact);

    j["static_above"] = rels.get(Type::static_above);
    j["static_below"] = rels.get(Type::static_below);
    j["static_inside"] = rels.get(Type::static_inside);
    j["static_left_of"] = rels.get(Type::static_left_of);
    j["static_right_of"] = rels.get(Type::static_right_of);
    j["static_surround"] = rels.get(Type::static_surround);
    j["static_behind_of"] = rels.get(Type::static_behind_of);
    j["static_in_front_of"] = rels.get(Type::static_in_front_of);

    j["dynamic_stable"] = rels.get(Type::dynamic_stable);
    j["dynamic_moving_apart"] = rels.get(Type::dynamic_moving_apart);
    j["dynamic_getting_close"] = rels.get(Type::dynamic_getting_close);
    j["dynamic_moving_together"] = rels.get(Type::dynamic_moving_together);
    j["dynamic_halting_together"] = rels.get(Type::dynamic_halting_together);
    j["dynamic_fixed_moving_together"] = rels.get(Type::dynamic_fixed_moving_together);
}

static void from_json_explicit(const nlohmann::json& j, SpatialRelations& rels)
{
    using Type = SpatialRelations::Type;
    rels.set(Type::contact, j.at("contact").get<bool>());

    rels.set(Type::static_above, j.at("static_above").get<bool>());
    rels.set(Type::static_below, j.at("static_below").get<bool>());
    rels.set(Type::static_inside, j.at("static_inside").get<bool>());
    rels.set(Type::static_left_of, j.at("static_left_of").get<bool>());
    rels.set(Type::static_right_of, j.at("static_right_of").get<bool>());
    rels.set(Type::static_surround, j.at("static_surround").get<bool>());
    rels.set(Type::static_behind_of, j.at("static_behind_of").get<bool>());
    rels.set(Type::static_in_front_of, j.at("static_in_front_of").get<bool>());

    rels.set(Type::dynamic_stable, j.at("dynamic_stable").get<bool>());
    rels.set(Type::dynamic_moving_apart, j.at("dynamic_moving_apart").get<bool>());
    rels.set(Type::dynamic_getting_close, j.at("dynamic_getting_close").get<bool>());
    rels.set(Type::dynamic_moving_together, j.at("dynamic_moving_together").get<bool>());
    rels.set(Type::dynamic_halting_together, j.at("dynamic_halting_together").get<bool>());
    rels.set(Type::dynamic_fixed_moving_together, j.at("dynamic_fixed_moving_together").get<bool>());
}

void semrel::to_json(nlohmann::json& j, const SpatialRelations& rels)
{
    (void) to_json_explicit;  // Unused alternative.
    for (auto t : SpatialRelations::relationTypes)
    {
        j[SpatialRelations::relationNames.at(t)] = rels.get(t);
    }
}

void semrel::from_json(const nlohmann::json& j, SpatialRelations& rels)
{
    (void) from_json_explicit;  // Unused alternative.
    for (auto t : SpatialRelations::relationTypes)
    {
        rels.set(t, j.at(SpatialRelations::relationNames.at(t)).get<bool>());
    }
}

void semrel::to_json(nlohmann::json& j, const SpatialVertex& v)
{
    semrel::json::to_json_base(j, v);
    j["currentAABB"] = v.currentAABB;
    j["pastAABB"] = v.pastAABB;
}

void semrel::from_json(const nlohmann::json& j, SpatialVertex& v)
{
    semrel::json::from_json_base(j, v);
    v.currentAABB = j.at("currentAABB").get<AxisAlignedBoundingBox>();
    v.pastAABB = j.at("pastAABB").get<AxisAlignedBoundingBox>();
}


void semrel::to_json(nlohmann::json& j, const SpatialEdge& e)
{
    j["relations"] = e.relations;
}

void semrel::from_json(const nlohmann::json& j, SpatialEdge& e)
{
    e.relations = j.at("relations").get<SpatialRelations>();
}


