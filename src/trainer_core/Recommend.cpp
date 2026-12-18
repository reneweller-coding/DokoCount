/** @file Recommend.cpp
 *  @brief What the home screen recommends and what else has something to do today.
 *  @author DokoCount
 */
#include "trainer_core/Recommend.h"

#include "trainer_core/Extras.h"

#include <algorithm>

namespace trainer
{

bool inProgress( const Course &course, const std::string &id )
{
    return id != "A0" && course.unlocked( id ) && !course.mastered( id ) && course.state( id ).m_tasks > 0;
}

bool beginnerPath( const Course &course, const ProgressT &progress )
{
    const auto said = progress.m_choices.find( "beginner" );
    if ( said != progress.m_choices.end() && said->second == "1" )
        return true;
    bool einstieg = false;
    for ( const auto &[ id, s ] : progress.m_lessons )
        if ( s.m_tasks > 0 || s.m_mastered )
        {
            if ( id.rfind( "E", 0 ) != 0 )
                return false; // another lesson or the placement: no beginner (any more)
            einstieg = true;
        }
    return einstieg && !course.mastered( "A0" );
}

NextT recommend( const Course &course, const ProgressT &progress, int today, const std::string &lastLesson )
{
    NextT      next;
    auto       einstieg = []( const std::string &id ) { return id.rfind( "E", 0 ) == 0; };
    const bool beginner = beginnerPath( course, progress );
    // 1. The Einstieg for a beginner, until it is through: the lesson played last, one started, the next one.
    if ( beginner )
    {
        if ( einstieg( lastLesson ) && inProgress( course, lastLesson ) )
        {
            next.m_kind   = NextE::LESSON;
            next.m_lesson = lastLesson;
            return next;
        }
        for ( const LessonT &l : lessons() )
            if ( l.m_course == 'E' && inProgress( course, l.m_id ) )
            {
                next.m_kind   = NextE::LESSON;
                next.m_lesson = l.m_id;
                return next;
            }
        for ( const LessonT &l : lessons() )
            if ( l.m_course == 'E' && course.unlocked( l.m_id ) && !course.mastered( l.m_id ) )
            {
                next.m_kind   = NextE::NEW_LESSON;
                next.m_lesson = l.m_id;
                return next;
            }
    }
    // 2. The placement, as long as nothing outside the Einstieg has been played (who started with A1 is not sent
    // back to it); a beginner goes on with the Kartenwerte instead.
    bool anyPlayed = false;
    for ( const auto &[ id, s ] : progress.m_lessons )
        anyPlayed = anyPlayed || ( id != "A0" && !einstieg( id ) && ( s.m_tasks > 0 || s.m_mastered ) );
    if ( !course.mastered( "A0" ) && !anyPlayed && !beginner )
    {
        next.m_kind   = NextE::PLACEMENT;
        next.m_lesson = "A0";
        return next;
    }
    // 3. The repetition.
    const int due = static_cast<int>( course.due( today ).size() );
    if ( due > 0 )
    {
        next.m_kind  = NextE::REPEAT;
        next.m_count = std::min( due, RepeatMost );
        return next;
    }
    // 4. The lesson started and not mastered: the one played last, else the first on the course map (not one of the
    // Einstieg: who only looked into it is not sent back there).
    if ( !lastLesson.empty() && inProgress( course, lastLesson ) )
    {
        next.m_kind   = NextE::LESSON;
        next.m_lesson = lastLesson;
        return next;
    }
    for ( const LessonT &l : lessons() )
        if ( l.m_course != 'E' && inProgress( course, l.m_id ) )
        {
            next.m_kind   = NextE::LESSON;
            next.m_lesson = l.m_id;
            return next;
        }
    // 5. The next lesson not started, without the Einstieg.
    for ( const LessonT &l : lessons() )
        if ( l.m_id != "A0" && l.m_course != 'E' && course.unlocked( l.m_id ) && !course.mastered( l.m_id ) )
        {
            next.m_kind   = NextE::NEW_LESSON;
            next.m_lesson = l.m_id;
            return next;
        }
    // 6. Everything mastered (the Einstieg need not be).
    next.m_kind = progress.m_dailyDone != today ? NextE::DAILY : NextE::FREE;
    return next;
}

bool probeDue( const Course &course, const ProgressT &progress, int today )
{
    int augen = 0;
    for ( const LessonT &l : lessons() )
        augen += l.m_course == 'A' && l.m_id != "A0" && course.mastered( l.m_id ) ? 1 : 0;
    if ( augen < ProbeAfter )
        return false;
    return progress.m_probes.empty() || today - progress.m_probes.back().m_day >= ProbeEvery;
}

TodoT todo( const Course &course, const ProgressT &progress, int today )
{
    TodoT t;
    t.m_daily    = progress.m_dailyDone != today;
    t.m_repeat   = std::min( static_cast<int>( course.due( today ).size() ), RepeatMost );
    t.m_mistakes = static_cast<int>( dueMistakes( progress.m_mistakes, today ).size() );
    t.m_probe    = probeDue( course, progress, today );
    t.m_drill    = drillKind( progress );
    return t;
}

CourseCountT courseCount( const Course &course, char letter )
{
    CourseCountT c;
    for ( const LessonT &l : lessons() )
    {
        if ( l.m_course != letter )
            continue;
        ++c.m_lessons;
        const bool mastered = course.mastered( l.m_id );
        c.m_mastered += mastered ? 1 : 0;
        c.m_started = c.m_started || mastered || course.state( l.m_id ).m_tasks > 0;
    }
    return c;
}

} // namespace trainer
