/** @file Extras.h
 *  @brief Sessions beside the lessons: the repetition of due items (the box system), the training of one kind of
 *         mistake, and the player's title.
 *  @author DokoCount
 */
#pragma once

#include "trainer_core/Course.h"

#include <string>
#include <vector>

namespace trainer
{

/** @brief The tasks of today's repetition: one per due item, at most a few.
 *  @param[in] course the course (its due items, the lessons' rungs)
 *  @param[in] progress the progress (the deck)
 *  @param[in] day today
 *  @param[in] seed the random numbers
 *  @param[in] most the most tasks
 *  @return the tasks; each carries its item in m_reviewKey
 */
std::vector<TaskT> reviewTasks( const Course &course, const ProgressT &progress, int day, std::uint64_t seed, int most = 10 );

/** @brief The kind of mistake worth a training now: the one that grew most since its last training (at least 3).
 *  @param[in] progress the progress (mistakes counted, the counts at the last trainings)
 *  @return the error key ("ace_as_ten" ...), or empty
 */
std::string drillKind( const ProgressT &progress );

/** @brief The tasks of a training of one kind of mistake.
 *  @param[in] kind the error key
 *  @param[in] rules the deck
 *  @param[in] seed the random numbers
 *  @return eight tasks aimed at it
 */
std::vector<TaskT> drillTasks( const std::string &kind, const doko::RulesT &rules, std::uint64_t seed );

/** @brief Notes that a training of a kind was done (its count now is the new start).
 *  @param[in,out] progress the progress
 *  @param[in] kind the error key
 */
void drillDone( ProgressT &progress, const std::string &kind );

/** @brief The player's title from the lessons mastered (PLAN 5, unlocks).
 *  @param[in] progress the progress
 *  @return a text key ("title.0" ...)
 */
std::string titleKey( const ProgressT &progress );

} // namespace trainer
