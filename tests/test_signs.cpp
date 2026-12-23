/** @file test_signs.cpp
 *  @brief Tests of the conventions as a choice: the figures' signs, the Nachspiel in Kreuz and Pik, its lesson.
 *  @author DokoCount
 */
#include "doctest.h"

#include "doko_core/Bot.h"
#include "doko_core/Round.h"
#include "trainer_core/Course.h"
#include "trainer_core/Lessons.h"
#include "trainer_core/Recommend.h"

#include <algorithm>
#include <optional>
#include <set>
#include <string>
#include <vector>

using namespace doko;

namespace
{

/** @brief A finished trick led by seat 0, for followUpSign() (the winner does not matter there).
 *  @param[in] cards the four cards by code
 *  @return the trick
 */
TrickT trickOf( const std::vector<std::string> &cards )
{
    TrickT t;
    t.m_leader = 0;
    for ( const std::string &c : cards )
        t.m_cards[ t.m_played++ ] = *parseCard( c );
    return t;
}

/** @brief A hand from card codes.
 *  @param[in] codes the codes
 *  @return the cards
 */
std::vector<Card> handOf( const std::vector<std::string> &codes )
{
    std::vector<Card> hand;
    for ( const std::string &c : codes )
        hand.push_back( *parseCard( c ) );
    return hand;
}

/** @brief A game in which seat 0 leads with the hand given, the other cards dealt in order.
 *  @param[in] hand the hand (10 cards, without nines)
 *  @return the game
 */
Game gameWith( const std::vector<Card> &hand )
{
    const RulesT      rules;
    std::vector<Card> rest = makeDeck( rules.m_nines );
    for ( const Card &c : hand )
        rest.erase( std::find( rest.begin(), rest.end(), c ) );
    std::array<std::vector<Card>, PlayerCount> hands;
    hands[ 0 ] = hand;
    for ( size_t i = 0; i < rest.size(); ++i )
        hands[ 1 + i % 3 ].push_back( rest[ i ] );
    return Game( rules, hands, 0 );
}

} // namespace

/** @brief Test: what the first run of a black suit says (DDV conventions, section 11), with and without nines. */
TEST_CASE( "signs: the first run says who leads the suit again" )
{
    RulesT with;
    with.m_nines = true;
    const RulesT without;
    // With nines the DDV's sums: 19 and less for Kontra, 29 and more for Re.
    CHECK( followUpSign( trickOf( { "CA", "CK", "CK", "C9" } ), with ) == PartyE::KONTRA );
    CHECK( followUpSign( trickOf( { "SA", "S9", "SK", "S9" } ), with ) == PartyE::KONTRA );
    CHECK( followUpSign( trickOf( { "CA", "CT", "CK", "CK" } ), with ) == PartyE::RE );
    CHECK( followUpSign( trickOf( { "CA", "CT", "CT", "C9" } ), with ) == PartyE::RE );
    CHECK_FALSE( followUpSign( trickOf( { "CA", "CT", "C9", "CK" } ), with ) );
    // A second ace: only from the last player does a trick without a ten say something.
    CHECK( followUpSign( trickOf( { "CA", "C9", "CK", "CA" } ), with ) == PartyE::KONTRA );
    CHECK_FALSE( followUpSign( trickOf( { "CA", "CA", "CK", "C9" } ), with ) );
    // Without nines the tens are counted: one of them says nothing.
    CHECK_FALSE( followUpSign( trickOf( { "CA", "CT", "CK", "CK" } ), without ) );
    CHECK( followUpSign( trickOf( { "CA", "CT", "CK", "CT" } ), without ) == PartyE::RE );
    CHECK( followUpSign( trickOf( { "SA", "SK", "SK", "SA" } ), without ) == PartyE::KONTRA );
    CHECK_FALSE( followUpSign( trickOf( { "SA", "SA", "SK", "SK" } ), without ) );
    // Trumped, another suit given, Herz: no sign.
    CHECK_FALSE( followUpSign( trickOf( { "CA", "CT", "DJ", "CT" } ), without ) );
    CHECK_FALSE( followUpSign( trickOf( { "CA", "CT", "SK", "CT" } ), without ) );
    CHECK_FALSE( followUpSign( trickOf( { "HA", "HK", "HK", "HA" } ), without ) );
}

/** @brief Test: the choice of the signs: with both Dullen and a Kreuz-Dame the lead is a sign for the figures told to,
 *         at the simple and at the strong levels, and never when signs are off. */
TEST_CASE( "signs: the figures lead a Dame with both Dullen only when signs are on" )
{
    const std::vector<Card> hand = handOf( { "HT", "HT", "CQ", "DJ", "HJ", "DK", "CK", "CT", "SK", "SK" } );
    const Game              game = gameWith( hand );
    const Card              cq   = *parseCard( "CQ" );
    HabitsT                 none, always;
    none.m_signs   = SignsE::NONE;
    always.m_signs = SignsE::ALWAYS;
    CHECK( levelCard( game, 1, 1 ) == cq ); // the default: as the level does
    CHECK( levelCard( game, 1, 1, 0, -1, always ) == cq );
    CHECK_FALSE( levelCard( game, 1, 1, 0, -1, none ) == cq );
    for ( const int level : { 2, 3, 4 } )
        CHECK( levelCard( game, level, 1, 4, -1, always ) == cq );
    // The strong levels by themselves: the default is what their samples say, the same as before there was a choice.
    StrongOptionsT options;
    options.m_miss = ReadMiss;
    CHECK( levelCard( game, 2, 7 ) == strongCard( game, levelSamples( 2 ), 7, options ) );
}

/** @brief Test: the Nachspiel in bot games: a figure leads Kreuz or Pik again only for its own party's sake, with the
 *         partner unknown, and Kontra not with a ten of the suit in hand. */
TEST_CASE( "signs: the Nachspiel follows the first run" )
{
    BotStyleT only;
    only.m_conventions = false;
    only.m_followUp    = true;
    BotStyleT plays;
    plays.m_followUp = true;
    for ( const bool nines : { true, false } )
    {
        RulesT rules;
        rules.m_nines = nines;
        int found = 0, led = 0;
        for ( std::uint64_t seed = 1; seed <= 1500; ++seed )
        {
            const Game full = playBotGame( rules, seed, plays );
            if ( full.contract() != ContractE::NORMAL )
                continue;
            Game now( rules, { full.dealt( 0 ), full.dealt( 1 ), full.dealt( 2 ), full.dealt( 3 ) },
                      full.tricks()[ 0 ].m_leader );
            for ( const TrickT &t : full.tricks() )
            {
                if ( const std::optional<Card> card = conventionCard( now, only ) )
                {
                    ++found;
                    const PartyE own = full.partyOf( now.toPlay() );
                    REQUIRE( ( card->m_suit == SuitE::CLUBS || card->m_suit == SuitE::SPADES ) );
                    const auto run = std::find_if( now.tricks().begin(), now.tricks().end(), [&]( const TrickT &r )
                                                   { return r.m_cards[ 0 ].m_suit == card->m_suit &&
                                                            !isTrump( r.m_cards[ 0 ], GameTypeE::NORMAL ); } );
                    REQUIRE( run != now.tricks().end() );
                    CHECK( followUpSign( *run, rules ) == own );
                    const std::vector<Card> hand = now.legal();
                    CHECK( std::count( hand.begin(), hand.end(), *card ) > 0 );
                    if ( own == PartyE::KONTRA )
                        CHECK( std::count( hand.begin(), hand.end(), Card{ card->m_suit, RankE::TEN } ) == 0 );
                    led += t.m_cards[ 0 ] == *card ? 1 : 0;
                }
                for ( const Card &c : t.m_cards )
                    now.play( c );
            }
        }
        CHECK( found > ( nines ? 100 : 20 ) );
        CHECK( led > found / 2 ); // some lead a Dame or a Dulle first
    }
}

/** @brief Test: the lesson P9 is on the map only when it is switched on, and its answers are what the convention says. */
TEST_CASE( "signs: the lesson of the Nachspiel" )
{
    using namespace trainer;
    ProgressT      progress;
    Course         course( progress );
    const LessonT *lesson = findLesson( "P9" );
    REQUIRE( lesson != nullptr );
    progress.m_lessons[ "P7" ].m_mastered = true;
    CHECK_FALSE( course.shown( *lesson ) );
    CHECK_FALSE( course.unlocked( "P9" ) );
    const int before = courseCount( course, 'P' ).m_lessons;
    progress.m_choices[ "follow" ] = "1";
    CHECK( course.unlocked( "P9" ) );
    CHECK( courseCount( course, 'P' ).m_lessons == before + 1 );
    for ( const bool nines : { false, true } )
    {
        RulesT rules;
        rules.m_nines = nines;
        for ( const int rung : { 0, 1 } )
        {
            std::set<int> answers;
            for ( std::uint64_t seed = 1; seed <= 40; ++seed )
            {
                INFO( "nines " << nines << " rung " << rung << " seed " << seed );
                const TaskT task = makeTask( *lesson, rung, false, rules, seed );
                REQUIRE( task.m_questions.size() == 1 );
                const QuestionT &q = task.m_questions.front();
                REQUIRE( q.m_prompt == "q.follow" );
                CHECK( q.m_choices.size() == ( rung == 0 ? 2u : 3u ) );
                TrickT run;
                for ( const Card &c : task.m_steps[ q.m_afterStep ].m_cards )
                    run.m_cards[ run.m_played++ ] = c;
                const std::optional<PartyE> sign = followUpSign( run, rules );
                CHECK( q.m_answer == ( !sign ? 2 : *sign == PartyE::RE ? 0 : 1 ) );
                CHECK( std::count( task.m_hand.begin(), task.m_hand.end(),
                                   Card{ run.m_cards[ 0 ].m_suit, RankE::TEN } ) == 0 );
                answers.insert( q.m_answer );
            }
            CHECK( answers.size() == ( rung == 0 ? 2u : 3u ) );
        }
    }
}
