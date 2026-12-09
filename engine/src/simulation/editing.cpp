#include "editing.h"

namespace {

// Where each field's numbers live in the archetype.
std::vector<double*> slots(Archetype& a, const std::string& field) {
    HeldItem& h = a.hold;
    if (field == "scale") return {&a.scale};
    if (field == "walk_speed") return {&a.walk_speed};
    if (field == "run_speed") return {&a.run_speed};
    if (field == "hold.offset") return {&h.offset[0], &h.offset[1], &h.offset[2]};
    if (field == "hold.turn") return {&h.turn[0], &h.turn[1], &h.turn[2]};
    if (field == "hold.scale") return {&h.scale};
    if (field == "hold.support_at") return {&h.support_at[0], &h.support_at[1], &h.support_at[2]};
    if (field == "hold.support_turn") return {&h.support_turn[0], &h.support_turn[1], &h.support_turn[2]};
    return {};
}

}  // namespace

const std::vector<AdjustableField>& adjustable_fields() {
    static const std::vector<AdjustableField> list = {
        {"scale", 1},       {"walk_speed", 1},      {"run_speed", 1},       {"hold.offset", 3},
        {"hold.turn", 3},   {"hold.scale", 1},      {"hold.support_at", 3}, {"hold.support_turn", 3},
    };
    return list;
}

std::string adjust_archetype(Archetype& a, const std::string& field, const std::vector<double>& values) {
    const std::vector<double*> to = slots(a, field);
    if (to.empty()) {
        std::string names;
        for (const AdjustableField& f : adjustable_fields()) names += std::string(names.empty() ? "" : ", ") + f.name;
        return "campo '" + field + "' nao pode ser ajustado (pode: " + names + ")";
    }
    if (values.size() != to.size())
        return "'" + field + "' leva " + std::to_string(to.size()) + " numero(s), vieram " + std::to_string(values.size());
    for (size_t i = 0; i < to.size(); i++) *to[i] = values[i];
    if (field == "hold.support_at") a.hold.has_support_at = true;
    return "";
}

std::vector<double> archetype_numbers(const Archetype& a, const std::string& field) {
    std::vector<double> r;
    for (double* p : slots(const_cast<Archetype&>(a), field)) r.push_back(*p);
    return r;
}
