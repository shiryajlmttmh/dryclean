#include "services/rules.h"

std::optional<std::string> FabricRule::check(const PlanItem& first, const PlanItem& second) const {
    const bool first_leather = first.fabric_group == FabricGroup::LeatherFur;
    const bool second_leather = second.fabric_group == FabricGroup::LeatherFur;
    if (first_leather && second_leather) {
        if (first.material_group != second.material_group) {
            return std::string("разные виды кожи и меха обрабатываются отдельными партиями");
        }
        return std::nullopt;
    }
    if (first_leather || second_leather) {
        return std::string("кожа и мех обрабатываются отдельно от обычных тканей");
    }
    if (first.fabric_group != second.fabric_group) {
        return std::string("плотные и деликатные ткани нельзя обрабатывать вместе");
    }
    return std::nullopt;
}

std::string FabricRule::name() const { return "Группа ткани"; }

std::optional<std::string> ColorRule::check(const PlanItem& first, const PlanItem& second) const {
    if (first.color_group != second.color_group) {
        return std::string("светлые и тёмные изделия нельзя обрабатывать вместе");
    }
    return std::nullopt;
}

std::string ColorRule::name() const { return "Группа цвета"; }

std::optional<std::string> ModeRule::check(const PlanItem& first, const PlanItem& second) const {
    if (first.service_type != second.service_type) {
        return std::string("разные виды услуг обрабатываются в разных режимах");
    }
    return std::nullopt;
}

std::string ModeRule::name() const { return "Режим обработки"; }
