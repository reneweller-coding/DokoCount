/** @file Lessons.h
 *  @brief The lessons of the five courses and the memory techniques, their difficulty ladders and stage tests,
 *         and the making of tasks.
 *
 *  PLAN 4 (Augen, A0 to A10), 4a (Karten, K1 to K9), 4b (Partner P1 to P9, Blatt B1 to B8), 10 and 13
 *  (Spielführung S1 to S3), 4c (techniques T1 to T8) and docs/PLAN_1.4.md section 7 (Doppelkopf von null, E1 to E5).
 *  Each lesson has a ladder of rungs; one rung differs from the next in one knob only. Its test is played at one
 *  rung.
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
    int  m_tempo      = 0;     ///< 0 by tap, 1 slow, 2 medium, 3 fast (tricks run by themselves)
    bool m_estimate   = false; ///< estimate in ranges; for some lessons: the wider variant
    int  m_variant    = 0;     ///< which kinds of question the lesson's maker uses
    int  m_tolerance  = 0;     ///< how far off a number may be (B8: the margin asked for, tenths of a game point)
    int  m_talk       = 0;     ///< A11: the talk at the table: 0 none, 1 harmless, 2 with numbers, 3 with questions too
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
    std::string              m_id;                 ///< "E1" to "E5", "A0" to "A11", "K1" to "K8", "P1" ..., "T1" ...
    TaskTypeE                m_type;               ///< its main kind of task
    std::vector<RungT>       m_rungs;              ///< the ladder, easiest first
    MasteryT                 m_mastery;            ///< its test
    std::vector<std::string> m_requires;           ///< lessons that must be mastered first
    char                     m_course     = 'A';   ///< 'E' Einstieg, 'A' Augen, 'K' Karten, 'P' Partner, 'B' Blatt,
                                                   ///< 'S' Spielführung, 'T' techniques
    int                      m_session    = 12;    ///< tasks in one session
    bool                     m_directTest = false; ///< every task is part of the test (the tournament evening)
    std::string              m_widget;             ///< techniques: the widget the tasks show
    std::string              m_base;               ///< techniques: the lesson whose tasks they use
    int                      m_window     = 0;     ///< the results the difficulty looks at (0: WindowSize; E5: 1 game)
    std::string              m_switch     = {};    ///< shown only when this choice of the progress is "1" (P9: "follow")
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

constexpr double PlacementSeconds = 2.0; ///< the placement's card values: at most this long each on average

/** @brief The placement's average time per card value.
 *  @param[in] task the placement task
 *  @param[in] seconds the time per question
 *  @return seconds per card, reading the question included
 */
double placementCardTime( const TaskT &task, const std::vector<double> &seconds );

/** @brief The probe (PLAN 6, Zählprobe): three games watched, three played, the points of the other party each.
 *  @param[in] rules the deck
 *  @param[in] seed the seed
 *  @return six tasks
 */
std::vector<TaskT> makeProbe( const doko::RulesT &rules, std::uint64_t seed );

/** @brief The game of the day (PLAN 5): the same game for everyone on a day, both parties to count.
 *  @param[in] rules the deck
 *  @param[in] day the day number
 *  @return the task
 */
TaskT makeDailyGame( const doko::RulesT &rules, int day );

} // namespace trainer
