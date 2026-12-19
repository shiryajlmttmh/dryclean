#pragma once

#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "domain/machine.h"
#include "domain/material.h"
#include "algorithms/planning_types.h"
#include "services/rules.h"
#include "domain/types.h"

constexpr double kLateWeight = 10.0;

class BatchPlanner {
public:
    BatchPlanner() = default;

    void add_rule(std::unique_ptr<CompatibilityRule> rule);

    Plan build_plan(std::vector<PlanItem> items, const std::vector<Machine>& machines,
                    const std::vector<Material>& materials, TimePoint now, Revision source_revision) const;

    ConflictGraph build_conflict_graph(const std::vector<PlanItem>& items) const;
    Hours compute_slack(const PlanItem& item, TimePoint now) const;
    double compute_priority(const PlanItem& item, TimePoint now) const;
    void prioritize(std::vector<PlanItem>& items, const ConflictGraph& graph, TimePoint now) const;
    static double fill_ratio(double weight, double capacity);

private:
    struct Context {
        const std::vector<PlanItem>& items;
        const ConflictGraph& graph;
        const std::vector<Machine>& machines;
        const std::vector<Material>& materials;
        TimePoint now;
    };

    Plan plan_batches(const Context& context) const;
    std::optional<std::string> place_item(Plan& plan, const PlanItem& item, const Context& context,
                                          const std::map<Id, double>& stock_left) const;
    std::optional<std::size_t> find_best_batch(const Plan& plan, const PlanItem& item, const Context& context,
                                               const std::map<Id, double>& stock_left) const;
    std::optional<std::string> open_batch(Plan& plan, const PlanItem& item, const Context& context,
                                          const std::map<Id, double>& stock_left) const;
    std::optional<std::string> can_add(const PlannedBatch& batch, const PlanItem& item, const ConflictGraph& graph,
                                       const Machine& machine, const std::map<Id, double>& stock_left,
                                       const std::vector<Material>& materials) const;
    std::optional<Id> pick_machine(ServiceType service, double weight, const std::vector<Machine>& machines,
                                   const std::map<Id, TimePoint>& available) const;
    void reschedule(Plan& plan, const std::vector<PlanItem>& items, const std::vector<Machine>& machines,
                    TimePoint now) const;
    static bool mergeable(const PlannedBatch& first, const PlannedBatch& second, const ConflictGraph& graph,
                          const Machine& machine);
    void merge_batches(Plan& plan, const ConflictGraph& graph, const std::vector<PlanItem>& items,
                       const std::vector<Machine>& machines, TimePoint now) const;
    void evaluate(Plan& plan, const std::vector<PlanItem>& items, const std::vector<Machine>& machines) const;

    std::vector<std::unique_ptr<CompatibilityRule>> rules_;
};
