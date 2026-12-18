/** @file test_basics.cpp
 *  @brief Tests of the course Einstieg („Doppelkopf von null“, E1 to E5) and of the glossary („Begriffe und Regeln“):
 *         every answer as doko_core gives it, the sentences of the guided game, the stage tests within reach, the
 *         search for the glossary's words.
 *  @author DokoCount
 */
#include "doctest.h"

#include "trainer_core/Basics.h"
#include "trainer_core/Glossary.h"
#include "trainer_core/Play.h"
#include "trainer_core/Simulation.h"

#include <algorithm>
#include <set>

using namespace trainer;
using doko::Card;

namespace
{

constexpr doko::GameTypeE Normal = doko::GameTypeE::NORMAL; ///< the beginner's game

/** @brief A card from its code.
 *  @param[in] code "CQ" ...
 *  @return the card
 */
Card card( const char *code )
{
    return *doko::parseCard( code );
}

/** @brief Four cards of a trick from their codes.
 *  @param[in] codes "HA HK HA HK"
 *  @return the cards in the order played
 */
std::array<Card, doko::PlayerCount> trick( const char *codes )
{
    const std::vector<Card>             cards = doko::parseCards( codes );
    std::array<Card, doko::PlayerCount> out{};
    std::copy( cards.begin(), cards.begin() + doko::PlayerCount, out.begin() );
    return out;
}

/** @brief The rule sets the Einstieg is checked with: the house rules, the tournament's, both with nines.
 *  @return them
 */
std::vector<doko::RulesT> ruleSets()
{
    doko::RulesT nines;
    nines.m_nines             = true;
    doko::RulesT tournament   = doko::RulesT::tournament();
    doko::RulesT tournament9  = tournament;
    tournament9.m_nines       = true;
    return { doko::RulesT(), nines, tournament, tournament9 };
}

} // namespace

/** @brief Test: the Einstieg's answers are those of doko_core, for every kind of question. */
TEST_CASE( "the Einstieg's answers are those of doko_core" )
{
    std::set<std::string> kinds;
    for ( const doko::RulesT &rules : ruleSets() )
        for ( const char *id : { "E1", "E2", "E3", "E4" } )
        {
            const LessonT *lesson = findLesson( id );
            REQUIRE( lesson != nullptr );
            CHECK( lesson->m_course == 'E' );
            for ( int rung = 0; rung < static_cast<int>( lesson->m_rungs.size() ); ++rung )
                for ( std::uint64_t seed = 1; seed <= 40; ++seed )
                {
                    INFO( id << " rung " << rung << " seed " << seed );
                    const TaskT task = makeTask( *lesson, rung, false, rules, seed );
                    REQUIRE( task.m_questions.size() == 1 );
                    const QuestionT &q    = task.m_questions[ 0 ];
                    const StepT     &step = task.m_steps[ q.m_afterStep ];
                    kinds.insert( q.m_prompt );
                    CHECK_FALSE( q.m_explain.empty() );
                    if ( q.m_prompt == "q.e1.find" )
                        CHECK( "acc." + q.m_choices[ q.m_answer ] == q.m_promptArgs[ 0 ] );
                    else if ( q.m_prompt == "q.e1.trump" )
                        CHECK( q.m_answer == ( doko::isTrump( step.m_cards[ 0 ], Normal ) ? 0 : 1 ) );
                    else if ( q.m_prompt == "q.e1.higher" )
                    {
                        const Card high = card( q.m_choices[ q.m_answer ].c_str() );
                        const Card low  = card( q.m_choices[ 1 - q.m_answer ].c_str() );
                        CHECK_FALSE( high == low );
                        CHECK( doko::beats( high, low, Normal, rules ) );
                        CHECK_FALSE( doko::beats( low, high, Normal, rules ) );
                    }
                    else if ( q.m_prompt == "q.e2.asked" )
                    {
                        const int group = doko::followGroup( step.m_cards[ 0 ], Normal );
                        CHECK( q.m_choices[ q.m_answer ] == "suit." + std::to_string( group ) );
                    }
                    else if ( q.m_prompt == "q.e2.may" )
                    {
                        // The marks are exactly the cards doko_core allows on the card led (TSR 5.2.2, 5.2.3).
                        REQUIRE( step.m_view.m_shown );
                        const Card        led = step.m_view.m_trick.front();
                        std::vector<Card> hand;
                        for ( const std::string &c : q.m_choices )
                            hand.push_back( card( c.c_str() ) );
                        CHECK( static_cast<int>( hand.size() ) <= std::max( 2, lesson->m_rungs[ rung ].m_length ) );
                        for ( size_t i = 0; i < hand.size(); ++i )
                            CHECK( ( ( q.m_answer >> i ) & 1 ) == ( doko::mayPlay( hand, hand[ i ], &led, Normal ) ? 1 : 0 ) );
                        CHECK( q.m_answer != 0 );
                    }
                    else if ( q.m_prompt == "q.who_takes" )
                    {
                        std::array<Card, doko::PlayerCount> cards{};
                        std::copy( step.m_cards.begin(), step.m_cards.end(), cards.begin() );
                        doko::RulesT plain = rules;
                        plain.m_swinesLive = false;
                        CHECK( q.m_answer == doko::trickWinner( cards, Normal, plain ) );
                        // A trick of the deck: no card more often than the deck has it.
                        for ( const Card &c : cards )
                            CHECK( std::count( cards.begin(), cards.end(), c ) <= 2 );
                        if ( !rules.m_nines )
                            for ( const Card &c : cards )
                                CHECK( c.m_rank != doko::RankE::NINE );
                    }
                    else if ( q.m_prompt == "q.e4.party" )
                        CHECK( q.m_answer == task.m_parties[ 0 ] );
                    else if ( q.m_prompt == "q.e4.partner" )
                    {
                        // A partner named is one in truth; „noch offen“ only while the Kreuz-Damen leave it open.
                        std::vector<doko::TrickT> seen;
                        for ( const StepT &s : task.m_steps )
                            if ( s.m_kind == StepKindE::TRICK )
                            {
                                doko::TrickT t;
                                t.m_leader = s.m_leader;
                                std::copy( s.m_cards.begin(), s.m_cards.end(), t.m_cards.begin() );
                                t.m_played = 4;
                                seen.push_back( t );
                            }
                        const QueensT tell = queensTell( task.m_hand, seen );
                        CHECK( tell.m_re == ( task.m_parties[ 0 ] == 0 ) );
                        if ( q.m_answer < 3 )
                        {
                            CHECK( tell.m_partner == q.m_answer + 1 );
                            CHECK( task.m_parties[ q.m_answer + 1 ] == task.m_parties[ 0 ] );
                        }
                        else
                            CHECK( tell.m_partner < 0 );
                    }
                    else
                        FAIL( "unknown question " << q.m_prompt );
                }
        }
    // Every kind came.
    for ( const char *k : { "q.e1.find", "q.e1.trump", "q.e1.higher", "q.e2.asked", "q.e2.may", "q.who_takes",
                            "q.e4.party", "q.e4.partner" } )
        CHECK( kinds.count( k ) == 1 );
}

/** @brief Test: E2 asks for both: moments where the player must follow and moments where he may play anything. */
TEST_CASE( "E2 has moments to follow and moments free" )
{
    const LessonT *e2     = findLesson( "E2" );
    int            follow = 0, open = 0;
    for ( std::uint64_t seed = 1; seed <= 60; ++seed )
    {
        const TaskT      task = makeTask( *e2, 2, false, doko::RulesT(), seed );
        const QuestionT &q    = task.m_questions[ 0 ];
        const bool       all  = q.m_answer == ( 1 << q.m_choices.size() ) - 1;
        ( all ? open : follow ) += 1;
    }
    CHECK( follow >= 20 );
    CHECK( open >= 10 );
}

/** @brief Test: E3 brings every reason a trick is taken for, the same card twice and both Dullen among them. */
TEST_CASE( "E3 brings every kind of trick, the Dullen after the settings" )
{
    const LessonT        *e3 = findLesson( "E3" );
    std::set<std::string> house, tournament;
    for ( std::uint64_t seed = 1; seed <= 300; ++seed )
    {
        house.insert( makeTask( *e3, 2, false, doko::RulesT(), seed ).m_questions[ 0 ].m_explain );
        tournament.insert( makeTask( *e3, 2, false, doko::RulesT::tournament(), seed ).m_questions[ 0 ].m_explain );
    }
    for ( const char *key : { "why.trick.plain", "why.trick.trump", "why.trick.ruff", "why.trick.overruff",
                              "why.trick.equal", "why.trick.dulle2" } )
        CHECK( house.count( key ) == 1 );
    CHECK( tournament.count( "why.trick.dulle1" ) == 1 );
    CHECK( tournament.count( "why.trick.dulle2" ) == 0 );
}

/** @brief Test: the sentence for a trick names the rule that decides it (TSR 5.3.3, the house rule of the Dullen). */
TEST_CASE( "the sentence for a trick names the rule that decides it" )
{
    const doko::RulesT house;
    const doko::RulesT tour = doko::RulesT::tournament();
    int                w    = -1;
    CHECK( trickReason( trick( "CA CK CT CK" ), Normal, house, w ) == TrickWhyE::PLAIN_ALL );
    CHECK( w == 0 );
    CHECK( trickReason( trick( "CK CA DQ CT" ), Normal, house, w ) == TrickWhyE::RUFF );
    CHECK( w == 2 );
    CHECK( trickReason( trick( "SA DK CQ ST" ), Normal, house, w ) == TrickWhyE::OVERRUFF );
    CHECK( w == 2 );
    CHECK( trickReason( trick( "HA HK HA HK" ), Normal, house, w ) == TrickWhyE::EQUAL );
    CHECK( w == 0 );
    CHECK( trickReason( trick( "SK SA HA CA" ), Normal, house, w ) == TrickWhyE::PLAIN_SOME );
    CHECK( w == 1 );
    CHECK( trickReason( trick( "SK HA HK CA" ), Normal, house, w ) == TrickWhyE::LEAD );
    CHECK( w == 0 );
    CHECK( trickReason( trick( "DJ CQ SQ HJ" ), Normal, house, w ) == TrickWhyE::TRUMP );
    CHECK( w == 1 );
    // Two Dullen: the house rule gives the trick to the second, the TSR to the first.
    CHECK( trickReason( trick( "HT CQ HT DA" ), Normal, house, w ) == TrickWhyE::DULLE2 );
    CHECK( w == 2 );
    CHECK( trickReason( trick( "HT CQ HT DA" ), Normal, tour, w ) == TrickWhyE::EQUAL );
    CHECK( w == 0 );
    CHECK( trickWhy( trick( "HT CQ HT DA" ), Normal, tour ).m_key == "why.trick.dulle1" );
    // Schweine in force: the Karo-Ass is the highest trump.
    doko::RulesT swines = house;
    swines.m_swinesLive = true;
    CHECK( trickReason( trick( "HT DA CQ SQ" ), Normal, swines, w ) == TrickWhyE::SWINE );
    CHECK( w == 1 );
    const WhyT why = trickWhy( trick( "CK CA DQ CT" ), Normal, house );
    CHECK( why.m_key == "why.trick.ruff" );
    CHECK( why.m_args == std::vector<std::string>{ "the.DQ", "suit.0", "the.CK" } );
}

/** @brief Test: which cards may be played, said in one sentence (TSR 5.2.2, 5.2.3). */
TEST_CASE( "which cards may be played, in one sentence" )
{
    const std::vector<Card> hand = doko::parseCards( "HT CQ DK CA SA HK" );
    CHECK( followWhy( hand, nullptr, Normal ).m_key == "why.follow.lead" );
    const Card heartAce = card( "HA" ), clubKing = card( "CK" ), queen = card( "HQ" ), spadeTen = card( "ST" );
    CHECK( followWhy( hand, &heartAce, Normal ).m_key == "why.follow.must" );   // the Herz-König follows
    CHECK( followWhy( hand, &queen, Normal ).m_key == "why.follow.must" );      // a queen led asks for trump
    CHECK( followWhy( hand, &queen, Normal ).m_args[ 1 ] == "suit.4" );
    CHECK( followWhy( hand, &clubKing, Normal ).m_key == "why.follow.must" );
    const std::vector<Card> noSpade = doko::parseCards( "HT CQ DK CA HK" );
    CHECK( followWhy( noSpade, &spadeTen, Normal ).m_key == "why.follow.free" );
    const std::vector<Card> noTrump = doko::parseCards( "CA SA HK" );
    CHECK( followWhy( noTrump, &queen, Normal ).m_key == "why.follow.free_trump" );
    // The Herz-Zehn does not follow Herz: it is trump.
    const std::vector<Card> dulle = doko::parseCards( "HT CA" );
    CHECK( followWhy( dulle, &heartAce, Normal ).m_key == "why.follow.free" );
}

/** @brief Test: what the Kreuz-Damen tell about the partner. */
TEST_CASE( "what the Kreuz-Damen tell about the partner" )
{
    auto played = []( int leader, const char *codes )
    {
        doko::TrickT t;
        t.m_leader = leader;
        const std::vector<Card> cards = doko::parseCards( codes );
        std::copy( cards.begin(), cards.end(), t.m_cards.begin() );
        t.m_played = 4;
        return t;
    };
    const std::vector<Card> re     = doko::parseCards( "CQ SQ HA" );
    const std::vector<Card> kontra = doko::parseCards( "SQ HA DK" );
    // Re, the other Kreuz-Dame played by seat 2 (the trick led by seat 1: seat 2 plays the second card).
    QueensT t = queensTell( re, { played( 1, "DJ CQ SJ HA" ) } );
    CHECK( t.m_re );
    CHECK( t.m_partner == 2 );
    // Re, nothing seen yet.
    CHECK( queensTell( re, { played( 0, "SA SK ST SK" ) } ).m_partner == -1 );
    // Kontra: one Kreuz-Dame is not enough, both are.
    t = queensTell( kontra, { played( 3, "CQ DJ DQ HJ" ) } );
    CHECK_FALSE( t.m_re );
    CHECK( t.m_shown == std::vector<int>{ 3 } );
    CHECK( t.m_partner == -1 );
    t = queensTell( kontra, { played( 3, "CQ DJ DQ HJ" ), played( 1, "CQ DA HJ DK" ) } );
    CHECK( t.m_partner == 2 );
}

/** @brief Test: the first game: the hands, no announcements, who took a trick and who won read from the game. */
TEST_CASE( "the first game E5 is explained trick by trick and asks what the game says" )
{
    const LessonT *e5 = findLesson( "E5" );
    REQUIRE( e5 != nullptr );
    CHECK( e5->m_window == 1 );
    for ( const doko::RulesT &rules : ruleSets() )
        for ( std::uint64_t seed = 1; seed <= 12; ++seed )
        {
            TaskT task = makeTask( *e5, static_cast<int>( seed % 2 ), false, rules, seed );
            CHECK( task.m_play );
            CHECK( task.m_open );
            CHECK( task.m_guided );
            const doko::Game game = playWithBot( task );
            CHECK( game.callEvents().empty() );
            CHECK( game.contract() == doko::ContractE::NORMAL );
            for ( int p = 0; p < doko::PlayerCount; ++p )
                CHECK( task.m_parties[ p ] == static_cast<int>( game.partyOf( p ) ) );
            for ( const QuestionT &q : task.m_questions )
            {
                CHECK_FALSE( q.m_explain.empty() );
                if ( q.m_compute == "trick_winner" )
                {
                    CHECK( q.m_answer == game.tricks()[ q.m_afterStep ].m_winner );
                    CHECK( q.m_explain.rfind( "why.trick.", 0 ) == 0 );
                }
                else
                {
                    REQUIRE( q.m_compute == "winner_party" );
                    CHECK( q.m_answer == ( game.pointsOf( doko::PartyE::RE ) >= 121 ? 0 : 1 ) );
                }
            }
        }
}

/** @brief Test: the Einstieg's stage tests are within reach: a good learner masters E1 to E5 in their order, and E5
 *         looks at one game a step (one game a rung, then the test). */
TEST_CASE( "the Einstieg's stage tests are within reach" )
{
    LearnerProfileT good;
    good.m_deck  = 0.93;
    good.m_learn = 0.05;
    good.m_speed = 0.5;
    const SimReportT r = simulateCourse( good, 3, doko::RulesT(), 30, 40, { "E1", "E2", "E3", "E4", "E5" } );
    for ( const char *id : { "E1", "E2", "E3", "E4", "E5" } )
    {
        INFO( id );
        CHECK( r.m_masteredDay.at( id ) >= 0 );
    }

    // E5: two games right make the test start (a rung each), one more passes it.
    ProgressT p;
    Course    c( p );
    const LessonT *e5 = findLesson( "E5" );
    for ( int i = 0; i < 3; ++i )
    {
        TaskT task = c.next( "E5", 100 + i );
        CHECK( task.m_test == ( i == 2 ) );
        playWithBot( task );
        std::vector<int> answers;
        for ( const QuestionT &q : task.m_questions )
            answers.push_back( q.m_answer );
        const FeedbackT f = c.submit( task, answers, 60.0, 1 );
        CHECK( f.m_correct );
        CHECK( f.m_testStarted == ( i == 1 ) );
        CHECK( f.m_passed == ( i == 2 ) );
    }
    CHECK( c.mastered( "E5" ) );
    CHECK( c.state( "E5" ).m_rung == static_cast<int>( e5->m_rungs.size() ) - 1 );
}

/** @brief Test: the glossary: its cards, the words split, found whole and in order. */
TEST_CASE( "the glossary finds its words whole and in order" )
{
    std::set<std::string> ids;
    for ( const GlossaryEntryT &e : glossary() )
        CHECK( ids.insert( e.m_id ).second );
    CHECK( ids.size() >= 18 );
    for ( const char *id : { "dulle", "fuchs", "karlchen", "doppelkopf", "schweine", "hochzeit", "solo", "rekontra",
                             "ansage", "schmieren", "fehl", "trumpf", "bedienen", "stich", "augen", "spielwert",
                             "pflichtsolo", "vorbehalt" } )
        CHECK( findGlossary( id ) != nullptr );
    CHECK( findGlossary( "nichts" ) == nullptr );

    CHECK( splitWords( " Dulle, Dullen ,, Herz-Zehn " ) == std::vector<std::string>{ "Dulle", "Dullen", "Herz-Zehn" } );
    const TermWordsT words = { { "trumpf", { "Trumpf", "Trümpfe" } },
                               { "rekontra", { "Re", "Kontra" } },
                               { "stich", { "Stich", "Stiche" } },
                               { "fuchs", { "Fuchs" } } };
    // Whole words only: no „Re“ in „Rechts“, no „Stich“ in „Klärungsstich“; a hyphen ends a word.
    CHECK( findTerms( "Rechts macht den Klärungsstich.", words, 4 ).empty() );
    CHECK( findTerms( "Die Re-Partei hat zwei Trümpfe.", words, 4 ) == std::vector<std::string>{ "rekontra", "trumpf" } );
    // In the order the words come, each card once, at most as many as asked.
    CHECK( findTerms( "Der Stich geht an Kontra, Trumpf sticht. Noch ein Stich.", words, 4 ) ==
           std::vector<std::string>{ "stich", "rekontra", "trumpf" } );
    CHECK( findTerms( "Der Stich geht an Kontra, Trumpf sticht.", words, 2 ) ==
           std::vector<std::string>{ "stich", "rekontra" } );
    CHECK( findTerms( "Der Fuchs.", words, 4 ) == std::vector<std::string>{ "fuchs" } );
    // Quotes and dashes end a word, umlauts do not.
    CHECK( findTerms( "Mit „Re“ – oder Trümpfen.", words, 4 ) == std::vector<std::string>{ "rekontra" } );
    CHECK( findTerms( "Füchse", { { "fuchs", { "Fuchs", "Füchse" } } }, 4 ) == std::vector<std::string>{ "fuchs" } );
    CHECK( findTerms( "Füchsen", { { "fuchs", { "Füchse" } } }, 4 ).empty() );
}
