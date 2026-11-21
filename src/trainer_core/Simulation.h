/** @file Simulation.h
 *  @brief Runs a simulated learner through the course, day by day, and measures what the plan asks of the trainer:
 *         success near the target band, nobody stuck in a lesson, mistakes sorted right.
 *  @author DokoCount
 */
#pragma once

#include "trainer_core/Course.h"
#include "trainer_core/Learner.h"

#include <map>
#include <string>
#include <vector>

namespace trainer
{

/** @brief The lessons in the order a simulated learner takes them: the first open and unmastered one.
 *  @return the ids (all lessons but the placement)
 */
const std::vector<std::string> &courseOrder();

/** What one simulated learner did. */
struct SimReportT
{
    std::map<std::string, int>    m_masteredDay; ///< the day each lesson was mastered (-1: never)
    std::map<std::string, int>    m_tasks;       ///< practice tasks per lesson (tests not counted)
    std::map<std::string, int>    m_right;       ///< of them right
    std::map<std::string, int>    m_tests;       ///< stage tests started per lesson
    int                           m_madeErrors   = 0; ///< mistakes the learner made in counting questions
    int                           m_sortedRight  = 0; ///< of them sorted as the kind they were
    std::map<std::string, std::array<int, 2>> m_byKind; ///< per kind made: made, sorted right
    int                           m_days         = 0; ///< days practised
};

/** @brief Runs one learner through the course.
 *  @param[in] profile the learner
 *  @param[in] seed random numbers for the learner and the tasks
 *  @param[in] rules the deck
 *  @param[in] maxDays the most days to practise
 *  @param[in] tasksPerDay tasks per day
 *  @param[in] only the lessons to take, in this order (empty: courseOrder())
 *  @return what happened
 */
SimReportT simulateCourse( const LearnerProfileT &profile, std::uint64_t seed, const doko::RulesT &rules, int maxDays,
                           int tasksPerDay, const std::vector<std::string> &only = {} );

} // namespace trainer
