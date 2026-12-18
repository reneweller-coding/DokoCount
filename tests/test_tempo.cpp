/** @file test_tempo.cpp
 *  @brief Tests of „Tempo messen“ (Tempo.h): the verdicts, the effort of a slow device and its floors, the time budget
 *         of the strong bots, the result in the progress file, and a short measurement.
 *  @author DokoCount
 */
#include "doctest.h"

#include "trainer_core/Course.h"
#include "trainer_core/Tempo.h"

#include <chrono>
#include <thread>

using namespace trainer;

namespace
{

/** @brief A measured lesson item.
 *  @param[in] id the lesson
 *  @param[in] median its median time in milliseconds
 *  @param[in] slowest its slowest time
 *  @return the item
 */
TempoItemT taskItem( const std::string &id, double median, double slowest = 0.0 )
{
    TempoItemT item;
    item.m_id        = id;
    item.m_kind      = TempoKindE::TASK;
    item.m_medianMs  = median;
    item.m_slowestMs = slowest > 0.0 ? slowest : median;
    item.m_runs      = 5;
    return item;
}

/** @brief A measured move item.
 *  @param[in] level the level
 *  @param[in] median its median time in milliseconds
 *  @param[in] slowest its slowest time
 *  @return the item
 */
TempoItemT moveItem( int level, double median, double slowest = 0.0 )
{
    TempoItemT item  = taskItem( "L" + std::to_string( level ), median, slowest );
    item.m_kind      = TempoKindE::MOVE;
    return item;
}

} // namespace

/** @brief Test: effortFor: a fast device keeps the full effort; a slow one gets a bounded share. */
TEST_CASE( "effortFor: a fast device keeps the full effort; a slow one gets a bounded share" )
{
    CHECK( effortFor( {} ) == 1.0 );
    // This PC (18.12.2026): every lesson's median under a tenth of a second.
    const std::vector<TempoItemT> pc = { taskItem( "S1", 21 ), taskItem( "S5", 68, 270 ), taskItem( "B9", 63 ),
                                         taskItem( "K9", 0.2 ) };
    CHECK( effortFor( pc ) == 1.0 );
    CHECK( effortFor( { taskItem( "S1", 400 ), taskItem( "B9", 1000 ) } ) == 1.0 );
    // Slower: the share that brings the slowest lesson to the target, rounded down to steps of 5 %.
    CHECK( effortFor( { taskItem( "S1", 400 ), taskItem( "B9", 2000 ) } ) == doctest::Approx( 0.5 ) );
    CHECK( effortFor( { taskItem( "B9", 1250 ) } ) == doctest::Approx( 0.8 ) );
    CHECK( effortFor( { taskItem( "B9", 1500 ) } ) == doctest::Approx( 0.65 ) );
    // Never below the floor, however slow.
    CHECK( effortFor( { taskItem( "B9", 2600 ) } ) == doctest::Approx( MinEffort ) );
    CHECK( effortFor( { taskItem( "B9", 60000 ) } ) == doctest::Approx( MinEffort ) );
    // The bots' moves do not count: their time budget looks after them.
    CHECK( effortFor( { taskItem( "S1", 100 ), moveItem( 4, 5000 ) } ) == 1.0 );
}

/** @brief Test: scaled: unchanged at full effort, a share with a floor below it. */
TEST_CASE( "scaled: unchanged at full effort, a share with a floor below it" )
{
    REQUIRE( effort() == 1.0 );
    CHECK( scaled( 300, 150 ) == 300 );
    CHECK( scaled( 4000, 2000 ) == 4000 );
    CHECK( scaled( 7, 20 ) == 7 );
    {
        const EffortScope half( 0.5 );
        CHECK( effort() == doctest::Approx( 0.5 ) );
        CHECK( scaled( 300, 150 ) == 150 );
        CHECK( scaled( 40, 10 ) == 20 );
        CHECK( scaled( 14, 4 ) == 7 );
        CHECK( scaled( 7, 20 ) == 7 ); // a floor above the number: the number
    }
    {
        const EffortScope low( 0.1 ); // clamped to the floor of the effort
        CHECK( effort() == doctest::Approx( MinEffort ) );
        CHECK( scaled( 300, 150 ) == 150 );
        CHECK( scaled( 1000, 100 ) == 400 );
    }
    CHECK( effort() == 1.0 );
    CHECK( scaled( 300, 150 ) == 300 );
}

/** @brief Test: verdict: the starting thresholds for tasks and moves. */
TEST_CASE( "verdict: the starting thresholds for tasks and moves" )
{
    CHECK( verdict( taskItem( "S1", 300, 900 ) ) == VerdictE::SMOOTH );
    CHECK( verdict( taskItem( "S1", 300, 1500 ) ) == VerdictE::NOTICEABLE ); // one slow task
    CHECK( verdict( taskItem( "S1", 1200, 3000 ) ) == VerdictE::NOTICEABLE );
    CHECK( verdict( taskItem( "S1", 1200, 5000 ) ) == VerdictE::SLOW );
    CHECK( verdict( taskItem( "S1", 2000 ) ) == VerdictE::SLOW );
    CHECK( verdict( moveItem( 4, 230, 370 ) ) == VerdictE::SMOOTH ); // this PC's level 4 (18.12.2026)
    CHECK( verdict( moveItem( 3, 400, 1000 ) ) == VerdictE::NOTICEABLE );
    CHECK( verdict( moveItem( 3, 700 ) ) == VerdictE::SLOW );
    TempoT t;
    CHECK( overall( t ) == VerdictE::SMOOTH );
    t.m_items = { taskItem( "S1", 100 ), moveItem( 4, 400, 900 ), taskItem( "K9", 1 ) };
    CHECK( overall( t ) == VerdictE::NOTICEABLE );
}

/** @brief Test: budgetSamples: the level's own samples on a fast device, fewer on a slow one, never under the least. */
TEST_CASE( "budgetSamples: the level's own samples on a fast device, fewer on a slow one, never under the least" )
{
    CHECK( budgetSamples( 0, 3.0 ) == 0 );   // a level without samples
    CHECK( budgetSamples( 150, 0.0 ) == 0 ); // nothing measured yet: the level's own
    CHECK( budgetSamples( 150, 1.0 ) == 150 );
    CHECK( budgetSamples( 150, 4.0 ) == 100 );
    CHECK( budgetSamples( 150, 1000.0 ) == BotLeastSamples );
    CHECK( budgetSamples( 8, 0.01 ) == 8 );
}

/** @brief Test: median: the middle of odd and even numbers of times. */
TEST_CASE( "median: the middle of odd and even numbers of times" )
{
    CHECK( median( {} ) == 0.0 );
    CHECK( median( { 5.0, 1.0, 3.0 } ) == 3.0 );
    CHECK( median( { 4.0, 1.0, 3.0, 2.0 } ) == 2.5 );
}

/** @brief Test: saveProgress: the day's counts and the measurement come back; without one the effort is full. */
TEST_CASE( "saveProgress: the day's counts and the measurement come back; without one the effort is full" )
{
    ProgressT p;
    p.m_today       = { 20000, 3, 1, 2, 1 };
    p.m_tempo.m_day = 20000;
    p.m_tempo.m_effort      = 0.65;
    p.m_tempo.m_msPerSample = 2.5;
    TempoItemT m            = moveItem( 4, 420, 880 );
    m.m_samples             = 120;
    m.m_own                 = 150;
    p.m_tempo.m_items       = { taskItem( "S5", 1500, 2400 ), m };
    ProgressT back;
    REQUIRE( loadProgress( saveProgress( p ), back ) );
    CHECK( back.m_today.m_day == 20000 );
    CHECK( back.m_today.m_repeats == 3 );
    CHECK( back.m_today.m_steps == 1 );
    CHECK( back.m_today.m_mistakes == 2 );
    CHECK( back.m_today.m_placed == 1 );
    CHECK( back.m_tempo.m_day == 20000 );
    CHECK( back.m_tempo.m_effort == doctest::Approx( 0.65 ) );
    CHECK( back.m_tempo.m_msPerSample == doctest::Approx( 2.5 ) );
    REQUIRE( back.m_tempo.m_items.size() == 2 );
    CHECK( back.m_tempo.m_items[ 0 ].m_id == "S5" );
    CHECK( back.m_tempo.m_items[ 0 ].m_kind == TempoKindE::TASK );
    CHECK( back.m_tempo.m_items[ 0 ].m_slowestMs == doctest::Approx( 2400 ) );
    CHECK( back.m_tempo.m_items[ 1 ].m_kind == TempoKindE::MOVE );
    CHECK( back.m_tempo.m_items[ 1 ].m_samples == 120 );
    CHECK( back.m_tempo.m_items[ 1 ].m_own == 150 );
    ProgressT fresh;
    REQUIRE( loadProgress( saveProgress( ProgressT() ), fresh ) );
    CHECK( fresh.m_tempo.m_day == -1 );
    CHECK( fresh.m_tempo.m_effort == 1.0 );
}

/** @brief Test: TempoRun: a short measurement of a lesson and a level runs through on its thread. */
TEST_CASE( "TempoRun: a short measurement of a lesson and a level runs through on its thread" )
{
    TempoRun run;
    run.start( doko::RulesT(), 0.01, { "K9", "L2" } );
    for ( int i = 0; i < 6000 && run.running(); ++i )
        std::this_thread::sleep_for( std::chrono::milliseconds( 10 ) );
    REQUIRE( run.finished() );
    CHECK( run.share() == 1.0f );
    const std::vector<TempoItemT> items = run.items();
    REQUIRE( items.size() == 2 );
    CHECK( items[ 0 ].m_id == "K9" );
    CHECK( items[ 0 ].m_kind == TempoKindE::TASK );
    CHECK( items[ 0 ].m_runs >= TempoMinRuns );
    CHECK( items[ 1 ].m_kind == TempoKindE::MOVE );
    CHECK( items[ 1 ].m_runs >= TempoMinRuns );
    CHECK( items[ 1 ].m_own == 8 );
    CHECK( items[ 1 ].m_samples >= BotLeastSamples );
    CHECK( items[ 1 ].m_samples <= 8 );
    const TempoT t = run.result( 20000 );
    CHECK( t.m_day == 20000 );
    CHECK( t.m_effort == effortFor( items ) );
    CHECK( t.m_msPerSample > 0.0 );
    // The measurement ran at full effort on its thread; this thread's effort is untouched.
    CHECK( effort() == 1.0 );
}

/** @brief Test: TempoRun: stopped, it ends soon and keeps nothing as finished. */
TEST_CASE( "TempoRun: stopped, it ends soon and keeps nothing as finished" )
{
    TempoRun run;
    run.start( doko::RulesT(), 30.0, { "K9", "S1" } );
    std::this_thread::sleep_for( std::chrono::milliseconds( 50 ) );
    const auto begin = std::chrono::steady_clock::now();
    run.cancel();
    CHECK( std::chrono::steady_clock::now() - begin < std::chrono::seconds( 5 ) );
    CHECK_FALSE( run.running() );
    CHECK_FALSE( run.finished() );
    CHECK( run.items().empty() );
}

/** @brief Test: the lesson makers still make sound tasks at the lowest effort. */
TEST_CASE( "the lesson makers still make sound tasks at the lowest effort" )
{
    const EffortScope low( MinEffort );
    for ( const char *id : { "S1", "S4", "S7", "B8", "B9", "K9" } )
    {
        const LessonT *lesson = findLesson( id );
        REQUIRE( lesson != nullptr );
        for ( int rung = 0; rung < static_cast<int>( lesson->m_rungs.size() ); ++rung )
        {
            const TaskT t = makeTask( *lesson, rung, false, doko::RulesT(), 7 + rung );
            CHECK( !t.m_steps.empty() );
            CHECK( !t.m_questions.empty() );
        }
    }
}
