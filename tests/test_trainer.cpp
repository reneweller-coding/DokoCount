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
                        if ( q.m_kind == AnswerE::CHOICE )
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
