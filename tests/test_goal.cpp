/** @file test_goal.cpp
 *  @brief Tests of the day's goal on „Lernen“ (trainer::dayGoal): what it asks for, the ticks, the new day.
 *  @author DokoCount
 */
#include "doctest.h"

#include "trainer_core/Goal.h"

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

/** @brief The kinds of a goal's items, in order.
 *  @param[in] goal the goal
 *  @return them
 */
std::vector<GoalE> kinds( const DayGoalT &goal )
{
    std::vector<GoalE> out;
    for ( const GoalItemT &item : goal.m_items )
        out.push_back( item.m_kind );
    return out;
}

/** @brief A player in the middle: the placement and A1 to A3 mastered, A4 started, two repetition items due.
 *  @return the progress
 */
ProgressT middle()
{
    ProgressT p;
    for ( const char *id : { "A0", "A1", "A2", "A3" } )
        master( p, id );
    p.m_lessons[ "A4" ].m_tasks = 5;
    p.m_review[ "card:HA" ]     = { 1, Today };
    p.m_review[ "card:CK" ]     = { 2, Today - 3 };
    p.m_review[ "card:SQ" ]     = { 2, Today + 2 }; // not due
    return p;
}

/** @brief A position of „Meine Fehler“ (only the fields the goal looks at).
 *  @param[in] id its id
 *  @return it
 */
MistakeT mistake( int id )
{
    MistakeT m;
    m.m_id    = id;
    m.m_round = "x";
    m.m_good  = { "CQ" };
    return m;
}

} // namespace

/** @brief Test: dayGoal: a fresh player has the placement as the goal, nothing else. */
TEST_CASE( "dayGoal: a fresh player has the placement as the goal, nothing else" )
{
    ProgressT      p;
    Course         c( p );
    const DayGoalT g = dayGoal( c, p, Today, "" );
    REQUIRE( kinds( g ) == std::vector<GoalE>{ GoalE::PLACEMENT } );
    CHECK_FALSE( g.m_items[ 0 ].m_done );
    CHECK_FALSE( g.done() );
    // Taken: ticked, and the goal is done (the lesson that comes next waits for tomorrow).
    master( p, "A0" );
    noteToday( p, GoalE::PLACEMENT, Today );
    const DayGoalT after = dayGoal( c, p, Today, "" );
    REQUIRE( kinds( after ) == std::vector<GoalE>{ GoalE::PLACEMENT } );
    CHECK( after.m_items[ 0 ].m_done );
    CHECK( after.done() );
}

/** @brief Test: dayGoal: in the middle: the repetitions due, a stage, the game of the day. */
TEST_CASE( "dayGoal: in the middle: the repetitions due, a stage, the game of the day" )
{
    ProgressT      p = middle();
    Course         c( p );
    const DayGoalT g = dayGoal( c, p, Today, "A4" );
    REQUIRE( kinds( g ) == std::vector<GoalE>{ GoalE::REPEAT, GoalE::STAGE, GoalE::DAILY } );
    CHECK( g.m_items[ 0 ].m_count == 2 );
    CHECK_FALSE( g.done() );
}

/** @brief Test: dayGoal: the repetition stays on the list with its number and is ticked once done. */
TEST_CASE( "dayGoal: the repetition stays on the list with its number and is ticked once done" )
{
    ProgressT p = middle();
    Course    c( p );
    c.review( "card:HA", true, Today );
    noteToday( p, GoalE::REPEAT, Today );
    DayGoalT g = dayGoal( c, p, Today, "A4" );
    CHECK( g.m_items[ 0 ].m_kind == GoalE::REPEAT );
    CHECK( g.m_items[ 0 ].m_count == 2 );
    CHECK_FALSE( g.m_items[ 0 ].m_done );
    // A wrong answer counts as done too: the item comes again on a later day.
    c.review( "card:CK", false, Today );
    noteToday( p, GoalE::REPEAT, Today );
    g = dayGoal( c, p, Today, "A4" );
    CHECK( g.m_items[ 0 ].m_count == 2 );
    CHECK( g.m_items[ 0 ].m_done );
    CHECK_FALSE( g.done() );
}

/** @brief Test: dayGoal: everything done gives the friendly end; the next day starts afresh. */
TEST_CASE( "dayGoal: everything done gives the friendly end; the next day starts afresh" )
{
    ProgressT p = middle();
    Course    c( p );
    c.review( "card:HA", true, Today );
    c.review( "card:CK", true, Today );
    noteToday( p, GoalE::REPEAT, Today );
    noteToday( p, GoalE::REPEAT, Today );
    noteToday( p, GoalE::STAGE, Today );
    p.m_dailyDone    = Today;
    const DayGoalT g = dayGoal( c, p, Today, "A4" );
    CHECK( kinds( g ) == std::vector<GoalE>{ GoalE::REPEAT, GoalE::STAGE, GoalE::DAILY } );
    CHECK( g.done() );
    // The next day: nothing done yet, the stage and the game of the day are open again.
    const DayGoalT tomorrow = dayGoal( c, p, Today + 1, "A4" );
    CHECK_FALSE( tomorrow.done() );
    for ( const GoalItemT &item : tomorrow.m_items )
        CHECK_FALSE( item.m_done );
    // A count on the next day starts from nothing.
    noteToday( p, GoalE::STAGE, Today + 1 );
    CHECK( p.m_today.m_day == Today + 1 );
    CHECK( p.m_today.m_steps == 1 );
    CHECK( p.m_today.m_repeats == 0 );
}

/** @brief Test: dayGoal: the game of the day waits until counting has its basics, unless played today. */
TEST_CASE( "dayGoal: the game of the day waits until counting has its basics, unless played today" )
{
    ProgressT p;
    master( p, "A0" );
    master( p, "A1" );
    Course c( p );
    CHECK( kinds( dayGoal( c, p, Today, "" ) ) == std::vector<GoalE>{ GoalE::STAGE } );
    p.m_dailyDone = Today;
    const DayGoalT g = dayGoal( c, p, Today, "" );
    REQUIRE( kinds( g ) == std::vector<GoalE>{ GoalE::STAGE, GoalE::DAILY } );
    CHECK( g.m_items[ 1 ].m_done );
}

/** @brief Test: dayGoal: with every lesson mastered the game of the day is the goal, no stage. */
TEST_CASE( "dayGoal: with every lesson mastered the game of the day is the goal, no stage" )
{
    ProgressT p;
    for ( const LessonT &l : lessons() )
        master( p, l.m_id );
    Course c( p );
    CHECK( kinds( dayGoal( c, p, Today, "" ) ) == std::vector<GoalE>{ GoalE::DAILY } );
}

/** @brief Test: dayGoal: „Meine Fehler“ asks one session; asked counts, right or not. */
TEST_CASE( "dayGoal: „Meine Fehler“ asks one session; asked counts, right or not" )
{
    ProgressT p = middle();
    for ( int i = 1; i <= 7; ++i )
        p.m_mistakes.push_back( mistake( i ) );
    Course   c( p );
    DayGoalT g = dayGoal( c, p, Today, "A4" );
    REQUIRE( g.m_items.back().m_kind == GoalE::MISTAKES );
    CHECK( g.m_items.back().m_count == MistakeSession );
    // Five asked, one of them wrong (it stays due but was asked today).
    for ( int i = 0; i < MistakeSession; ++i )
    {
        mistakeAnswered( p.m_mistakes, i + 1, i != 2, Today );
        noteToday( p, GoalE::MISTAKES, Today );
    }
    g = dayGoal( c, p, Today, "A4" );
    CHECK( g.m_items.back().m_count == MistakeSession );
    CHECK( g.m_items.back().m_done );
    // Two positions only: two asked are enough.
    ProgressT q = middle();
    q.m_mistakes.push_back( mistake( 1 ) );
    q.m_mistakes.push_back( mistake( 2 ) );
    Course d( q );
    CHECK( dayGoal( d, q, Today, "A4" ).m_items.back().m_count == 2 );
}

/** @brief Test: stageReached: a rung up, the test begun, mastered, or a lesson's first task. */
TEST_CASE( "stageReached: a rung up, the test begun, mastered, or a lesson's first task" )
{
    FeedbackT f;
    CHECK_FALSE( stageReached( f, false ) );
    CHECK( stageReached( f, true ) );
    f.m_harder = true;
    CHECK( stageReached( f, false ) );
    f        = FeedbackT();
    f.m_easier = true;
    CHECK_FALSE( stageReached( f, false ) );
    f             = FeedbackT();
    f.m_testStarted = true;
    CHECK( stageReached( f, false ) );
    f          = FeedbackT();
    f.m_passed = true;
    CHECK( stageReached( f, false ) );
}

/** @brief Test: dueTasks: the value of a nine is not asked while the deck has none. */
TEST_CASE( "dueTasks: the value of a nine is not asked while the deck has none" )
{
    ProgressT p = middle();
    p.m_review[ "card:H9" ] = { 0, Today };
    Course c( p );
    CHECK( dueTasks( c, p, Today ) == 2 );
    p.m_rules.m_nines = true;
    CHECK( dueTasks( c, p, Today ) == 3 );
    // Only a nine due without nines: nothing to repeat, the lesson comes.
    ProgressT q;
    for ( const char *id : { "A0", "A1" } )
        master( q, id );
    q.m_review[ "card:D9" ] = { 0, Today };
    Course d( q );
    CHECK( recommend( d, q, Today, "" ).m_kind == NextE::NEW_LESSON );
    CHECK( kinds( dayGoal( d, q, Today, "" ) ) == std::vector<GoalE>{ GoalE::STAGE } );
}
