/** @file Recommend.h
 *  @brief What the home screen recommends (docs/PLAN_1.4.md section 3, „Weiter lernen“) and what else has something
 *         to do today: the small cards of the area „Lernen“ and the courses' tiles. Pure functions of the progress,
 *         without raylib, so the tests can check them.
 *
 *  The recommendation is one thing, in this order:
 *  1. the course Einstieg („Doppelkopf von null“, E1 to E5) until it is through, for a beginner: who said in the
 *     intro that he does not know the game yet, or who began with the course and nothing else (beginnerPath());
 *  2. the placement (Einstufung), when it has not been taken and no lesson outside the Einstieg has been started
 *     either, and the player is no beginner (a beginner goes on with the Kartenwerte);
 *  3. the repetition, when items are due;
 *  4. the lesson the player has started and not mastered, the one played last first (lessons of the Einstieg only
 *     when played last);
 *  5. the next unlocked lesson not started yet, in the order of the course map, without the Einstieg;
 *  6. with everything mastered: the game of the day while it is open today, else a free game.
 *
 *  Nothing needs the Einstieg: an experienced player never gets it recommended and may leave it untouched.
 *
 *  @author DokoCount
 */
#pragma once

#include "trainer_core/Course.h"

#include <string>

namespace trainer
{

/** What „Weiter lernen“ recommends. */
enum class NextE
{
    PLACEMENT,  ///< the placement test (A0)
    REPEAT,     ///< the repetition of due items
    LESSON,     ///< a lesson already started
    NEW_LESSON, ///< the next lesson not started yet
    DAILY,      ///< the game of the day (everything is mastered)
    FREE        ///< a free game (everything is mastered, the game of the day is done)
};

/** The recommendation. */
struct NextT
{
    NextE       m_kind = NextE::FREE; ///< what it is
    std::string m_lesson;             ///< the lesson (PLACEMENT, LESSON, NEW_LESSON), else empty
    int         m_count = 0;          ///< REPEAT: the tasks due (at most RepeatMost)
};

constexpr int RepeatMost = 10; ///< the most tasks of one repetition (trainer::reviewTasks)
constexpr int ProbeEvery = 14; ///< the Zählprobe is suggested again this many days after the last one (a start value)
constexpr int ProbeAfter = 3;  ///< and only once this many lessons of the Augen course are mastered (a start value)

/** @brief Whether the player is on the beginner's path: he said in the intro that he does not know Doppelkopf yet
 *         (the choice "beginner"), or he has played lessons of the Einstieg and nothing else, the placement neither.
 *  @param[in] course the course on the progress
 *  @param[in] progress the progress
 *  @return true then
 */
bool beginnerPath( const Course &course, const ProgressT &progress );

/** @brief The one recommendation of „Weiter lernen“.
 *  @param[in] course the course on the progress (unlocked, mastered, states, due items)
 *  @param[in] progress the progress
 *  @param[in] today today's day number
 *  @param[in] lastLesson the lesson played last (empty when not known)
 *  @return the recommendation
 */
NextT recommend( const Course &course, const ProgressT &progress, int today, const std::string &lastLesson );

/** @brief The lesson the recommendation leads to, the repetition left aside (its steps 1, 2, 4 and 5): the Einstieg
 *         for a beginner, the placement, the lesson started, the next one not started.
 *  @param[in] course the course on the progress
 *  @param[in] progress the progress
 *  @param[in] lastLesson the lesson played last (empty when not known)
 *  @return PLACEMENT, LESSON or NEW_LESSON with the lesson; FREE when every lesson is mastered
 */
NextT nextLesson( const Course &course, const ProgressT &progress, const std::string &lastLesson );

/** @brief The repetition items due that make a task (trainer::reviewTasks leaves out the value of a nine while the
 *         deck has none, e.g. after the nines were switched off).
 *  @param[in] course the course
 *  @param[in] progress the progress (the rules)
 *  @param[in] today today's day number
 *  @return their number (not capped)
 */
int dueTasks( const Course &course, const ProgressT &progress, int today );

/** What has something to do today, besides the recommendation (the small cards of „Lernen“). */
struct TodoT
{
    bool        m_daily    = false; ///< the game of the day is still open today
    bool        m_puzzle   = false; ///< the puzzle of the day is still open today
    int         m_repeat   = 0;     ///< repetition tasks due (at most RepeatMost)
    int         m_mistakes = 0;     ///< positions of „Meine Fehler“ due
    bool        m_probe    = false; ///< the Zählprobe is due (probeDue())
    std::string m_drill;            ///< the kind of mistake worth a training (drillKind()), empty for none
};

/** @brief Whether the Zählprobe is worth taking now: enough of the Augen course is mastered and the last probe is
 *         ProbeEvery days old or there was none.
 *  @param[in] course the course
 *  @param[in] progress the progress (the probes taken)
 *  @param[in] today today's day number
 *  @return true then
 */
bool probeDue( const Course &course, const ProgressT &progress, int today );

/** @brief What has something to do today.
 *  @param[in] course the course
 *  @param[in] progress the progress
 *  @param[in] today today's day number
 *  @return the counts and flags
 */
TodoT todo( const Course &course, const ProgressT &progress, int today );

/** How far a course has come (a tile of „Lernen“). */
struct CourseCountT
{
    int  m_lessons  = 0;     ///< the lessons of the course
    int  m_mastered = 0;     ///< of them mastered
    bool m_started  = false; ///< a lesson of it has been played or mastered
};

/** @brief How far a course has come.
 *  @param[in] course the course
 *  @param[in] letter the course: 'E', 'A', 'K', 'P', 'B', 'S' or 'T'
 *  @return the counts
 */
CourseCountT courseCount( const Course &course, char letter );

/** @brief Whether a lesson has been started and is not mastered yet (it can be continued).
 *  @param[in] course the course
 *  @param[in] id the lesson
 *  @return true then
 */
bool inProgress( const Course &course, const std::string &id );

} // namespace trainer
