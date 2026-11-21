/** @file Lessons.h
 *  @brief The lessons of the courses, their difficulty ladders and stage tests, and the making of tasks.
 *
 *  PLAN 4 (Augen course, stages 0 to 5 here) and 4a (K1). Each lesson has a ladder of rungs; one rung differs from
 *  the next in one knob only (length, how often it asks, aids, tempo). Its test is played at one rung.
 *
 *  @author DokoCount
 */
#pragma once

#include "trainer_core/Task.h"

#include <string>
#include <vector>

namespace trainer
{

/** One step of a lesson's ladder. */
struct RungT
{
    int  m_length     = 1;     ///< cards or tricks per task; -1 for all tricks of a game
    int  m_queryEvery = 0;     ///< ask after every so many tricks; 0: only at the end
    int  m_aids       = 0;     ///< how much help is visible (0 none; meaning per lesson)
    int  m_tempo      = 0;     ///< 0 slow, 1 medium, 2 fast (cards played out)
    bool m_estimate   = false; ///< estimate in ranges instead of exact points
};

/** The stage test that finishes a lesson. */
struct MasteryT
{
    int    m_rung       = 0;   ///< the rung it is played at (and from which it may start)
    int    m_tasks      = 10;  ///< tasks in the test
    int    m_correct    = 8;   ///< tasks that must be right
    double m_maxSeconds = 0.0; ///< the most time per task on average (0: no limit)
};

/** One lesson. */
struct LessonT
{
    std::string              m_id;       ///< "A0" to "A5", "K1"
    TaskTypeE                m_type;     ///< its main kind of task
    std::vector<RungT>       m_rungs;    ///< the ladder, easiest first
    MasteryT                 m_mastery;  ///< its test
    std::vector<std::string> m_requires; ///< lessons that must be mastered first
};

/** @brief All lessons in the order of the course map.
 *  @return them
 */
const std::vector<LessonT> &lessons();

/** @brief A lesson by its id.
 *  @param[in] id "A1" ...
 *  @return the lesson, or nullptr
 */
const LessonT *findLesson( const std::string &id );

/** @brief Makes a task.
 *  @param[in] lesson the lesson
 *  @param[in] rung the difficulty, an index into its ladder
 *  @param[in] test part of the stage test
 *  @param[in] rules the deck
 *  @param[in] seed the same seed makes the same task
 *  @return the task
 */
TaskT makeTask( const LessonT &lesson, int rung, bool test, const doko::RulesT &rules, std::uint64_t seed );

/** The four ranges of the estimate questions (stage 2). */
constexpr int EstimateBounds[ 3 ] = { 15, 23, 30 }; ///< under 15, 15 to 22, 23 to 29, 30 and more

/** @brief The range of a trick's points.
 *  @param[in] points the points
 *  @return 0 to 3
 */
int estimateRange( int points );

/** @brief How many lessons the placement test lets the player skip (PLAN 4, stage 0: at most up to stage 4).
 *  @param[in] task the placement task
 *  @param[in] answers the answers, one per question
 *  @param[in] seconds the time per question
 *  @return 0 to 3: A1 to A(n) count as mastered
 */
int placementResult( const TaskT &task, const std::vector<int> &answers, const std::vector<double> &seconds );

} // namespace trainer
