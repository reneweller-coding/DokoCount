/** @file test_recommend.cpp
 *  @brief Tests of the home screen's recommendation („Weiter lernen“), the small cards and the courses' counts.
 *  @author DokoCount
 */
#include "doctest.h"

#include "trainer_core/Recommend.h"

using namespace trainer;

namespace
{

constexpr int Today = 20000; ///< a day number for the tests

/** @brief Marks a lesson as mastered.
 *  @param[in,out] p the progress
 *  @param[in] id the lesson
 */
void master( ProgressT &p, const std::string &id )
{
    p.m_lessons[ id ].m_mastered = true;
    p.m_lessons[ id ].m_tasks    = 20;
}

/** @brief Marks a lesson as started, not mastered.
 *  @param[in,out] p the progress
 *  @param[in] id the lesson
 *  @param[in] rung its rung
 */
void start( ProgressT &p, const std::string &id, int rung = 1 )
{
    p.m_lessons[ id ].m_tasks = 5;
    p.m_lessons[ id ].m_rung  = rung;
}

/** @brief Masters every lesson of the course.
 *  @param[in,out] p the progress
 */
void masterAll( ProgressT &p )
{
    for ( const LessonT &l : lessons() )
        master( p, l.m_id );
}

} // namespace

/** @brief Test: recommend: a fresh player is sent to the placement. */
TEST_CASE( "recommend: a fresh player is sent to the placement" )
{
    ProgressT p;
    Course    c( p );
    const NextT n = recommend( c, p, Today, "" );
    CHECK( n.m_kind == NextE::PLACEMENT );
    CHECK( n.m_lesson == "A0" );
}

/** @brief Test: recommend: who started without the placement is not sent back to it. */
TEST_CASE( "recommend: who started without the placement is not sent back to it" )
{
    ProgressT p;
    start( p, "A1" );
    Course      c( p );
    const NextT n = recommend( c, p, Today, "" );
    CHECK( n.m_kind == NextE::LESSON );
    CHECK( n.m_lesson == "A1" );
}

/** @brief Test: recommend: due items come before the lessons. */
TEST_CASE( "recommend: due items come before the lessons" )
{
    ProgressT p;
    master( p, "A0" );
    start( p, "A1" );
    p.m_review[ "card:HA" ] = { 1, Today };
    p.m_review[ "card:CQ" ] = { 2, Today - 3 };
    p.m_review[ "card:DT" ] = { 2, Today + 2 }; // not due yet
    Course      c( p );
    const NextT n = recommend( c, p, Today, "A1" );
    CHECK( n.m_kind == NextE::REPEAT );
    CHECK( n.m_count == 2 );
    CHECK( todo( c, p, Today ).m_repeat == 2 );
}

/** @brief Test: recommend: the lesson played last comes before other started ones. */
TEST_CASE( "recommend: the lesson played last comes before other started ones" )
{
    ProgressT p;
    master( p, "A0" );
    master( p, "A1" );
    start( p, "A2" );
    start( p, "K1" );
    Course c( p );
    CHECK( recommend( c, p, Today, "K1" ).m_lesson == "K1" );
    CHECK( recommend( c, p, Today, "" ).m_lesson == "A2" );
    // A last lesson that is mastered by now does not count.
    CHECK( recommend( c, p, Today, "A1" ).m_lesson == "A2" );
    CHECK( recommend( c, p, Today, "A1" ).m_kind == NextE::LESSON );
}

/** @brief Test: recommend: without a started lesson the next unlocked one. */
TEST_CASE( "recommend: without a started lesson the next unlocked one" )
{
    ProgressT p;
    master( p, "A0" );
    master( p, "A1" );
    Course      c( p );
    const NextT n = recommend( c, p, Today, "A1" );
    CHECK( n.m_kind == NextE::NEW_LESSON );
    CHECK( c.unlocked( n.m_lesson ) );
    CHECK_FALSE( c.mastered( n.m_lesson ) );
    CHECK( n.m_lesson != "A0" );
}

/** @brief Test: recommend: everything mastered gives the game of the day, then a free game. */
TEST_CASE( "recommend: everything mastered gives the game of the day, then a free game" )
{
    ProgressT p;
    masterAll( p );
    Course c( p );
    CHECK( recommend( c, p, Today, "" ).m_kind == NextE::DAILY );
    p.m_dailyDone = Today;
    CHECK( recommend( c, p, Today, "" ).m_kind == NextE::FREE );
}

/** @brief Test: todo: the small cards only show what has something to do. */
TEST_CASE( "todo: the small cards only show what has something to do" )
{
    ProgressT p;
    Course    c( p );
    TodoT     t = todo( c, p, Today );
    CHECK( t.m_daily );
    CHECK( t.m_repeat == 0 );
    CHECK( t.m_mistakes == 0 );
    CHECK_FALSE( t.m_probe );
    CHECK( t.m_drill.empty() );
    p.m_dailyDone              = Today;
    p.m_errors[ "ace_as_ten" ] = 5;
    t                          = todo( c, p, Today );
    CHECK_FALSE( t.m_daily );
    CHECK( t.m_drill == "ace_as_ten" );
}

/** @brief Test: todo: the Zählprobe is due after some of the Augen course and then every few days. */
TEST_CASE( "todo: the Zählprobe is due after some of the Augen course and then every few days" )
{
    ProgressT p;
    Course    c( p );
    for ( int i = 0; i < ProbeAfter - 1; ++i )
        master( p, "A" + std::to_string( i + 1 ) );
    CHECK_FALSE( probeDue( c, p, Today ) );
    master( p, "A" + std::to_string( ProbeAfter ) );
    CHECK( probeDue( c, p, Today ) );
    p.m_probes.push_back( { Today - 2, 5, 6 } );
    CHECK_FALSE( probeDue( c, p, Today ) );
    CHECK( probeDue( c, p, Today - 2 + ProbeEvery ) );
}

/** @brief Test: courseCount: lessons, mastered and started per course. */
TEST_CASE( "courseCount: lessons, mastered and started per course" )
{
    ProgressT p;
    Course    c( p );
    CourseCountT a = courseCount( c, 'A' );
    CHECK( a.m_lessons > 5 );
    CHECK( a.m_mastered == 0 );
    CHECK_FALSE( a.m_started );
    master( p, "A1" );
    start( p, "A2" );
    a = courseCount( c, 'A' );
    CHECK( a.m_mastered == 1 );
    CHECK( a.m_started );
    CHECK( courseCount( c, 'K' ).m_started == false );
    int all = 0;
    p.m_choices[ "follow" ] = "1"; // with the lesson that must be switched on (P9)
    for ( const char letter : { 'E', 'A', 'K', 'P', 'B', 'S', 'T' } )
        all += courseCount( c, letter ).m_lessons;
    CHECK( courseCount( c, 'E' ).m_lessons == 5 );
    CHECK( all == static_cast<int>( lessons().size() ) );
}

/** @brief Test: recommend: who said he does not know Doppelkopf goes through the Einstieg, then to the Kartenwerte
 *         without the placement. */
TEST_CASE( "recommend: a beginner goes through the Einstieg, then on to the Kartenwerte" )
{
    ProgressT p;
    p.m_choices[ "beginner" ] = "1";
    Course c( p );
    CHECK( beginnerPath( c, p ) );
    NextT n = recommend( c, p, Today, "" );
    CHECK( n.m_kind == NextE::NEW_LESSON );
    CHECK( n.m_lesson == "E1" );
    start( p, "E1" );
    n = recommend( c, p, Today, "E1" );
    CHECK( n.m_kind == NextE::LESSON );
    CHECK( n.m_lesson == "E1" );
    master( p, "E1" );
    master( p, "E2" );
    CHECK( recommend( c, p, Today, "E2" ).m_lesson == "E3" );
    // Due items wait while the Einstieg runs.
    p.m_review[ "card:HA" ] = { 1, Today };
    CHECK( recommend( c, p, Today, "E2" ).m_lesson == "E3" );
    p.m_review.clear();
    for ( const char *id : { "E3", "E4", "E5" } )
        master( p, id );
    // Through: no placement for a beginner, the Kartenwerte come next.
    n = recommend( c, p, Today, "E5" );
    CHECK( n.m_kind == NextE::NEW_LESSON );
    CHECK( n.m_lesson == "A1" );
}

/** @brief Test: recommend: who began with the Einstieg (without the intro's choice) goes on with it; who played
 *         anything else or took the placement leaves the beginner's path. */
TEST_CASE( "recommend: who began with the Einstieg goes on with it" )
{
    ProgressT p;
    Course    c( p );
    CHECK_FALSE( beginnerPath( c, p ) );
    master( p, "E1" );
    CHECK( beginnerPath( c, p ) );
    NextT n = recommend( c, p, Today, "E1" );
    CHECK( n.m_kind == NextE::NEW_LESSON );
    CHECK( n.m_lesson == "E2" );
    start( p, "A1" );
    CHECK_FALSE( beginnerPath( c, p ) );
    CHECK( recommend( c, p, Today, "A1" ).m_lesson == "A1" );

    // The placement ends the path, also when it was chosen in the intro.
    ProgressT q;
    q.m_choices[ "beginner" ] = "1";
    Course     d( q );
    const TaskT placement = makeTask( *findLesson( "A0" ), 0, false, q.m_rules, 5 );
    d.place( placement, {}, {} );
    CHECK_FALSE( beginnerPath( d, q ) );
    CHECK( q.m_choices.count( "beginner" ) == 0 );
    CHECK( recommend( d, q, Today, "" ).m_lesson == "A1" );
}

/** @brief Test: recommend: an experienced player is never sent to the Einstieg; a lesson of it only comes back when
 *         it was played last. */
TEST_CASE( "recommend: an experienced player is not sent to the Einstieg" )
{
    ProgressT p;
    Course    c( p );
    // A fresh player still gets the placement first, even with the Einstieg open.
    CHECK( recommend( c, p, Today, "" ).m_kind == NextE::PLACEMENT );
    master( p, "A0" );
    CHECK( recommend( c, p, Today, "" ).m_lesson == "A1" );
    start( p, "E1" );
    master( p, "A1" );
    CHECK_FALSE( beginnerPath( c, p ) );
    CHECK( recommend( c, p, Today, "A1" ).m_lesson == "A2" );
    CHECK( recommend( c, p, Today, "E1" ).m_lesson == "E1" );
    // Everything but the Einstieg mastered: the game of the day.
    for ( const LessonT &l : lessons() )
        if ( l.m_course != 'E' )
            master( p, l.m_id );
    CHECK( recommend( c, p, Today, "" ).m_kind == NextE::DAILY );
}
