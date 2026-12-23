/** @file test_trainer.cpp
 *  @brief Tests of the trainer: tasks, mistakes, difficulty, tests, repetition, progress file, simulated learners.
 *  @author DokoCount
 */
#include "doctest.h"

#include "trainer_core/Analysis.h"
#include "trainer_core/Course.h"
#include "trainer_core/Explain.h"
#include "trainer_core/Play.h"

#include "doko_core/Bot.h"
#include "trainer_core/Simulation.h"
#include "trainer_core/SuitRun.h"
#include "trainer_core/HandAdvice.h"

#include "doko_core/Strong.h"

#include <algorithm>

#include <numeric>
#include <optional>
#include <set>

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

namespace
{

constexpr int SlowParts = 8; ///< the slow tests run in this many parts at once (CMakeLists.txt runs each as a test)

/** @brief Every lesson makes tasks whose answers fit their steps, the same from the same seed.
 *  @param[in] part the lessons whose place modulo SlowParts is this
 */
void checkLessonTasks( int part )
{
    for ( const bool nines : { false, true } )
    {
        doko::RulesT rules;
        rules.m_nines = nines;
        int place = 0;
        for ( const LessonT &lesson : lessons() )
        {
            if ( place++ % SlowParts != part )
                continue;
            // The rollouts and the strong bot's counts take a while: fewer seeds there.
            const bool          slow  = lesson.m_type == TaskTypeE::HAND_JUDGE || lesson.m_type == TaskTypeE::CARD_PLAY;
            // S7 is the slowest by far and has its own test: one seed here.
            const std::uint64_t seeds = lesson.m_id == "S7" ? 1u : slow ? 4u : 30u;
            for ( int rung = 0; rung < static_cast<int>( lesson.m_rungs.size() ); ++rung )
                for ( std::uint64_t seed = 1; seed <= seeds; ++seed )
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
}

} // namespace

/** @brief Test: every lesson makes tasks whose answers fit their steps, the same from the same seed, part 1. */
TEST_CASE( "every lesson makes tasks whose answers fit their steps [slow1]" )
{
    checkLessonTasks( 0 );
}

/** @brief Test: the same, part 2. */
TEST_CASE( "every lesson makes tasks whose answers fit their steps [slow2]" )
{
    checkLessonTasks( 1 );
}

/** @brief Test: the same, part 3. */
TEST_CASE( "every lesson makes tasks whose answers fit their steps [slow3]" )
{
    checkLessonTasks( 2 );
}

/** @brief Test: the same, part 4. */
TEST_CASE( "every lesson makes tasks whose answers fit their steps [slow4]" )
{
    checkLessonTasks( 3 );
}

/** @brief Test: the same, part 5. */
TEST_CASE( "every lesson makes tasks whose answers fit their steps [slow5]" )
{
    checkLessonTasks( 4 );
}

/** @brief Test: the same, part 6. */
TEST_CASE( "every lesson makes tasks whose answers fit their steps [slow6]" )
{
    checkLessonTasks( 5 );
}

/** @brief Test: the same, part 7. */
TEST_CASE( "every lesson makes tasks whose answers fit their steps [slow7]" )
{
    checkLessonTasks( 6 );
}

/** @brief Test: the same, part 8. */
TEST_CASE( "every lesson makes tasks whose answers fit their steps [slow8]" )
{
    checkLessonTasks( 7 );
}

/** @brief Test: A11's talk fits its tricks: known lines from three different characters, none twice, questions only at
 *         the higher stages, and the sum asked for is not touched by it. */
TEST_CASE( "the talk of A11 fits its tricks" )
{
    const LessonT *a11 = findLesson( "A11" );
    REQUIRE( a11 != nullptr );
    for ( int rung = 0; rung < static_cast<int>( a11->m_rungs.size() ); ++rung )
        for ( std::uint64_t seed = 1; seed <= 40; ++seed )
        {
            const TaskT task  = makeTask( *a11, rung, false, doko::RulesT(), seed );
            const int   level = a11->m_rungs[ rung ].m_talk;
            REQUIRE( task.m_talk.size() >= 2 );
            std::array<int, 4>                    who = { -1, -1, -1, -1 };
            std::set<std::pair<int, std::string>> said;
            int                                   before = -1;
            for ( const TalkT &talk : task.m_talk )
            {
                CHECK( talk.m_step > before );
                before = talk.m_step;
                REQUIRE( talk.m_step < static_cast<int>( task.m_steps.size() ) );
                REQUIRE( ( talk.m_seat >= 1 && talk.m_seat <= 3 ) );
                CHECK( ( who[ talk.m_seat ] == -1 || who[ talk.m_seat ] == talk.m_who ) );
                who[ talk.m_seat ] = talk.m_who;
                CHECK( said.insert( { talk.m_who, talk.m_line } ).second );
                CHECK( talk.m_asks == ( talk.m_line[ 0 ] == 'q' ) );
                CHECK( ( level >= 3 || !talk.m_asks ) );
                CHECK( ( level >= 2 || talk.m_line[ 0 ] == 'p' ) );
            }
            CHECK( ( who[ 1 ] < 0 || ( who[ 1 ] != who[ 2 ] && who[ 1 ] != who[ 3 ] ) ) );
            int sum = 0;
            for ( const StepT &s : task.m_steps )
                sum += s.m_counted ? doko::points( s.m_cards ) : 0;
            CHECK( task.m_questions.back().m_answer == sum );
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

namespace
{

/** @brief A good simulated learner masters every lesson on its own.
 *  @param[in] part the lessons whose place in the course modulo SlowParts is this
 */
void checkMastery( int part )
{
    LearnerProfileT good;
    good.m_value   = 0.95;
    good.m_pattern = 0.92;
    good.m_memory  = 0.95;
    good.m_side    = 0.95;
    good.m_deck    = 0.93;
    good.m_learn   = 0.05;
    good.m_speed   = 0.5;
    int place = 0;
    for ( const std::string &id : courseOrder() )
    {
        if ( place++ % SlowParts != part )
            continue;
        const SimReportT r = simulateCourse( good, 5, doko::RulesT(), 30, 20, { id } );
        INFO( id );
        CHECK( r.m_masteredDay.at( id ) >= 0 );
    }
}

} // namespace

/** @brief Test: a good simulated learner masters every lesson on its own, part 1. */
TEST_CASE( "a good simulated learner masters every lesson on its own [slow1]" )
{
    checkMastery( 0 );
}

/** @brief Test: the same, part 2. */
TEST_CASE( "a good simulated learner masters every lesson on its own [slow2]" )
{
    checkMastery( 1 );
}

/** @brief Test: the same, part 3. */
TEST_CASE( "a good simulated learner masters every lesson on its own [slow3]" )
{
    checkMastery( 2 );
}

/** @brief Test: the same, part 4. */
TEST_CASE( "a good simulated learner masters every lesson on its own [slow4]" )
{
    checkMastery( 3 );
}

/** @brief Test: the same, part 5. */
TEST_CASE( "a good simulated learner masters every lesson on its own [slow5]" )
{
    checkMastery( 4 );
}

/** @brief Test: the same, part 6. */
TEST_CASE( "a good simulated learner masters every lesson on its own [slow6]" )
{
    checkMastery( 5 );
}

/** @brief Test: the same, part 7. */
TEST_CASE( "a good simulated learner masters every lesson on its own [slow7]" )
{
    checkMastery( 6 );
}

/** @brief Test: the same, part 8. */
TEST_CASE( "a good simulated learner masters every lesson on its own [slow8]" )
{
    checkMastery( 7 );
}

/** @brief Test: a played game: the other party's points are read from the game. */
TEST_CASE( "play tasks get their answers from the game" )
{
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

namespace
{

/** @brief A number written with a decimal comma and maybe a sign ("+0,7", "-3", "0,0").
 *  @param[in] text the text
 *  @return the number
 */
double number( std::string text )
{
    std::replace( text.begin(), text.end(), ',', '.' );
    return std::atof( text.c_str() );
}

/** @brief The cards of a choice question that count as right.
 *  @param[in] q the question
 *  @return their codes
 */
std::vector<std::string> rightChoices( const QuestionT &q )
{
    std::vector<std::string> out;
    for ( size_t i = 0; i < q.m_choices.size(); ++i )
        if ( q.m_grade == GradeE::SET ? ( ( q.m_answer >> i ) & 1 ) != 0 : static_cast<int>( i ) == q.m_answer )
            out.push_back( q.m_choices[ i ] );
    return out;
}

} // namespace

/** @brief Test: S1's principles fit the cards: a smeared card is full and goes to the partner, a Lusche is the
 *         smallest, the right card is ahead of the wrong one in the strong bot's averages. */
TEST_CASE( "the tasks of S1: schmieren oder sparen" )
{
    const LessonT *s1 = findLesson( "S1" );
    REQUIRE( s1 != nullptr );
    int smear = 0;
    for ( int rung = 0; rung < static_cast<int>( s1->m_rungs.size() ); ++rung )
        for ( std::uint64_t seed = 1; seed <= 6; ++seed )
        {
            const TaskT task = makeTask( *s1, rung, false, doko::RulesT(), seed );
            INFO( "rung " << rung << " seed " << seed );
            REQUIRE( task.m_type == TaskTypeE::CARD_PLAY );
            REQUIRE( task.m_steps.size() == 2 );
            const StepT     &sit = task.m_steps[ 1 ];
            const QuestionT &q   = task.m_questions.at( 0 );
            CHECK( sit.m_view.m_shown );
            CHECK( q.m_afterStep == 1 );
            CHECK( sit.m_cards.size() == q.m_choices.size() );
            CHECK( q.m_choices.size() >= 2 );
            CHECK( bitCount( q.m_grade == GradeE::SET ? q.m_answer : 1 ) <= 2 );
            // The seat that plays last at the first rungs is seat 0: three cards lie in the trick.
            if ( rung <= 1 )
                CHECK( sit.m_view.m_trick.size() == 3 );
            if ( rung == 2 )
                CHECK( sit.m_view.m_trick.size() < 3 );
            const std::vector<std::string> right = rightChoices( q );
            REQUIRE_FALSE( right.empty() );
            CHECK( right.size() < q.m_choices.size() );
            const doko::Card best = *doko::parseCard( q.m_explainArgs[ 0 ].substr( 5 ) );
            CHECK( std::find( right.begin(), right.end(), doko::code( best ) ) != right.end() );
            // The right card's utility (game points times 40 plus Augen) is ahead of the wrong one's.
            const double r = number( q.m_explainArgs[ 2 ] ) * 40.0 + number( q.m_explainArgs[ 1 ] );
            const double w = number( q.m_explainArgs[ 5 ] ) * 40.0 + number( q.m_explainArgs[ 4 ] );
            CHECK( r >= w );
            CHECK( q.m_explain != "why.s1.other" );
            const int ahead = std::atoi( q.m_explainArgs[ 6 ].substr( 5 ).c_str() );
            if ( q.m_explain == "why.s1.smear" )
            {
                ++smear;
                CHECK( doko::points( best ) >= 10 );
                CHECK( task.m_parties[ ahead ] == task.m_parties[ 0 ] );
            }
            if ( q.m_explain == "why.s1.lusche" )
            {
                CHECK( task.m_parties[ ahead ] != task.m_parties[ 0 ] );
                for ( const std::string &c : q.m_choices )
                    CHECK( doko::points( best ) <= doko::points( *doko::parseCard( c ) ) );
            }
        }
    CHECK( smear > 0 );
}

/** @brief Test: the strong bot's judgement of S1 is steady: where the best card is ahead by the lesson's margin,
 *         a second count with other deals finds it about as good. */
TEST_CASE( "S1's truth is steady between two counts" )
{
    doko::StrongOptionsT options;
    options.m_exactTricks = 2;
    int asked = 0, steady = 0;
    for ( std::uint64_t seed = 1; seed <= 60; ++seed )
    {
        const doko::Game full = doko::playBotGame( doko::RulesT(), seed );
        if ( full.contract() != doko::ContractE::NORMAL || full.swinesSeat() >= 0 )
            continue;
        // The first clear moment from the fourth trick on in which seat 0 plays last.
        for ( int k = 3; k + 2 < static_cast<int>( full.tricks().size() ); ++k )
        {
            if ( full.tricks()[ k ].m_leader != 1 )
                continue;
            doko::Game game( full.rules(), { full.dealt( 0 ), full.dealt( 1 ), full.dealt( 2 ), full.dealt( 3 ) },
                             full.tricks()[ 0 ].m_leader );
            for ( int t = 0; t < k; ++t )
                for ( const doko::Card &c : full.tricks()[ t ].m_cards )
                    game.play( c );
            for ( int i = 0; i < 3; ++i )
                game.play( full.tricks()[ k ].m_cards[ i ] );
            const auto a = doko::evaluateCards( game, 300, 11, options );
            if ( a.size() < 2 || a[ 0 ].m_value - a[ 1 ].m_value < 10.0 )
                continue;
            const auto b = doko::evaluateCards( game, 300, 99, options );
            ++asked;
            for ( const doko::CardValueT &v : b )
                if ( v.m_card == a[ 0 ].m_card && v.m_value >= b[ 0 ].m_value - 3.0 )
                    ++steady;
            break;
        }
    }
    MESSAGE( "S1: the best card stayed within 3 of the best in " << steady << " of " << asked << " moments" );
    CHECK( asked >= 5 );
    CHECK( steady >= asked - 1 );
}

/** @brief Test: the hand advice counts the pattern, knows a wedding, is the same from the same seed, finds a solo in a
 *         hand of ten trumps and none in a weak hand. */
TEST_CASE( "the advice on a hand from the real table" )
{
    const doko::RulesT rules;
    // Kreuz-Dame, both Dullen, Pik- and Herz-Dame, Karo-Bube; three plain aces, a Karo-König: Re, no suit missing.
    const std::vector<doko::Card> hand = doko::parseCards( "CQ HT HT SQ HQ DJ CA SA HA DK" );
    const HandAdviceT             a    = adviseHand( rules, hand, 0, 60, 7 );
    CHECK( a.m_trumps == 7 );
    CHECK( a.m_high == 4 );
    CHECK( a.m_aces == 3 );
    CHECK( a.m_missing == 0 );
    CHECK_FALSE( a.m_wedding );
    CHECK( adviseHand( rules, hand, 0, 60, 7 ).m_evCall == a.m_evCall );

    const HandAdviceT strong = adviseHand( rules, doko::parseCards( "HT HT CQ SQ SQ HQ HQ DQ DQ CJ" ), 0, 60, 3 );
    CHECK( strong.m_wedding == false );
    REQUIRE( strong.m_hasSolo );
    CHECK( strong.m_evSolo > strong.m_evPass );

    const HandAdviceT weak = adviseHand( rules, doko::parseCards( "CK CK ST SK HK HK DJ DK DT CT" ), 1, 60, 3 );
    CHECK_FALSE( weak.m_hasSolo );

    const std::vector<doko::Card> both = doko::parseCards( "CQ CQ CK CA SJ SQ ST HA DJ DT" );
    const HandAdviceT             w    = adviseHand( rules, both, 2, 60, 5 );
    CHECK( w.m_wedding );
    // With a middling hand the announced wedding beats playing alone (scored threefold, TSR 4.4.5, 7.2.4).
    CHECK( w.m_evPass > w.m_evNo90 );
    CHECK( rolloutWedding( rules, both, 2, true, 40, 9 ) == rolloutWedding( rules, both, 2, true, 40, 9 ) );
}

/** @brief Test: S7 asks the three parts of a wedding: the choice with both Kreuz-Damen (the best of the averages), the
 *         Hochzeiter's lead to the first trick, a possible partner's card while the wedding is open. */
TEST_CASE( "the tasks of S7" )
{
    const LessonT *s7 = findLesson( "S7" );
    REQUIRE( s7 != nullptr );
    for ( int rung = 0; rung < 3; ++rung )
        for ( std::uint64_t seed = 1; seed <= 4; ++seed )
        {
            const TaskT task = makeTask( *s7, rung, false, doko::RulesT(), seed );
            INFO( "rung " << rung << " seed " << seed );
            const QuestionT &q = task.m_questions.at( 0 );
            if ( rung == 0 )
            {
                REQUIRE( q.m_choices.size() == 3 );
                CHECK( std::count( task.m_hand.begin(), task.m_hand.end(),
                                   doko::Card{ doko::SuitE::CLUBS, doko::RankE::QUEEN } ) == 2 );
                double best = -1e9;
                int    at   = 0;
                for ( int i = 0; i < 3; ++i )
                    if ( q.m_explainArgs[ i ] != "–" && number( q.m_explainArgs[ i ] ) > best )
                    {
                        best = number( q.m_explainArgs[ i ] );
                        at   = i;
                    }
                const std::vector<std::string> right = rightChoices( q );
                CHECK( std::find( right.begin(), right.end(), q.m_choices[ at ] ) != right.end() );
                continue;
            }
            REQUIRE( task.m_steps.size() == 2 );
            const StepT &sit = task.m_steps[ 1 ];
            CHECK( sit.m_view.m_wedding >= 0 );
            CHECK( rightChoices( q ).size() < q.m_choices.size() );
            if ( rung == 1 )
            {
                CHECK( sit.m_view.m_wedding == 0 );
                CHECK( sit.m_view.m_trick.empty() );
            }
            else
            {
                CHECK( sit.m_view.m_wedding > 0 );
                CHECK_FALSE( sit.m_view.m_trick.empty() );
            }
        }
}

/** @brief Test: B9 asks after one to three tricks, offers nothing plus only announcements still allowed (TSR 6.2.2,
 *         6.3.4), and its answer is the best of the averages; „nichts“ and an announcement both come up. */
TEST_CASE( "the tasks of B9" )
{
    const LessonT *b9 = findLesson( "B9" );
    REQUIRE( b9 != nullptr );
    int none = 0, call = 0;
    for ( int rung = 0; rung < static_cast<int>( b9->m_rungs.size() ); ++rung )
        for ( std::uint64_t seed = 1; seed <= 4; ++seed )
        {
            const TaskT task = makeTask( *b9, rung, false, doko::RulesT(), seed );
            INFO( "rung " << rung << " seed " << seed );
            const int tricks = static_cast<int>( task.m_steps.size() ) - 1;
            CHECK( tricks >= 1 );
            CHECK( tricks <= b9->m_rungs[ rung ].m_length );
            CHECK_FALSE( task.m_partiesShown );
            const QuestionT &q = task.m_questions.at( 0 );
            REQUIRE( q.m_choices.size() >= 2 );
            CHECK( q.m_choices[ 0 ] == "ann.none" );
            // Without nines (hands of 10): Re or Kontra up to 9 cards in the hand, keine 90 up to 8, keine 60 up to 7.
            const int hand = 10 - tricks;
            for ( const std::string &c : q.m_choices )
            {
                if ( c == "b9.no90" )
                    CHECK( hand >= 8 );
                if ( c == "b9.no60" )
                    CHECK( hand >= 7 );
                if ( c == "ann.re" || c == "ann.kontra" )
                    CHECK( hand >= 8 ); // 9, or one less as a reply (TSR 6.4.4)
            }
            // The averages: {0} nothing, {2} Re/Kontra, {3} keine 90, {4} keine 60.
            double best = -1e9;
            for ( const int at : { 0, 2, 3, 4 } )
                if ( q.m_explainArgs[ at ] != "–" )
                    best = std::max( best, number( q.m_explainArgs[ at ] ) );
            const std::vector<std::string> right = rightChoices( q );
            ( std::find( right.begin(), right.end(), "ann.none" ) != right.end() ? none : call ) += 1;
            if ( std::find( right.begin(), right.end(), "ann.none" ) != right.end() )
                CHECK( number( q.m_explainArgs[ 0 ] ) >= best - 0.15 );
        }
    CHECK( none > 0 );
    CHECK( call > 0 );
}

/** @brief Test: S4 asks on lead in normal games, S5 against a bot's solo, S6 when the player cannot follow; a principle
 *         explains the answer, the right card is ahead of the wrong one, and an ace answer in S4 has a good chance to
 *         go through. */
TEST_CASE( "the tasks of S4, S5 and S6" )
{
    for ( const char *id : { "S4", "S5", "S6" } )
    {
        const LessonT *lesson = findLesson( id );
        REQUIRE( lesson != nullptr );
        int other = 0, asked = 0;
        for ( int rung = 0; rung < static_cast<int>( lesson->m_rungs.size() ); ++rung )
            for ( std::uint64_t seed = 1; seed <= 5; ++seed )
            {
                const TaskT task = makeTask( *lesson, rung, false, doko::RulesT(), seed );
                INFO( id << " rung " << rung << " seed " << seed );
                REQUIRE( task.m_steps.size() == 2 );
                const StepT     &sit = task.m_steps[ 1 ];
                const QuestionT &q   = task.m_questions.at( 0 );
                CHECK( sit.m_cards.size() == q.m_choices.size() );
                CHECK( rightChoices( q ).size() < q.m_choices.size() );
                const bool solo    = std::string( id ) == "S5";
                const bool discard = std::string( id ) == "S6";
                CHECK( ( sit.m_view.m_solo > 0 ) == solo );
                if ( discard )
                {
                    // Something lies in the trick, and the player throws a plain card or keeps from trumping.
                    REQUIRE_FALSE( sit.m_view.m_trick.empty() );
                    if ( q.m_explain != "why.s6.other" )
                        CHECK_FALSE( doko::isTrump( *doko::parseCard( q.m_explainArgs[ 0 ].substr( 5 ) ),
                                                    doko::GameTypeE::NORMAL ) );
                }
                else if ( !solo || rung == 1 )
                    CHECK( sit.m_view.m_trick.empty() );
                if ( solo && rung == 0 )
                    CHECK_FALSE( sit.m_view.m_trick.empty() );
                const double r = number( q.m_explainArgs[ 2 ] ) * 40.0 + number( q.m_explainArgs[ 1 ] );
                const double w = number( q.m_explainArgs[ 5 ] ) * 40.0 + number( q.m_explainArgs[ 4 ] );
                CHECK( r >= w );
                if ( q.m_explain == "why.s4.ace" )
                    CHECK( std::atoi( q.m_explainArgs[ 7 ].c_str() ) >= 50 );
                ++asked;
                other += q.m_explain.find( ".other" ) != std::string::npos ? 1 : 0;
            }
        // Only when no explained moment was found at all (rare) does the fallback ask an unexplained one.
        CHECK( other * 5 <= asked );
    }
}

/** @brief Test: S2's right card brings more game points than the wrong one, solved exactly; S3's answer is the best
 *         of its averages, and both „kein Solo“ and a solo come up. */
TEST_CASE( "the tasks of S2 and S3" )
{
    const LessonT *s2 = findLesson( "S2" );
    REQUIRE( s2 != nullptr );
    for ( int rung = 0; rung < static_cast<int>( s2->m_rungs.size() ); ++rung )
        for ( std::uint64_t seed = 1; seed <= 5; ++seed )
        {
            const TaskT task = makeTask( *s2, rung, false, doko::RulesT(), seed );
            INFO( "rung " << rung << " seed " << seed );
            REQUIRE( task.m_steps.size() == 1 );
            const QuestionT &q    = task.m_questions.at( 0 );
            const StepT     &sit  = task.m_steps[ 0 ];
            const bool       open = !s2->m_rungs[ rung ].m_estimate;
            CHECK( rightChoices( q ).size() < q.m_choices.size() );
            // Open: every other hand shown; hidden: the cards still out, as many as the others hold.
            int others = 0;
            for ( int p = 1; p < doko::PlayerCount; ++p )
                others += static_cast<int>( sit.m_view.m_hands[ p ].size() );
            CHECK( ( open ? others : static_cast<int>( sit.m_view.m_pool.size() ) ) > 0 );
            CHECK( ( open ? sit.m_view.m_pool.size() : static_cast<size_t>( others ) ) == 0 );
            if ( open )
                CHECK( std::atoi( q.m_explainArgs[ 3 ].c_str() ) > std::atoi( q.m_explainArgs[ 6 ].c_str() ) );
            else
                CHECK( number( q.m_explainArgs[ 2 ] ) >= number( q.m_explainArgs[ 5 ] ) );
        }

    const LessonT *s3 = findLesson( "S3" );
    REQUIRE( s3 != nullptr );
    int none = 0, solo = 0;
    for ( std::uint64_t seed = 1; seed <= 8; ++seed )
    {
        const TaskT      task = makeTask( *s3, 2, false, doko::RulesT(), seed );
        const QuestionT &q    = task.m_questions.at( 0 );
        REQUIRE( q.m_choices.size() == 5 );
        // The averages per answer are {0}, {1}, {2}, {4}, {5}; "–" for one not played out.
        const int at[]  = { 0, 1, 2, 4, 5 };
        double    top   = -1e9;
        int       which = -1;
        for ( int i = 0; i < 5; ++i )
            if ( q.m_explainArgs[ at[ i ] ] != "–" && number( q.m_explainArgs[ at[ i ] ] ) > top )
            {
                top   = number( q.m_explainArgs[ at[ i ] ] );
                which = i;
            }
        CHECK( q.m_answer == which );
        ( q.m_answer == 0 ? none : solo ) += 1;
    }
    CHECK( none > 0 );
    CHECK( solo > 0 );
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

/** @brief Test: the Bilanz gegen die Figuren: counted per character, saved and loaded, old files without it. */
TEST_CASE( "the Bilanz gegen die Figuren counts and keeps the games per character" )
{
    ProgressT  progress;
    doko::Rng  rng( 11 );
    doko::Game game( progress.m_rules, doko::dealHands( progress.m_rules, rng ), 0 );
    countCharacters( progress, game, { -1, 0, 1, 2 } ); // not over: nothing counted
    CHECK( progress.m_characters.empty() );
    while ( !game.isOver() )
        REQUIRE( game.play( game.legal().front() ) );
    countCharacters( progress, game, { -1, 0, 1, 2 } );
    countCharacters( progress, game, { -1, 3, 1, 2 } );
    const doko::ScoreT score = game.score();
    const doko::PartyE own   = game.partyOf( 0 );
    const bool         won   = score.m_winner && *score.m_winner == own;
    const bool         lost  = score.m_winner && *score.m_winner != own;
    CHECK( progress.m_characters.size() == 4 );
    CHECK( progress.m_characters[ "anton" ].m_games == 2 ); // index 1 in seat 2 both times
    CHECK( progress.m_characters[ doko::character( 0 ).m_id ].m_games == 1 );
    int together = 0;
    for ( int p = 1; p < doko::PlayerCount; ++p )
    {
        const CharacterStatsT &c    = progress.m_characters[ doko::character( p - 1 ).m_id ];
        const bool             mate = game.partyOf( p ) == own;
        CHECK( c.m_together == ( mate ? c.m_games : 0 ) );
        CHECK( c.m_wonTogether == ( mate && won ? c.m_together : 0 ) );
        CHECK( c.m_against == c.m_games - c.m_together );
        CHECK( c.m_wonAgainst == ( !mate && won ? c.m_against : 0 ) );
        CHECK( c.m_lostAgainst == ( !mate && lost ? c.m_against : 0 ) );
        CHECK( c.m_score == c.m_games * score.m_playerScores[ 0 ] );
        together += mate ? 1 : 0;
    }
    CHECK( together <= 2 );
    ProgressT back;
    REQUIRE( loadProgress( saveProgress( progress ), back ) );
    REQUIRE( back.m_characters.size() == progress.m_characters.size() );
    for ( const auto &[ id, c ] : progress.m_characters )
    {
        const CharacterStatsT &b = back.m_characters[ id ];
        CHECK( b.m_games == c.m_games );
        CHECK( b.m_together == c.m_together );
        CHECK( b.m_wonTogether == c.m_wonTogether );
        CHECK( b.m_against == c.m_against );
        CHECK( b.m_wonAgainst == c.m_wonAgainst );
        CHECK( b.m_lostAgainst == c.m_lostAgainst );
        CHECK( b.m_score == c.m_score );
    }
    // A profile from before the Bilanz loads, with none.
    ProgressT old;
    REQUIRE( loadProgress( R"({ "rating": 1050, "gameStats": { "n0 d1 s2 p1 L3": [ 3, 1, 2, 300 ] } })", old ) );
    CHECK( old.m_characters.empty() );
    CHECK( old.m_gameStats[ "n0 d1 s2 p1 L3" ].m_games == 3 );
}

/** @brief Test: the tip's explanation: one card, cards alike, a small lead, a principle, unknown parties. */
TEST_CASE( "the tip explains the best card with a lesson's principle" )
{
    const doko::RulesT rules;
    for ( std::uint64_t seed = 1; seed < 40; ++seed )
    {
        doko::Rng        rng( seed );
        const doko::Game game( rules, doko::dealHands( rules, rng ), 0 );
        // A trump that is not the Fuchs and a plain card that is no ace (a led ace has its own principle).
        std::optional<doko::Card> trump, plain;
        const doko::Card          fox = { doko::SuitE::DIAMONDS, doko::RankE::ACE };
        for ( const doko::Card &c : game.hand( 0 ) )
        {
            if ( doko::isTrump( c, game.type() ) && c != fox )
                trump = c;
            if ( !doko::isTrump( c, game.type() ) && c.m_rank != doko::RankE::ACE )
                plain = c;
        }
        if ( !trump || !plain || game.contract() != doko::ContractE::NORMAL )
            continue;
        auto value = []( doko::Card c, double utility, double score )
        {
            doko::CardValueT v;
            v.m_card  = c;
            v.m_value = utility;
            v.m_score = score;
            return v;
        };
        CHECK( explainChoice( game, 0, { value( *trump, 100.0, 1.0 ) } ).m_key == "tip.why.only" );
        CHECK( explainChoice( game, 0, { value( *trump, 100.0, 1.0 ), value( *plain, 98.0, 1.0 ) } ).m_key ==
               "tip.why.equal" );
        CHECK( explainChoice( game, 0, { value( *trump, 100.0, 1.0 ), value( *plain, 95.0, 0.9 ) } ).m_key ==
               "tip.why.none" );
        const ExplainT e = explainChoice( game, 0, { value( *trump, 100.0, 1.0 ), value( *plain, 70.0, 0.4 ) } );
        CHECK( e.m_key == "tip.why.s4.trump" );
        CHECK( e.m_best == *trump );
        CHECK( e.m_next == *plain );
        CHECK( e.m_second == *plain );
        CHECK( e.m_lead == doctest::Approx( 0.6 ) );

        // Seat 1 leads and nobody shows a Kreuz-Dame: whose the trick is, seat 0 cannot know; no principle.
        doko::Game later( rules, doko::dealHands( rules, rng ), 1 );
        bool       shown = false;
        while ( later.toPlay() != 0 )
        {
            const doko::Card c = later.legal().front();
            shown              = shown || ( c.m_suit == doko::SuitE::CLUBS && c.m_rank == doko::RankE::QUEEN );
            REQUIRE( later.play( c ) );
        }
        const std::vector<doko::Card> legal = later.legal();
        if ( shown || later.contract() != doko::ContractE::NORMAL || legal.size() < 2 || legal[ 0 ] == legal[ 1 ] )
            continue;
        CHECK( explainChoice( later, 0, { value( legal[ 0 ], 100.0, 1.0 ), value( legal[ 1 ], 60.0, 0.0 ) } ).m_key ==
               "tip.why.none" );
    }
}

/** @brief Test: in a stille Hochzeit no special points count (TSR 7.2.4), so the tip does not give keeping the
 *         Fuchs (a special point) as the reason. */
TEST_CASE( "the tip names no special point in a stille Hochzeit" )
{
    const doko::RulesT rules;
    const doko::Card   fox   = { doko::SuitE::DIAMONDS, doko::RankE::ACE };
    const doko::Card   queen = { doko::SuitE::CLUBS, doko::RankE::QUEEN };
    int                found = 0;
    for ( std::uint64_t seed = 1; seed < 400; ++seed )
    {
        doko::Rng  rng( seed );
        const auto hands = doko::dealHands( rules, rng );
        if ( std::count( hands[ 0 ].begin(), hands[ 0 ].end(), queen ) != 2 ||
             std::count( hands[ 0 ].begin(), hands[ 0 ].end(), fox ) < 1 )
            continue;
        // Seat 0 holds both Kreuz-Damen and a Fuchs; seat 1 leads.
        doko::Game silent( rules, hands, 1, true );
        REQUIRE( silent.contract() == doko::ContractE::SILENT_WEDDING );
        while ( silent.toPlay() != 0 )
            REQUIRE( silent.play( silent.legal().front() ) );
        const doko::Card              top = silent.current().m_cards[ 0 ];
        const std::vector<doko::Card> legal = silent.legal();
        std::optional<doko::Card>     low;
        for ( const doko::Card &c : legal )
            if ( c != fox && !doko::beats( c, top, silent.type(), rules ) && doko::points( c ) < 10 )
                low = c;
        if ( !low || std::find( legal.begin(), legal.end(), fox ) == legal.end() ||
             doko::beats( fox, top, silent.type(), rules ) )
            continue;
        auto value = []( doko::Card c, double utility, double score )
        {
            doko::CardValueT v;
            v.m_card  = c;
            v.m_value = utility;
            v.m_score = score;
            return v;
        };
        const ExplainT e = explainChoice( silent, 0, { value( *low, 100.0, 1.0 ), value( fox, 60.0, 0.2 ) } );
        CHECK( e.m_key.find( "fox" ) == std::string::npos );
        CHECK( e.m_key.find( "doppelkopf" ) == std::string::npos );
        CHECK( e.m_key.find( "karlchen" ) == std::string::npos );
        ++found;
    }
    CHECK( found > 0 );
}

namespace
{

/** @brief A finished free game of a round, all four seats played by the simple bot.
 *  @param[in] seed the deal and the bots' choices come from it
 *  @return the round, its game over
 */
doko::Round playedRound( std::uint64_t seed )
{
    doko::Round round;
    round.m_level = 1;
    round.deal( doko::RulesT(), seed );
    round.begin( doko::ReserveE::HEALTHY, doko::GameTypeE::NORMAL, seed + 1 );
    while ( !round.m_game->isOver() )
        round.botStep( seed++ );
    round.finish();
    return round;
}

/** @brief A costly card of seat 0 made up for a finished game: the first moment at which he had three different
 *         cards to choose from; the first other card counts as the best, the second as nearly as good.
 *  @param[in] game the finished game
 *  @param[in] loss what the card is said to have cost
 *  @return the move, or nothing when the game has no such moment
 */
std::optional<ReviewMoveT> madeUpMove( const doko::Game &game, double loss )
{
    const int cards = static_cast<int>( game.tricks().size() ) * doko::PlayerCount;
    for ( int at = 0; at < cards; ++at )
    {
        const doko::Game moment = gameAt( game, at );
        if ( moment.toPlay() != 0 )
            continue;
        const doko::Card        played = game.tricks()[ at / doko::PlayerCount ].m_cards[ at % doko::PlayerCount ];
        std::vector<doko::Card> others;
        for ( const doko::Card &c : moment.legal() )
            if ( c != played && std::find( others.begin(), others.end(), c ) == others.end() )
                others.push_back( c );
        if ( others.size() < 2 )
            continue;
        ReviewMoveT m;
        m.m_trick    = at / doko::PlayerCount;
        m.m_card     = at;
        m.m_played   = played;
        m.m_best     = others[ 0 ];
        m.m_alsoGood = { others[ 1 ] };
        m.m_loss     = loss;
        return m;
    }
    return std::nullopt;
}

} // namespace

/** @brief Test: the look back takes the last two weeks and the two weeks four weeks earlier, no day twice, and is
 *         saved and read again; a state never noted stays unknown. */
TEST_CASE( "the look back compares two weeks with two weeks" )
{
    ProgressT p;
    const int today = 20810;
    CHECK( lookBack( p, today ).m_then.m_rating == -1 );
    p.m_countDays[ today ]      = { 10, 9, 4, 3 };
    p.m_countDays[ today - 13 ] = { 10, 8, 0, 0 };
    p.m_countDays[ today - 14 ] = { 100, 0, 0, 0 }; // between the two
    p.m_countDays[ today - 28 ] = { 5, 2, 2, 1 };
    p.m_countDays[ today - 41 ] = { 5, 1, 0, 0 };
    p.m_countDays[ today - 42 ] = { 100, 0, 0, 0 }; // before both
    p.m_days                    = { today - 41, today - 28, today - 14, today };
    p.m_rating                  = 980.0;
    noteDay( p, today - 30 );
    p.m_rating                    = 1040.4;
    p.m_lessons[ "A1" ].m_mastered = true;
    p.m_lessons[ "A0" ].m_mastered = true; // the placement is no lesson
    noteDay( p, today - 1 );
    ProgressT back;
    REQUIRE( loadProgress( saveProgress( p ), back ) );
    const LookBackT b = lookBack( back, today );
    CHECK( b.m_now.m_asked == 20 );
    CHECK( b.m_now.m_right == 17 );
    CHECK( b.m_now.m_gameAsked == 4 );
    CHECK( b.m_now.m_days == 1 );
    CHECK( b.m_now.m_rating == 1040 );
    CHECK( b.m_now.m_mastered == 1 );
    CHECK( b.m_then.m_asked == 10 );
    CHECK( b.m_then.m_right == 3 );
    CHECK( b.m_then.m_gameRight == 1 );
    CHECK( b.m_then.m_days == 2 );
    CHECK( b.m_then.m_rating == 980 );
    CHECK( b.m_then.m_mastered == 0 );
}

/** @brief Test: „Warum hat Greta das gespielt?“ has an answer for every card of a game: forced exactly when only one
 *         card was allowed, a worse card with a better one and its cost, else no cost. */
TEST_CASE( "every card of a game can be asked about" )
{
    const doko::Round round      = playedRound( 77 );
    const doko::Game &game       = *round.m_game;
    int               kinds[ 4 ] = {};
    for ( int card = 0; card < static_cast<int>( game.tricks().size() ) * doko::PlayerCount; ++card )
    {
        INFO( "card " << card );
        const doko::TrickT &t  = game.tricks()[ card / doko::PlayerCount ];
        const doko::Game    at = gameAt( game, card );
        const PlayedT       p  = explainPlayed( game, card, 6, 11 );
        ++kinds[ static_cast<int>( p.m_kind ) ];
        CHECK( p.m_seat == ( t.m_leader + card % doko::PlayerCount ) % doko::PlayerCount );
        CHECK( p.m_played == t.m_cards[ card % doko::PlayerCount ] );
        const std::vector<doko::Card> legal = at.legal();
        const bool one = std::all_of( legal.begin(), legal.end(),
                                      [&]( const doko::Card &c ) { return c == legal.front(); } );
        CHECK( ( p.m_kind == PlayedE::FORCED ) == one );
        CHECK( std::find( legal.begin(), legal.end(), p.m_best ) != legal.end() );
        CHECK( ( p.m_kind == PlayedE::WORSE || p.m_kind == PlayedE::SAME ) == ( p.m_best != p.m_played ) );
        CHECK( ( p.m_kind == PlayedE::WORSE ? p.m_loss >= SameValue : p.m_loss == 0.0 ) );
        if ( p.m_kind != PlayedE::FORCED && hasPrinciple( p.m_why ) )
            CHECK( p.m_why.m_best == ( p.m_kind == PlayedE::WORSE ? p.m_best : p.m_played ) );
    }
    CHECK( kinds[ static_cast<int>( PlayedE::FORCED ) ] > 0 );
    CHECK( kinds[ static_cast<int>( PlayedE::BEST ) ] > 0 );
}

/** @brief Test: the review's principles belong to kinds of mistake of the error profile; a made-up position shows
 *         the principle against the card played. */
TEST_CASE( "the review explains a costly card and sorts it into the error profile" )
{
    CHECK( profileCategory( "tip.why.s1.smear" ) == "review.no_smear" );
    CHECK( profileCategory( "tip.why.s6.smear_early" ) == "review.no_smear" );
    CHECK( profileCategory( "tip.why.s1.fox_keep" ) == "review.fox" );
    CHECK( profileCategory( "tip.why.s4.no_full" ) == "review.void_lead" );
    CHECK( profileCategory( "tip.why.s6.no_trump" ) == "review.over_partner" );
    CHECK( profileCategory( "tip.why.s4.ace" ) == "review.ace" );
    CHECK( profileCategory( "tip.why.s6.keep_ace" ) == "review.discard" );
    CHECK( profileCategory( "tip.why.none" ).empty() );
    CHECK( profileCategory( "tip.why.equal" ).empty() );
    CHECK( profileCategory( "review.fox" ).empty() );
    ExplainT none;
    none.m_key = "tip.why.none";
    CHECK_FALSE( hasPrinciple( none ) );

    const doko::RulesT rules;
    auto               value = []( doko::Card c, double utility, double score )
    {
        doko::CardValueT v;
        v.m_card  = c;
        v.m_value = utility;
        v.m_score = score;
        return v;
    };
    int found = 0;
    for ( std::uint64_t seed = 1; seed < 40; ++seed )
    {
        doko::Rng                 rng( seed );
        const doko::Game          game( rules, doko::dealHands( rules, rng ), 0 );
        std::optional<doko::Card> trump, plain;
        const doko::Card          fox = { doko::SuitE::DIAMONDS, doko::RankE::ACE };
        for ( const doko::Card &c : game.hand( 0 ) )
        {
            if ( doko::isTrump( c, game.type() ) && c != fox )
                trump = c;
            if ( !doko::isTrump( c, game.type() ) && c.m_rank != doko::RankE::ACE )
                plain = c;
        }
        if ( !trump || !plain || game.contract() != doko::ContractE::NORMAL )
            continue;
        ++found;
        // He led the plain card where the trump was better: Trumpf ziehen, measured against the card played.
        const std::vector<doko::CardValueT> values = { value( *trump, 100.0, 1.0 ), value( *plain, 90.0, 0.7 ) };
        const ExplainT                      e      = explainMistake( game, 0, values, *plain );
        CHECK( e.m_key == "tip.why.s4.trump" );
        CHECK( e.m_best == *trump );
        CHECK( e.m_next == *plain );
        CHECK( e.m_lead == doctest::Approx( 0.3 ) );
        CHECK( hasPrinciple( e ) );
        CHECK( profileCategory( e.m_key ) == "review.lead" );
        // The best card itself, or a card that was not judged: nothing to explain.
        CHECK( explainMistake( game, 0, values, *trump ).m_key == "tip.why.none" );
        CHECK( explainMistake( game, 0, { value( *trump, 100.0, 1.0 ) }, *plain ).m_key == "tip.why.none" );
    }
    CHECK( found > 10 );

    // A whole review: every costly card has an explanation, and its kind of mistake follows the principle.
    const doko::Round round  = playedRound( 77 );
    const GameReviewT review = reviewGame( *round.m_game, 0, 20, 5 );
    for ( const ReviewMoveT &m : review.m_moves )
    {
        CHECK( m.m_why.m_best == m.m_best );
        CHECK( m.m_why.m_next == m.m_played );
        if ( hasPrinciple( m.m_why ) )
            CHECK( m.m_reason == profileCategory( m.m_why.m_key ) );
    }
}

/** @brief Test: „Meine Fehler“: only clearly costly cards are kept, none twice, at most three a game and thirty in
 *         all; the task asks the position, the best card and the ones nearly as good are right; two right answers
 *         on different days end a position; the progress file keeps the list. */
TEST_CASE( "Meine Fehler keeps clearly costly cards, asks them again and drops them when solved" )
{
    const doko::Round round = playedRound( 42 );
    REQUIRE( round.m_game->isOver() );
    const std::string                text = round.save();
    const std::optional<ReviewMoveT> move = madeUpMove( *round.m_game, 0.6 );
    REQUIRE( move.has_value() );

    // Storing: a small loss is not kept, nothing without a round, the same card not twice.
    std::vector<MistakeT> list;
    GameReviewT           review;
    ReviewMoveT           small = *move;
    small.m_loss                = MistakeLoss - 0.05;
    small.m_card                = move->m_card + 99;
    review.m_moves              = { *move, small };
    CHECK( storeMistakes( list, review, "", 100 ) == 0 );
    CHECK( storeMistakes( list, review, text, 100 ) == 1 );
    CHECK( storeMistakes( list, review, text, 101 ) == 0 );
    REQUIRE( list.size() == 1 );
    CHECK( list[ 0 ].m_id == 1 );
    CHECK( list[ 0 ].m_card == move->m_card );
    CHECK( list[ 0 ].m_played == doko::code( move->m_played ) );
    CHECK( list[ 0 ].m_good ==
           std::vector<std::string>{ doko::code( move->m_best ), doko::code( move->m_alsoGood[ 0 ] ) } );
    CHECK( list[ 0 ].m_why.empty() );
    CHECK( list[ 0 ].m_day == 100 );

    // The task: the position, the cards offered, the answers.
    const std::optional<TaskT> task = mistakeTask( list[ 0 ], 9 );
    REQUIRE( task.has_value() );
    CHECK( task->m_type == TaskTypeE::CARD_PLAY );
    CHECK( task->m_lesson == "mine" );
    CHECK( mistakeId( *task ) == 1 );
    CHECK( mistakeId( TaskT() ) == -1 );
    REQUIRE( task->m_steps.size() == 2 );
    REQUIRE( task->m_questions.size() == 1 );
    const doko::Game moment = gameAt( *round.m_game, move->m_card );
    CHECK( task->m_hand == moment.hand( 0 ) );
    CHECK( task->m_steps[ 1 ].m_view.m_shown );
    CHECK( static_cast<int>( task->m_steps[ 1 ].m_view.m_trick.size() ) == moment.current().m_played );
    const QuestionT &q = task->m_questions[ 0 ];
    CHECK( q.m_choices.size() == task->m_steps[ 1 ].m_cards.size() );
    CHECK( static_cast<int>( q.m_choices.size() ) <= MistakeChoices );
    int right = 0;
    for ( size_t i = 0; i < q.m_choices.size(); ++i )
    {
        const bool good = q.m_choices[ i ] == doko::code( move->m_best ) ||
                          q.m_choices[ i ] == doko::code( move->m_alsoGood[ 0 ] );
        CHECK( isRight( q, static_cast<int>( i ) ) == good );
        right += good ? 1 : 0;
    }
    CHECK( right == 2 ); // the best card and the one nearly as good are both offered and both right
    CHECK( std::find( q.m_choices.begin(), q.m_choices.end(), doko::code( move->m_played ) ) != q.m_choices.end() );
    // The parties: his own is known, the others only as far as the play has shown them.
    const doko::PartyView view( moment, 0 );
    CHECK( task->m_parties[ 0 ] == static_cast<int>( moment.partyOf( 0 ) ) );
    for ( int p = 1; p < doko::PlayerCount; ++p )
        CHECK( ( task->m_parties[ p ] >= 0 ) == view.partyOf( p ).has_value() );

    // A position that cannot be read gives no task and is taken out of the list.
    MistakeT broken = list[ 0 ];
    broken.m_id     = 7;
    broken.m_round  = "no round";
    CHECK_FALSE( mistakeTask( broken, 1 ).has_value() );
    MistakeT wrongCard = list[ 0 ];
    wrongCard.m_card   = 10000;
    CHECK_FALSE( mistakeTask( wrongCard, 1 ).has_value() );
    std::vector<MistakeT> mixed = { broken, list[ 0 ] };
    CHECK( mistakeTasks( mixed, 100, 3 ).size() == 1 );
    REQUIRE( mixed.size() == 1 );
    CHECK( mixed[ 0 ].m_id == 1 );

    // Answers: wrong changes nothing, right counts once a day, the second day ends it.
    CHECK( dueMistakes( list, 100 ) == std::vector<int>{ 1 } );
    CHECK_FALSE( mistakeAnswered( list, 1, false, 100 ) );
    CHECK( list[ 0 ].m_right == 0 );
    CHECK( dueMistakes( list, 100 ) == std::vector<int>{ 1 } );
    CHECK_FALSE( mistakeAnswered( list, 1, true, 100 ) );
    CHECK( list[ 0 ].m_right == 1 );
    CHECK( dueMistakes( list, 100 ).empty() ); // right today: it rests until tomorrow
    CHECK_FALSE( mistakeAnswered( list, 1, true, 100 ) );
    CHECK( list[ 0 ].m_right == 1 );
    CHECK_FALSE( mistakeAnswered( list, 99, true, 101 ) ); // no such position
    CHECK( dueMistakes( list, 101 ) == std::vector<int>{ 1 } );

    // The progress file keeps the list; a file from before has none.
    ProgressT progress;
    progress.m_mistakes                = list;
    progress.m_mistakes[ 0 ].m_why     = "tip.why.s1.smear";
    progress.m_mistakes[ 0 ].m_percent = 55;
    progress.m_mistakes[ 0 ].m_suit    = 2;
    ProgressT back;
    REQUIRE( loadProgress( saveProgress( progress ), back ) );
    REQUIRE( back.m_mistakes.size() == 1 );
    const MistakeT &a = progress.m_mistakes[ 0 ], &b = back.m_mistakes[ 0 ];
    CHECK( b.m_id == a.m_id );
    CHECK( b.m_round == a.m_round );
    CHECK( b.m_card == a.m_card );
    CHECK( b.m_played == a.m_played );
    CHECK( b.m_good == a.m_good );
    CHECK( b.m_loss == doctest::Approx( a.m_loss ) );
    CHECK( b.m_why == "tip.why.s1.smear" );
    CHECK( b.m_percent == 55 );
    CHECK( b.m_suit == 2 );
    CHECK( b.m_day == 100 );
    CHECK( b.m_right == 1 );
    CHECK( b.m_rightDay == 100 );
    CHECK( b.m_askedDay == 100 );
    CHECK( mistakeTask( b, 9 ).has_value() );
    ProgressT old;
    REQUIRE( loadProgress( R"({ "rating": 1050, "profileGames": 2 })", old ) );
    CHECK( old.m_mistakes.empty() );

    CHECK( mistakeAnswered( list, 1, true, 101 ) ); // right on a second day: done
    CHECK( list.empty() );

    // Bounding: three a game, thirty in all, the oldest drop out; the numbers stay unique.
    GameReviewT many;
    for ( int i = 0; i < 5; ++i )
    {
        ReviewMoveT m = *move;
        m.m_card      = i;
        m.m_loss      = 2.0 - 0.1 * i;
        many.m_moves.push_back( m );
    }
    CHECK( storeMistakes( list, many, text, 100 ) == MistakesPerGame );
    for ( int g = 0; g < 20; ++g )
        storeMistakes( list, many, text + " " + std::to_string( g ), 100 + g );
    REQUIRE( static_cast<int>( list.size() ) == MistakesMax );
    CHECK( list.back().m_day == 119 );
    CHECK( list.front().m_day == 110 );
    for ( size_t i = 1; i < list.size(); ++i )
        CHECK( list[ i ].m_id > list[ i - 1 ].m_id );
    // Those not asked for longest come first.
    list[ 0 ].m_askedDay   = 200;
    const std::vector<int> due = dueMistakes( list, 200 );
    REQUIRE( static_cast<int>( due.size() ) == MistakesMax );
    CHECK( due.front() == list[ 1 ].m_id );
    CHECK( due.back() == list[ 0 ].m_id );
}

/** @brief Test: in the games the player plays himself (A7, K8, P5, T3 and the Zählprobe's played tasks; the game of the
 *         day is watched) he may say Re or Kontra as the session offers it (Lesson.cpp: the pill while
 *         Game::mayCall()), played as the session plays (botTurn()): before his first and his second card exactly
 *         while his party has said nothing (TSR 6.2.2, 6.4.7), not at his third card while the other party has said
 *         nothing either. Deals where the partner speaks first exist: the first task of a plain autoplay of A7 (seed
 *         1) is one, so the pill did not show there (docs/PLAN_1.4.md, section 10 after P7). */
TEST_CASE( "play tasks: the player may announce up to his second card while his party has said nothing" )
{
    for ( const doko::RulesT &rules : { doko::RulesT(), doko::RulesT::tournament() } )
    {
        std::vector<TaskT> tasks;
        for ( const char *id : { "A7", "K8", "P5", "T3" } )
        {
            const LessonT *lesson = findLesson( id );
            REQUIRE( lesson != nullptr );
            for ( std::uint64_t seed = 1; seed <= 30; ++seed )
                tasks.push_back( makeTask( *lesson, 0, false, rules, seed ) );
        }
        for ( const TaskT &t : makeProbe( rules, 5 ) )
            if ( t.m_play )
                tasks.push_back( t );
        CHECK_FALSE( makeDailyGame( rules, 100 ).m_play );
        int offered = 0, spoken = 0;
        for ( const TaskT &task : tasks )
        {
            REQUIRE( task.m_play );
            doko::Game game = startPlay( task );
            int        turn = 0; // the player's cards so far
            while ( !game.isOver() )
            {
                if ( game.toPlay() != 0 )
                {
                    botTurn( task, game );
                    continue;
                }
                const doko::PartyE own    = game.partyOf( 0 );
                const bool         silent = game.calls( own ) == doko::CallE::NONE;
                const bool         may    = game.mayCall( 0, doko::CallE::PARTY );
                CAPTURE( task.m_lesson );
                CAPTURE( task.m_seed );
                CAPTURE( turn );
                if ( turn < 2 )
                    CHECK( may == silent );
                else if ( turn == 2 && game.calls( doko::other( own ) ) == doko::CallE::NONE )
                    CHECK_FALSE( may );
                if ( turn == 0 )
                {
                    offered += may ? 1 : 0;
                    spoken += silent ? 0 : 1;
                }
                game.play( game.legal().front() );
                ++turn;
            }
        }
        CHECK( offered > static_cast<int>( tasks.size() ) / 2 );
        CHECK( spoken > 0 );
    }
    // The first task of A7 in a plain autoplay: the partner says Re before the player's first card.
    const TaskT task = makeTask( *findLesson( "A7" ), 0, false, doko::RulesT(), 1 );
    doko::Game  game = startPlay( task );
    while ( game.toPlay() != 0 )
        botTurn( task, game );
    CHECK( game.calls( game.partyOf( 0 ) ) != doko::CallE::NONE );
    CHECK_FALSE( game.mayCall( 0, doko::CallE::PARTY ) );
}
