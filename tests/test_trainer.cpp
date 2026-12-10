/** @file test_trainer.cpp
 *  @brief Tests of the trainer: tasks, mistakes, difficulty, tests, repetition, progress file, simulated learners.
 *  @author DokoCount
 */
#include "doctest.h"

#include "trainer_core/Analysis.h"
#include "trainer_core/Course.h"
#include "trainer_core/Play.h"

#include "doko_core/Bot.h"
#include "trainer_core/Simulation.h"
#include "trainer_core/SuitRun.h"

#include <numeric>

using namespace trainer;

namespace
{

/** The lessons of phase 3, in their order: the ones measured for the target band. */
const std::vector<std::string> FirstLessons = { "A1", "A2", "A3", "K1", "A4", "A5" };

/** @brief The right answers of a task.
 *  @param[in] task the task
 *  @return one per question
 */
std::vector<int> rightAnswers( const TaskT &task )
{
    std::vector<int> a;
    for ( const QuestionT &q : task.m_questions )
        a.push_back( q.m_answer );
    return a;
}

/** @brief Wrong answers for every question of a task.
 *  @param[in] task the task
 *  @return one per question
 */
std::vector<int> wrongAnswers( const TaskT &task )
{
    std::vector<int> a;
    for ( const QuestionT &q : task.m_questions )
        a.push_back( q.m_kind == AnswerE::CHOICE ? ( q.m_answer + 1 ) % static_cast<int>( q.m_choices.size() )
                                                 : q.m_answer + 3 );
    return a;
}

} // namespace

/** @brief Test: every lesson makes tasks whose answers fit their steps, the same from the same seed. */
TEST_CASE( "every lesson makes tasks whose answers fit their steps, the same from the same seed" )
{
    for ( const bool nines : { false, true } )
    {
        doko::RulesT rules;
        rules.m_nines = nines;
        for ( const LessonT &lesson : lessons() )
            for ( int rung = 0; rung < static_cast<int>( lesson.m_rungs.size() ); ++rung )
                for ( std::uint64_t seed = 1; seed <= ( lesson.m_type == TaskTypeE::HAND_JUDGE ? 4u : 30u ); ++seed )
                {
                    INFO( lesson.m_id << " rung " << rung << " seed " << seed );
                    TaskT task = makeTask( lesson, rung, false, rules, seed );
                    TaskT same = makeTask( lesson, rung, false, rules, seed );
                    if ( task.m_play )
                    {
                        playWithBot( task );
                        playWithBot( same );
                    }
                    REQUIRE_FALSE( task.m_questions.empty() );
                    CHECK( rightAnswers( task ) == rightAnswers( same ) );
                    for ( const QuestionT &q : task.m_questions )
                    {
                        REQUIRE( q.m_afterStep < static_cast<int>( task.m_steps.size() ) );
                        if ( q.m_kind == AnswerE::CHOICE && q.m_grade == GradeE::SET )
                            CHECK( ( q.m_answer > 0 && q.m_answer < ( 1 << q.m_choices.size() ) ) );
                        else if ( q.m_kind == AnswerE::CHOICE )
                            CHECK( q.m_answer < static_cast<int>( q.m_choices.size() ) );
                    }
                    if ( !nines )
                        for ( const StepT &s : task.m_steps )
                            for ( const doko::Card &c : s.m_cards )
                                CHECK( c.m_rank != doko::RankE::NINE );
                    if ( task.m_type == TaskTypeE::RUNNING_SUM || task.m_type == TaskTypeE::SIDE_SUM ||
                         task.m_type == TaskTypeE::WATCH_GAME )
                    {
                        int sum = 0;
                        for ( const StepT &s : task.m_steps )
                        {
                            CHECK( s.m_counted == task.m_countedSeats[ s.m_winner ] );
                            sum += s.m_counted ? doko::points( s.m_cards ) : 0;
                        }
                        // The last count question (stage 9 asks for both parties, the technique T6 asks more).
                        const QuestionT *count = nullptr;
                        for ( const QuestionT &q : task.m_questions )
                            if ( q.m_kind == AnswerE::NUMBER && q.m_prompt != "q.watch_now" &&
                                 ( q.m_param == task.m_counted || q.m_prompt != "q.watch" ) )
                                count = &q;
                        REQUIRE( count != nullptr );
                        CHECK( count->m_answer == sum );
                        CHECK( count->m_afterStep == static_cast<int>( task.m_steps.size() ) - 1 );
                    }
                }
    }
}

/** @brief Test: the deck questions of K1 know the numbers of the deck in use. */
TEST_CASE( "the deck questions of K1 know the numbers of the deck in use" )
{
    const doko::RulesT rules;
    const LessonT     *k1    = findLesson( "K1" );
    int                found = 0;
    for ( std::uint64_t seed = 1; seed <= 200; ++seed )
    {
        const TaskT task = makeTask( *k1, 1, false, rules, seed );
        if ( task.m_type != TaskTypeE::GROUP_COUNT )
            continue;
        ++found;
        const int group = task.m_questions[ 0 ].m_param;
        CHECK( task.m_questions[ 0 ].m_answer == ( group == doko::TrumpGroup ? 24 : group == 2 ? 4 : 6 ) );
    }
    CHECK( found > 0 );
}

/** @brief Test: mistakes are sorted by the difference to the right total. */
TEST_CASE( "mistakes are sorted by the difference to the right total" )
{
    TaskT task;
    task.m_type = TaskTypeE::SIDE_SUM;
    // Ours: 25 (ace, ten, king), 21 (ace, ten); theirs: 30 (ace, ace, queen, queen, jack ... as cards).
    task.m_steps.push_back( { StepKindE::TRICK, doko::parseCards( "CA CT CK" ), 0, 0, true } );
    task.m_steps.push_back( { StepKindE::TRICK, doko::parseCards( "SQ SQ HA DK" ), 0, 1, false } ); // 21 for them
    task.m_steps.push_back( { StepKindE::TRICK, doko::parseCards( "SA ST" ), 0, 2, true } );
    QuestionT q;
    q.m_afterStep = 2;
    q.m_answer    = 25 + 21;
    q.m_prompt    = "q.side_sum";
    task.m_questions.push_back( q );
    CHECK( classify( task, 0, 46 ) == ErrorE::NONE );
    CHECK( classify( task, 0, 46 - 25 ) == ErrorE::MISSED_TRICK );
    CHECK( classify( task, 0, 46 + 21 ) == ErrorE::WRONG_SIDE );
    CHECK( classify( task, 0, 46 - 2 ) == ErrorE::ACE_AS_TEN ); // two aces counted
    CHECK( classify( task, 0, 46 + 10 ) == ErrorE::CARRY );
    CHECK( classify( task, 0, 46 + 3 ) == ErrorE::TRICK_VALUE );
}

/** @brief Test: the difficulty climbs with nine of ten right and drops after two mistakes in a row. */
TEST_CASE( "the difficulty climbs with nine of ten right and drops after two mistakes in a row" )
{
    ProgressT progress;
    Course    course( progress );
    std::uint64_t seed = 1;
    for ( int i = 0; i < WindowSize; ++i )
    {
        const TaskT task = course.next( "A3", seed++ );
        course.submit( task, rightAnswers( task ), 5.0, 0 );
    }
    CHECK( course.state( "A3" ).m_rung == 1 );
    for ( int i = 0; i < 2; ++i )
    {
        const TaskT task = course.next( "A3", seed++ );
        course.submit( task, wrongAnswers( task ), 5.0, 0 );
    }
    CHECK( course.state( "A3" ).m_rung == 0 );
}

/** @brief Test: at the test rung the stage test starts; passed, the lesson is mastered and opens the next. */
TEST_CASE( "at the test rung the stage test starts; passed, the lesson is mastered and opens the next" )
{
    ProgressT progress;
    Course    course( progress );
    CHECK( course.unlocked( "A1" ) );
    CHECK_FALSE( course.unlocked( "A2" ) );
    std::uint64_t seed    = 1;
    bool          started = false;
    for ( int i = 0; i < 200 && !course.mastered( "A1" ); ++i )
    {
        const TaskT     task     = course.next( "A1", seed++ );
        const FeedbackT feedback = course.submit( task, rightAnswers( task ), 1.0, 0 );
        started                  = started || feedback.m_testStarted;
    }
    CHECK( started );
    CHECK( course.mastered( "A1" ) );
    CHECK( course.unlocked( "A2" ) );
    CHECK_FALSE( course.unlocked( "A4" ) ); // needs A3 and K1

    // Too slow fails the test of A1 (1.5 s a card on average).
    ProgressT slowProgress;
    Course    slow( slowProgress );
    bool      failed = false;
    for ( int i = 0; i < 200 && !failed; ++i )
    {
        const TaskT task = slow.next( "A1", seed++ );
        failed           = slow.submit( task, rightAnswers( task ), 3.0, 0 ).m_failed;
    }
    CHECK( failed );
    CHECK_FALSE( slow.mastered( "A1" ) );
}

/** @brief Test: the placement test skips at most up to stage 4. */
TEST_CASE( "the placement test skips at most up to stage 4" )
{
    ProgressT          progress;
    Course             course( progress );
    const TaskT        task = course.next( "A0", 7 );
    std::vector<int>   answers = rightAnswers( task );
    std::vector<double> seconds( answers.size(), 1.0 );
    CHECK( placementResult( task, answers, seconds ) == 3 );
    answers[ 8 ] += 4;
    CHECK( placementResult( task, answers, seconds ) == 2 );
    answers[ 6 ] += 4;
    CHECK( placementResult( task, answers, seconds ) == 1 );
    std::vector<double> slowTimes( answers.size(), 3.0 );
    CHECK( placementResult( task, answers, slowTimes ) == 0 );
    CHECK( course.place( task, rightAnswers( task ), seconds ) == 3 );
    CHECK( course.mastered( "A3" ) );
    CHECK_FALSE( course.unlocked( "A4" ) ); // K1 is still owed
}

/** @brief Test: repetition boxes, session points and the progress file. */
TEST_CASE( "repetition boxes, session points and the progress file" )
{
    ProgressT progress;
    Course    course( progress );
    course.review( "card:HA", true, 10 );
    CHECK( progress.m_review[ "card:HA" ].m_box == 1 );
    CHECK( progress.m_review[ "card:HA" ].m_due == 12 );
    course.review( "card:HA", false, 12 );
    CHECK( progress.m_review[ "card:HA" ].m_box == 0 );
    CHECK( course.due( 13 ) == std::vector<std::string>{ "card:HA" } );
    CHECK( course.due( 12 ).empty() );

    CHECK( sessionPoints( 8, 8 ) == 240 );
    CHECK( winLevel( sessionPoints( 4, 8 ) ) == 0 );
    CHECK( winLevel( 121 ) == 1 );
    CHECK( winLevel( 181 ) == 3 );
    CHECK( winLevel( 240 ) == 5 );
    CHECK( patternKey( doko::parseCards( "HK SA CQ DT" ) ) == "ATKD" );

    progress.m_rules.m_nines = true;
    progress.m_lessons[ "A2" ].m_rung     = 3;
    progress.m_lessons[ "A2" ].m_window   = { true, false, true };
    progress.m_lessons[ "A1" ].m_mastered = true;
    progress.m_errors[ "carry" ]          = 4;
    progress.m_choices[ "technique.weights" ] = "on";
    ProgressT back;
    REQUIRE( loadProgress( saveProgress( progress ), back ) );
    CHECK( back.m_rules.m_nines );
    CHECK( back.m_lessons[ "A2" ].m_rung == 3 );
    CHECK( back.m_lessons[ "A2" ].m_window == std::vector<bool>{ true, false, true } );
    CHECK( back.m_lessons[ "A1" ].m_mastered );
    CHECK( back.m_review[ "card:HA" ].m_box == 0 );
    CHECK( back.m_errors[ "carry" ] == 4 );
    CHECK( back.m_choices[ "technique.weights" ] == "on" );
    // The games played, by the rules.
    CHECK( rulesKey( doko::RulesT(), 3 ) == "n0 d1 s2 p1 L3" );
    CHECK( rulesKey( doko::RulesT::tournament(), 1 ) == "n0 d0 s0 p1 L1" );
    doko::Rng  rng( 5 );
    doko::Game game( progress.m_rules, doko::dealHands( progress.m_rules, rng ), 0 );
    while ( !game.isOver() )
        REQUIRE( game.play( game.legal().front() ) );
    countGame( progress, game, 3 );
    countGame( progress, game, 3, 2, 1 );
    progress.m_countDays[ 20000 ] = { 5, 4, 2, 1 };
    progress.m_tournaments.push_back( { 20000, 3, 57, 1 } );
    const std::string key = rulesKey( progress.m_rules, 3 );
    REQUIRE( loadProgress( saveProgress( progress ), back ) );
    CHECK( back.m_gameStats[ key ].m_games == 2 );
    CHECK( back.m_gameStats[ key ].m_score == 2 * game.score().m_playerScores[ 0 ] );
    CHECK( back.m_gameStats[ key ].m_augen == 2 * game.pointsOf( game.partyOf( 0 ) ) );
    CHECK( back.m_gameStats[ key ].m_undos == 2 );
    CHECK( back.m_gameStats[ key ].m_tips == 1 );
    CHECK( back.m_rating == doctest::Approx( progress.m_rating ) );
    CHECK( back.m_rating != doctest::Approx( 1000.0 ) );
    CHECK( back.m_countDays[ 20000 ][ 3 ] == 1 );
    REQUIRE( back.m_tournaments.size() == 1 );
    CHECK( back.m_tournaments[ 0 ].m_total == 57 );
    // Old keys of version 1.1.2.
    ProgressT old;
    REQUIRE( loadProgress( R"({ "gameStats": { "n0 d1 s2 p1 strong": [ 3, 1, 2, 300, 1, 0, 0, 0 ] } })", old ) );
    CHECK( old.m_gameStats[ "n0 d1 s2 p1 L3" ].m_games == 3 );
    ProgressT broken;
    CHECK_FALSE( loadProgress( "{ not json", broken ) );
    CHECK_FALSE( broken.m_rules.m_nines );
}

/** @brief Test: simulated learners: nobody stuck, success near the band, mistakes sorted. */
TEST_CASE( "simulated learners: nobody stuck, success near the band, mistakes sorted" )
{
    doko::Rng                  rng( 77 );
    int                        made   = 0;
    int                        sorted = 0;
    std::map<std::string, int> tasks;
    std::map<std::string, int> right;
    int                        stuck    = 0;
    int                        attempts = 0;
    for ( int n = 0; n < 20; ++n )
    {
        const SimReportT r = simulateCourse( randomProfile( rng ), rng.next(), doko::RulesT(), 120, 30, FirstLessons );
        for ( const std::string &id : FirstLessons )
        {
            // With forgetting, a slow learner may stay below a test's pass mark: allow a few, not many.
            stuck += r.m_masteredDay.at( id ) < 0 && ( id == FirstLessons.front() || r.m_tasks.count( id ) ) ? 1 : 0;
            attempts += r.m_tasks.count( id ) ? 1 : 0;
            if ( r.m_tasks.count( id ) )
            {
                tasks[ id ] += r.m_tasks.at( id );
                right[ id ] += r.m_right.at( id );
            }
        }
        made += r.m_madeErrors;
        sorted += r.m_sortedRight;
    }
    CHECK( stuck * 20 <= attempts );
    // Over all learners each lesson (but the last, which they reach well practised) stays near the band; a single
    // quick learner may go through without a mistake.
    for ( const std::string &id : FirstLessons )
        if ( id != "A5" )
        {
            const double share = static_cast<double>( right[ id ] ) / tasks[ id ];
            CHECK( share > 0.75 );
            CHECK( share < 0.97 );
        }
    CHECK( sorted > 0.85 * made );
}

/** @brief Test: a good simulated learner masters every lesson on its own, and play tasks get their answers. */
TEST_CASE( "a good simulated learner masters every lesson on its own, and play tasks get their answers" )
{
    LearnerProfileT good;
    good.m_value   = 0.95;
    good.m_pattern = 0.92;
    good.m_memory  = 0.95;
    good.m_side    = 0.95;
    good.m_deck    = 0.93;
    good.m_learn   = 0.05;
    good.m_speed   = 0.5;
    for ( const std::string &id : courseOrder() )
    {
        const SimReportT r = simulateCourse( good, 5, doko::RulesT(), 30, 20, { id } );
        INFO( id );
        CHECK( r.m_masteredDay.at( id ) >= 0 );
    }
    // A played game: the other party's points are read from the game.
    TaskT task = makeTask( *findLesson( "A7" ), 3, false, doko::RulesT(), 9 );
    REQUIRE( task.m_play );
    const doko::Game game = playWithBot( task );
    CHECK( task.m_questions.back().m_answer == game.pointsOf( doko::other( game.partyOf( 0 ) ) ) );
    CHECK( static_cast<int>( task.m_steps.size() ) == task.m_rules.trickCount() );
}

/** @brief Test: grids count copies of a card alike; bets are right on the right side. */
TEST_CASE( "grids count copies of a card alike; bets are right on the right side" )
{
    QuestionT q;
    q.m_kind    = AnswerE::GRID;
    q.m_choices = { "HT", "HT", "CQ", "CQ" };
    q.m_answer  = 0b0101; // one Dulle, one Alte out
    CHECK( isRight( q, 0b0101 ) );
    CHECK( isRight( q, 0b1010 ) ); // the other copies marked
    CHECK_FALSE( isRight( q, 0b0111 ) );
    QuestionT bet;
    bet.m_grade  = GradeE::BET;
    bet.m_answer = 4;
    CHECK( isRight( bet, 3 ) );
    CHECK_FALSE( isRight( bet, 2 ) );
    CHECK( betScore( 4, true ) > betScore( 3, true ) );
    CHECK( betScore( 2, true ) > betScore( 0, true ) );
}

/** @brief Test: the tip's reason for a lead. */
TEST_CASE( "the tip's reason for a lead" )
{
    doko::Rng        rng( 3 );
    const doko::Game game( doko::RulesT(), doko::dealHands( doko::RulesT(), rng ), 0 );
    for ( const doko::Card &c : game.hand( 0 ) )
    {
        const std::string key = tipFor( game, c );
        if ( doko::isTrump( c, game.type() ) )
            CHECK( key == "tip.trump_lead" );
        else
            CHECK( ( key == "tip.ace" ) == ( c.m_rank == doko::RankE::ACE ) );
    }
}

namespace
{

/** @brief The binomial coefficient as a floating number.
 *  @param[in] n from
 *  @param[in] k choose
 *  @return n over k, 0 when k is out of range
 */
double choose( int n, int k )
{
    if ( k < 0 || k > n )
        return 0.0;
    double c = 1.0;
    for ( int i = 1; i <= k; ++i )
        c = c * ( n - k + i ) / i;
    return c;
}

/** @brief A query for a first run: the own hand from codes, nothing played, full hands for the others.
 *  @param[in] nines with nines
 *  @param[in] own the own hand as codes
 *  @param[in] card the led card's code
 *  @return the query
 */
SuitRunQueryT freshQuery( bool nines, const char *own, const char *card )
{
    SuitRunQueryT q;
    q.m_rules.m_nines = nines;
    q.m_own           = doko::parseCards( own );
    const int size    = q.m_rules.handSize();
    q.m_handSizes     = { size, size, size };
    q.m_card          = *doko::parseCard( card );
    return q;
}

/** @brief The chance that each of three hands of h cards gets at least one of m cards among 3h unseen ones
 *         (inclusion and exclusion over the empty hands).
 *  @param[in] m the cards of the suit out
 *  @param[in] h the cards per hand
 *  @return the chance
 */
double allFollow( int m, int h )
{
    const double all = choose( 3 * h, m );
    return 1.0 - 3.0 * choose( 2 * h, m ) / all + 3.0 * choose( h, m ) / all;
}

} // namespace

/** @brief Test: K9's dealing gives the chances counted by hand: first runs with one to three cards of the suit,
 *         with and without nines, a second run, a void in another suit, a void in the suit. */
TEST_CASE( "a plain card goes through as often as the combinatorics say" )
{
    struct CaseT
    {
        bool        m_nines; ///< the deck
        const char *m_own;   ///< the own hand
        const char *m_card;  ///< the led card
        double      m_want;  ///< the chance counted by hand
    };
    // Without nines Kreuz has 6 cards and Herz 4; 30 cards unseen, 10 a hand. With nines 8 and 6; 36, 12 a hand.
    const CaseT cases[] = {
        { false, "CA HT HT CQ SQ HQ DQ CJ SJ DA", "CA", allFollow( 5, 10 ) },  // 67.9 %
        { false, "CA CK HT CQ SQ HQ DQ CJ SJ DA", "CA", allFollow( 4, 10 ) },  // 49.3 %
        { false, "CA CK CT CQ SQ HQ DQ CJ SJ DA", "CA", allFollow( 3, 10 ) },  // 24.6 %
        { false, "HA HT HT CQ SQ HQ DQ CJ SJ DA", "HA", allFollow( 3, 10 ) },  // Herz: 3 left, 24.6 %
        { false, "HA HK HT CQ SQ HQ DQ CJ SJ DA", "HA", 0.0 },                 // 2 Herz for three players
        { false, "CT HT HT CQ SQ HQ DQ CJ SJ DA", "CT", 0.0 },                 // both aces are out
        { true, "CA HT HT CQ SQ HQ DQ CJ SJ DA D9 DK", "CA", allFollow( 7, 12 ) }, // 87.6 %
        { true, "SA S9 HT CQ SQ HQ DQ CJ SJ DA D9 DK", "SA", allFollow( 6, 12 ) }, // 79.4 %
    };
    CHECK( allFollow( 5, 10 ) == doctest::Approx( 0.6789 ).epsilon( 0.001 ) );
    CHECK( allFollow( 4, 10 ) == doctest::Approx( 0.4926 ).epsilon( 0.001 ) );
    CHECK( allFollow( 7, 12 ) == doctest::Approx( 0.8759 ).epsilon( 0.001 ) );
    std::uint64_t seed = 1;
    for ( const CaseT &c : cases )
    {
        INFO( c.m_own << " lead " << c.m_card );
        const SuitRunQueryT q = freshQuery( c.m_nines, c.m_own, c.m_card );
        CHECK( suitRunExact( q ) == doctest::Approx( c.m_want ).epsilon( 1e-9 ) );
        const SuitRunT r = suitRunChance( q, 4000, seed++ );
        CHECK( r.m_deals == 4000 );
        CHECK( std::abs( r.m_chance - c.m_want ) < 0.025 ); // 4000 deals: a standard error under 0.008
    }

    // A second run with nines: Kreuz ran once (all followed), the player keeps the other ace; 3 Kreuz are left
    // among 33 cards, 11 a hand: they must lie one in each hand, (22/32) * (11/31).
    SuitRunQueryT second  = freshQuery( true, "CA HT HT CQ SQ HQ DQ CJ SJ DA DK", "CA" );
    second.m_played       = doko::parseCards( "C9 CA CK CT" );
    second.m_handSizes    = { 11, 11, 11 };
    const double wantTwo  = 22.0 / 32.0 * 11.0 / 31.0;
    CHECK( suitRunExact( second ) == doctest::Approx( wantTwo ).epsilon( 1e-9 ) );
    CHECK( std::abs( suitRunChance( second, 4000, 77 ).m_chance - wantTwo ) < 0.025 );

    // Left (seat 1) has shown no Herz: his ten cards come from the 26 others, among them the 5 Kreuz; the rest
    // is shared by the two others, ten each.
    SuitRunQueryT voidHerz = freshQuery( false, "CA HT HT CQ SQ HQ DQ CJ SJ DA", "CA" );
    voidHerz.m_voids[ 0 ][ 2 ] = true;
    double want = 0.0;
    for ( int k = 1; k <= 5; ++k )
    {
        const int    left = 5 - k;
        const double both = left == 0 ? 0.0 : 1.0 - 2.0 * choose( 20 - left, 10 ) / choose( 20, 10 );
        want += choose( 5, k ) * choose( 21, 10 - k ) / choose( 26, 10 ) * both;
    }
    // He has more room for Kreuz, but the two others hold all four Herz and so less: one of them is out of Kreuz
    // a little more often.
    CHECK( want < allFollow( 5, 10 ) );
    CHECK( suitRunExact( voidHerz ) == doctest::Approx( want ).epsilon( 1e-9 ) );
    CHECK( std::abs( suitRunChance( voidHerz, 4000, 78 ).m_chance - want ) < 0.025 );

    // Out of the suit itself: it is trumped.
    SuitRunQueryT voidKreuz = voidHerz;
    voidKreuz.m_voids[ 1 ][ 0 ] = true;
    CHECK( suitRunExact( voidKreuz ) == 0.0 );
    CHECK( suitRunChance( voidKreuz, 1000, 79 ).m_chance == 0.0 );

    // The same seed gives the same count.
    CHECK( suitRunChance( voidHerz, 500, 5 ).m_through == suitRunChance( voidHerz, 500, 5 ).m_through );
}

/** @brief Test: K9's tasks ask for the highest card still out, and B8's answer is the best of the rollout. */
TEST_CASE( "the tasks of K9 and B8" )
{
    for ( const bool nines : { false, true } )
    {
        doko::RulesT rules;
        rules.m_nines = nines;
        const LessonT *k9 = findLesson( "K9" );
        REQUIRE( k9 != nullptr );
        for ( int rung = 0; rung < static_cast<int>( k9->m_rungs.size() ); ++rung )
            for ( std::uint64_t seed = 1; seed <= 6; ++seed )
            {
                const TaskT task = makeTask( *k9, rung, false, rules, seed );
                REQUIRE( task.m_type == TaskTypeE::SUIT_RUN );
                const QuestionT &p = task.m_questions.back();
                CHECK( p.m_grade == GradeE::SET );
                CHECK( bitCount( p.m_answer ) <= 2 );
                CHECK( ( rung == 0 ) == ( task.m_questions.size() == 2 ) );
            }
        const LessonT *b8 = findLesson( "B8" );
        REQUIRE( b8 != nullptr );
        const TaskT task = makeTask( *b8, 0, false, rules, 3 );
        REQUIRE( task.m_questions.size() == 1 );
        CHECK( task.m_questions[ 0 ].m_choices.size() == 3 );
        CHECK( task.m_questions[ 0 ].m_explainArgs.size() == 9 );
    }
}

/** @brief Test: the error profile adds the reviewed games by reason, queues games and is saved and read again. */
TEST_CASE( "the error profile adds the reviewed games by reason, queues games and is saved and read again" )
{
    ProgressT   progress;
    GameReviewT review;
    ReviewMoveT fox;
    fox.m_reason = "review.fox";
    fox.m_loss   = 1.5;
    ReviewMoveT plain;
    plain.m_loss   = 0.25;
    review.m_moves = { fox, plain, fox };
    addReview( progress, review );
    addReview( progress, GameReviewT() );
    CHECK( progress.m_profileGames == 2 );
    CHECK( progress.m_profile[ "review.fox" ].m_count == 2 );
    CHECK( progress.m_profile[ "review.fox" ].m_loss == doctest::Approx( 3.0 ) );
    CHECK( progress.m_profile[ "other" ].m_count == 1 );
    const auto ranking = profileRanking( progress );
    REQUIRE( ranking.size() == 2 );
    CHECK( ranking[ 0 ].first == "review.fox" );

    for ( int i = 0; i < ProfilePendingMax + 3; ++i )
        queueReview( progress, "game " + std::to_string( i ) );
    REQUIRE( static_cast<int>( progress.m_profilePending.size() ) == ProfilePendingMax );
    CHECK( progress.m_profilePending.front() == "game 3" ); // the oldest dropped

    ProgressT back;
    REQUIRE( loadProgress( saveProgress( progress ), back ) );
    CHECK( back.m_profileGames == 2 );
    CHECK( back.m_profile[ "review.fox" ].m_count == 2 );
    CHECK( back.m_profile[ "review.fox" ].m_loss == doctest::Approx( 3.0 ) );
    CHECK( back.m_profile[ "other" ].m_loss == doctest::Approx( 0.25 ) );
    CHECK( back.m_profilePending == progress.m_profilePending );
    // A file of an older version has none of it.
    ProgressT old;
    REQUIRE( loadProgress( "{\"rating\": 1100}", old ) );
    CHECK( old.m_profile.empty() );
    CHECK( old.m_profileGames == 0 );
    CHECK( old.m_profilePending.empty() );
}

/** @brief Test: a finished game as it stood at a moment. */
TEST_CASE( "a finished game as it stood at a moment" )
{
    doko::Rng                                                     rng( 5 );
    const std::array<std::vector<doko::Card>, doko::PlayerCount> hands = doko::dealHands( doko::RulesT(), rng );
    doko::Game                                                    game( doko::RulesT(), hands, 0 );
    doko::Rng                                                     bots( 9 );
    while ( !game.isOver() )
        game.play( doko::botCard( game, doko::BotStyleT(), bots ) );
    const doko::Game start = gameAt( game, 0 );
    CHECK( start.trickIndex() == 0 );
    CHECK( start.hand( 0 ) == hands[ 0 ] );
    const doko::Game later = gameAt( game, 13 );
    CHECK( later.trickIndex() == 3 );
    CHECK( later.current().m_played == 1 );
    CHECK( later.current().m_cards[ 0 ] == game.tricks()[ 3 ].m_cards[ 0 ] );
    const doko::Game end = gameAt( game, 1000 );
    CHECK( end.isOver() );
}
