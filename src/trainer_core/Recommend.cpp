/** @file Recommend.cpp
 *  @brief What the home screen recommends and what else has something to do today.
 *  @author DokoCount
 */
#include "trainer_core/Recommend.h"

#include "trainer_core/Extras.h"

#include <algorithm>
#include <optional>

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

NextT nextLesson( const Course &course, const ProgressT &progress, const std::string &lastLesson )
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
    // 4. (3. is the repetition, in recommend()) The lesson started and not mastered: the one played last, else the
    // first on the course map (not one of the Einstieg: who only looked into it is not sent back there).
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
    return next; // FREE: every lesson is mastered (the Einstieg need not be)
}

NextT recommend( const Course &course, const ProgressT &progress, int today, const std::string &lastLesson )
{
    const NextT lesson = nextLesson( course, progress, lastLesson );
    // 1. The Einstieg for a beginner, 2. the placement: before the repetition.
    const bool einstieg = !lesson.m_lesson.empty() && lesson.m_lesson.rfind( "E", 0 ) == 0;
    if ( lesson.m_kind == NextE::PLACEMENT || ( einstieg && beginnerPath( course, progress ) ) )
        return lesson;
    // 3. The repetition.
    const int due = dueTasks( course, progress, today );
    if ( due > 0 )
    {
        NextT next;
        next.m_kind  = NextE::REPEAT;
        next.m_count = std::min( due, RepeatMost );
        return next;
    }
    // 4. and 5. A lesson.
    if ( lesson.m_kind != NextE::FREE )
        return lesson;
    // 6. Everything mastered (the Einstieg need not be).
    NextT next;
    next.m_kind = progress.m_dailyDone != today ? NextE::DAILY : NextE::FREE;
    return next;
}

int dueTasks( const Course &course, const ProgressT &progress, int today )
{
    int n = 0;
    for ( const std::string &key : course.due( today ) )
    {
        const std::optional<doko::Card> card =
            key.rfind( "card:", 0 ) == 0 ? doko::parseCard( key.substr( 5 ) ) : std::nullopt;
        n += card && !progress.m_rules.m_nines && card->m_rank == doko::RankE::NINE ? 0 : 1;
    }
    return n;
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
    // The puzzle is for players who know the game: some lesson of the Einstieg or of the Augen mastered.
    t.m_puzzle   = progress.m_puzzleDone != today && ( courseCount( course, 'A' ).m_mastered > 0 ||
                                                     courseCount( course, 'E' ).m_mastered > 0 );
    t.m_repeat   = std::min( dueTasks( course, progress, today ), RepeatMost );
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
        if ( l.m_course != letter || !course.shown( l ) )
            continue;
        ++c.m_lessons;
        const bool mastered = course.mastered( l.m_id );
        c.m_mastered += mastered ? 1 : 0;
        c.m_started = c.m_started || mastered || course.state( l.m_id ).m_tasks > 0;
    }
    return c;
}

} // namespace trainer
