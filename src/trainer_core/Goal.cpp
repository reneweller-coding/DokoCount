/** @file Goal.cpp
 *  @brief The day's goal on „Lernen“: what is due today, ticked when done.
 *  @author DokoCount
 */
#include "trainer_core/Goal.h"

#include <algorithm>

namespace trainer
{

bool DayGoalT::done() const
{
    return std::all_of( m_items.begin(), m_items.end(), []( const GoalItemT &item ) { return item.m_done; } );
}

DayGoalT dayGoal( const Course &course, const ProgressT &progress, int today, const std::string &lastLesson )
{
    DayGoalT     goal;
    const TodayT done = progress.m_today.m_day == today ? progress.m_today : TodayT();

    // The repetition: what is due and what was done today (a task done is due again on a later day only).
    const int repeat = std::min( RepeatMost, done.m_repeats + dueTasks( course, progress, today ) );
    if ( repeat > 0 )
        goal.m_items.push_back( { GoalE::REPEAT, repeat, done.m_repeats >= repeat } );

    // The placement, or a stage in the lesson the recommendation leads to.
    const NextT lesson = nextLesson( course, progress, lastLesson );
    if ( lesson.m_kind == NextE::PLACEMENT || done.m_placed > 0 )
        goal.m_items.push_back( { GoalE::PLACEMENT, 1, done.m_placed > 0 } );
    else if ( lesson.m_kind != NextE::FREE || done.m_steps > 0 )
        goal.m_items.push_back( { GoalE::STAGE, 1, done.m_steps > 0 } );

    // The game of the day, once counting a whole game is within reach (as for the Zählprobe).
    int augen = 0;
    for ( const LessonT &l : lessons() )
        augen += l.m_course == 'A' && l.m_id != "A0" && course.mastered( l.m_id ) ? 1 : 0;
    const bool daily = progress.m_dailyDone == today;
    if ( daily || lesson.m_kind == NextE::FREE || augen >= ProbeAfter )
        goal.m_items.push_back( { GoalE::DAILY, 1, daily } );

    // „Meine Fehler“: one session of the positions not asked today, with those asked today.
    int open = 0;
    for ( const MistakeT &m : progress.m_mistakes )
        open += m.m_rightDay != today && m.m_askedDay != today ? 1 : 0;
    const int mine = std::min( MistakeSession, done.m_mistakes + open );
    if ( mine > 0 )
        goal.m_items.push_back( { GoalE::MISTAKES, mine, done.m_mistakes >= mine } );
    return goal;
}

void noteToday( ProgressT &progress, GoalE kind, int today )
{
    TodayT &t = progress.m_today;
    if ( t.m_day != today )
    {
        t       = TodayT();
        t.m_day = today;
    }
    switch ( kind )
    {
    case GoalE::REPEAT: ++t.m_repeats; break;
    case GoalE::PLACEMENT: ++t.m_placed; break;
    case GoalE::STAGE: ++t.m_steps; break;
    case GoalE::MISTAKES: ++t.m_mistakes; break;
    default: break;
    }
}

bool stageReached( const FeedbackT &feedback, bool firstTask )
{
    return firstTask || feedback.m_harder || feedback.m_testStarted || feedback.m_passed;
}

} // namespace trainer
