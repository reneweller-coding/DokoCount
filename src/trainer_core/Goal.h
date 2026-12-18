/** @file Goal.h
 *  @brief The day's goal on „Lernen“ (docs/PLAN_1.4.md section 7, I2): a small list of what is due today, under
 *         „Weiter lernen“, each item ticked once it is done. Calm: no streak, nothing lost when it stays open.
 *
 *  The goal is made from the progress each time it is shown, from what is still due plus what was done today
 *  (ProgressT::m_today), so an item stays on the list and is ticked when done instead of vanishing:
 *  - Wiederholungen: the repetition tasks due and done today, at most RepeatMost; ticked when that many are done.
 *  - Einstufung: while the placement is what the recommendation leads to, or when it was taken today.
 *  - otherwise „1 neue Stufe“ while a lesson is left to learn (or one was reached today): ticked when a stage was
 *    reached today in any lesson (stageReached(): a rung up, the stage test begun, a lesson mastered, a lesson begun).
 *  - Tagesspiel: the game of the day, once the counting has its basics (ProbeAfter lessons of the Augen course
 *    mastered, as for the Zählprobe) or every lesson is mastered; ticked when it was played today.
 *  - Meine Fehler: the positions not asked today and those asked today, at most MistakeSession (one session);
 *    ticked when that many were asked today, right or not.
 *
 *  @author DokoCount
 */
#pragma once

#include "trainer_core/Recommend.h"

#include <string>
#include <vector>

namespace trainer
{

/** An item of the day's goal. */
enum class GoalE
{
    REPEAT,    ///< repetition tasks
    PLACEMENT, ///< the placement test
    STAGE,     ///< a stage in a lesson
    DAILY,     ///< the game of the day
    MISTAKES   ///< positions of „Meine Fehler“
};

/** One item of the day's goal. */
struct GoalItemT
{
    GoalE m_kind  = GoalE::STAGE; ///< what it is
    int   m_count = 1;            ///< how many (repetitions, positions), else 1
    bool  m_done  = false;        ///< done today
};

/** The day's goal. */
struct DayGoalT
{
    std::vector<GoalItemT> m_items; ///< the items, in the order REPEAT, PLACEMENT or STAGE, DAILY, MISTAKES

    /** @brief Whether every item is done.
     *  @return true then (and when there is none)
     */
    bool done() const;
};

/** @brief The day's goal, from what is due and what was done today.
 *  @param[in] course the course on the progress
 *  @param[in] progress the progress
 *  @param[in] today today's day number
 *  @param[in] lastLesson the lesson played last (empty when not known)
 *  @return the items
 */
DayGoalT dayGoal( const Course &course, const ProgressT &progress, int today, const std::string &lastLesson );

/** @brief Counts something done today towards the goal (the counts start from 0 on a new day). DAILY needs no count:
 *         ProgressT::m_dailyDone says it.
 *  @param[in,out] progress the progress
 *  @param[in] kind what was done: a repetition task, a stage, a position of „Meine Fehler“, the placement
 *  @param[in] today today's day number
 */
void noteToday( ProgressT &progress, GoalE kind, int today );

/** @brief Whether a lesson's task reached a stage: the rung went up, the stage test began, the lesson was mastered,
 *         or it was the first task of the lesson (its first stage).
 *  @param[in] feedback what the task did (Course::submit)
 *  @param[in] firstTask the lesson had no task done before it
 *  @return true then
 */
bool stageReached( const FeedbackT &feedback, bool firstTask );

} // namespace trainer
