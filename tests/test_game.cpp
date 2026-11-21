/** @file test_game.cpp
 *  @brief Tests of whole games: dealing, playing out, weddings, announcements and the scoring after TSR 6 and 7.
 *  @author DokoCount
 */
#include "doctest.h"

#include "doko_core/Game.h"

#include <algorithm>

using namespace doko;

namespace
{

/** @brief Plays a game to the end with random legal cards.
 *  @param[in,out] game the game
 *  @param[in,out] rng the random numbers
 */
void playOut( Game &game, Rng &rng )
{
    while ( !game.isOver() )
    {
        const std::vector<Card> legal = game.legal();
        REQUIRE_FALSE( legal.empty() );
        REQUIRE( game.play( legal[ rng.below( static_cast<int>( legal.size() ) ) ] ) );
    }
}

/** @brief The sum of a result's lines for one party.
 *  @param[in] score the result
 *  @param[in] what the key of the lines
 *  @param[in] party the party
 *  @return the points
 */
int linePoints( const ScoreT &score, const char *what, PartyE party )
{
    int sum = 0;
    for ( const ScoreLineT &line : score.m_lines )
        if ( line.m_what == what && line.m_party == party )
            sum += line.m_points;
    return sum;
}

/** @brief Deals until one player holds both Kreuz-Damen.
 *  @param[in] rules the settings
 *  @param[in,out] rng the random numbers
 *  @return the hands
 */
std::array<std::vector<Card>, PlayerCount> weddingDeal( const RulesT &rules, Rng &rng )
{
    const Card queen = { SuitE::CLUBS, RankE::QUEEN };
    for ( ;; )
    {
        std::array<std::vector<Card>, PlayerCount> hands = dealHands( rules, rng );
        for ( const std::vector<Card> &h : hands )
            if ( std::count( h.begin(), h.end(), queen ) == 2 )
                return hands;
    }
}

} // namespace

/** @brief Test: random games: every card once, 240 points, the right number of tricks, both decks. */
TEST_CASE( "random games: every card once, 240 points, the right number of tricks, both decks" )
{
    for ( const bool nines : { false, true } )
    {
        RulesT rules;
        rules.m_nines = nines;
        Rng rng( nines ? 7 : 3 );
        for ( int n = 0; n < 2000; ++n )
        {
            Game game( rules, dealHands( rules, rng ), n % PlayerCount );
            playOut( game, rng );
            CHECK( game.tricks().size() == static_cast<size_t>( rules.trickCount() ) );
            const ScoreT score = game.score();
            CHECK( score.m_points[ 0 ] + score.m_points[ 1 ] == DeckPoints );
            CHECK( score.m_tricks[ 0 ] + score.m_tricks[ 1 ] == rules.trickCount() );
            // Plus-minus: the scores of the players add up to nothing.
            int total = 0;
            for ( int p = 0; p < PlayerCount; ++p )
                total += score.m_playerScores[ p ];
            CHECK( total == 0 );
            // Each trick of 40 or more is a Doppelkopf for its taker (normal games only).
            if ( !score.m_solo )
            {
                int big = 0;
                for ( const TrickT &t : game.tricks() )
                    big += t.points() >= 40 ? 1 : 0;
                CHECK( linePoints( score, "doppelkopf", PartyE::RE ) + linePoints( score, "doppelkopf", PartyE::KONTRA ) ==
                       big );
            }
        }
    }
}

/** @brief Test: the same seed deals the same cards. */
TEST_CASE( "the same seed deals the same cards" )
{
    const RulesT rules;
    Rng          a( 99 );
    Rng          b( 99 );
    CHECK( dealHands( rules, a ) == dealHands( rules, b ) );
}

/** @brief Test: an illegal card changes nothing. */
TEST_CASE( "an illegal card changes nothing" )
{
    const RulesT rules;
    Rng          rng( 5 );
    Game         game( rules, dealHands( rules, rng ), 0 );
    Card         notHeld = game.hand( 0 ).front();
    for ( const Card &card : makeDeck( rules.m_nines ) )
        if ( std::find( game.hand( 0 ).begin(), game.hand( 0 ).end(), card ) == game.hand( 0 ).end() )
            notHeld = card;
    CHECK_FALSE( game.play( notHeld ) );
    CHECK( game.current().m_played == 0 );
}

/** @brief Test: 4.4.3 the announced wedding: partner from tricks 1 to 3, else a Karo solo. */
TEST_CASE( "4.4.3 the announced wedding: partner from tricks 1 to 3, else a Karo solo" )
{
    const RulesT rules;
    Rng          rng( 11 );
    int          partners = 0;
    int          solos    = 0;
    for ( int n = 0; n < 300; ++n )
    {
        Game game( rules, weddingDeal( rules, rng ), 0 );
        REQUIRE( game.contract() == ContractE::WEDDING );
        const int bride = game.declarer();
        CHECK_FALSE( game.mayCall( bride, CallE::PARTY ) ); // TSR 6.4.2: nothing before the deciding trick
        playOut( game, rng );
        int first = -1;
        for ( int t = 0; t < 3 && first < 0; ++t )
            if ( game.tricks()[ t ].m_winner != bride )
                first = game.tricks()[ t ].m_winner;
        int re = 0;
        for ( int p = 0; p < PlayerCount; ++p )
            re += game.partyOf( p ) == PartyE::RE ? 1 : 0;
        if ( first >= 0 )
        {
            ++partners;
            CHECK( game.contract() == ContractE::WEDDING );
            CHECK( game.partyOf( first ) == PartyE::RE );
            CHECK( re == 2 );
            CHECK_FALSE( game.score().m_solo );
        }
        else
        {
            ++solos;
            CHECK( game.contract() == ContractE::SOLO );
            CHECK( re == 1 );
            CHECK( game.score().m_solo );
        }
    }
    CHECK( partners > 0 );
    CHECK( solos > 0 );
}

/** @brief Test: 4.4.5 the silent wedding is scored as a solo. */
TEST_CASE( "4.4.5 the silent wedding is scored as a solo" )
{
    const RulesT rules;
    Rng          rng( 12 );
    Game         game( rules, weddingDeal( rules, rng ), 0, true );
    CHECK( game.contract() == ContractE::SILENT_WEDDING );
    playOut( game, rng );
    const ScoreT score = game.score();
    CHECK( score.m_solo );
    CHECK( linePoints( score, "fox", PartyE::RE ) + linePoints( score, "fox", PartyE::KONTRA ) == 0 );
    CHECK( score.m_playerScores[ game.declarer() ] == 3 * score.m_value );
}

/** @brief Test: 6.2 and 6.3: deadlines of the announcements (without nines: Re with 9 cards, keine 90 with 8 ...). */
TEST_CASE( "6.2 and 6.3: deadlines of the announcements (without nines: Re with 9 cards, keine 90 with 8 ...)" )
{
    RulesT rules;
    Rng    rng( 21 );
    std::array<std::vector<Card>, PlayerCount> hands;
    // A deal without a wedding.
    for ( ;; )
    {
        hands                 = dealHands( rules, rng );
        bool              ok  = true;
        const Card        cq  = { SuitE::CLUBS, RankE::QUEEN };
        for ( const std::vector<Card> &h : hands )
            ok = ok && std::count( h.begin(), h.end(), cq ) < 2;
        if ( ok )
            break;
    }
    Game game( rules, hands, 0 );
    int  re = -1;
    int  ko = -1;
    for ( int p = 0; p < PlayerCount; ++p )
        ( game.partyOf( p ) == PartyE::RE ? re : ko ) = p;

    // Play two tricks: everyone holds 8 cards then; Re (needs 9) is too late, keine 90 (needs 8) would be in time
    // but needs Re first.
    auto playTrick = [&]()
    {
        for ( int i = 0; i < PlayerCount; ++i )
            REQUIRE( game.play( game.legal().front() ) );
    };
    CHECK( game.mayCall( re, CallE::PARTY ) );
    CHECK( game.mayCall( re, CallE::NO90 ) ); // skipping is allowed while every level is in time (6.4.3)
    playTrick();
    CHECK( game.mayCall( re, CallE::PARTY ) ); // 9 cards
    CHECK( game.call( re, CallE::PARTY ) );
    CHECK_FALSE( game.call( re, CallE::PARTY ) ); // 6.4.7 no repetition
    playTrick();
    CHECK( game.hand( re ).size() == 8 );
    CHECK_FALSE( game.mayCall( ko, CallE::NO90 ) ); // Kontra has not said Kontra in time
    // 6.4.4: Kontra may reply with one card fewer than Re needed (9 - 1 = 8).
    CHECK( game.mayCall( ko, CallE::PARTY ) );
    CHECK( game.call( re, CallE::NO90 ) ); // keine 90 with 8 cards
    playTrick();
    CHECK( game.hand( ko ).size() == 7 );
    CHECK( game.mayCall( ko, CallE::PARTY ) ); // reply to keine 90 (needs 8) with 7
    CHECK( game.call( ko, CallE::PARTY ) );
    CHECK_FALSE( game.mayCall( ko, CallE::NO90 ) ); // the reply was late as a first announcement
    CHECK( game.mayCall( re, CallE::NO60 ) );       // keine 60 needs 7
    playTrick();
    CHECK_FALSE( game.mayCall( re, CallE::NO60 ) ); // 6 cards: too late
    CHECK( game.calls( PartyE::RE ) == CallE::NO90 );
    CHECK( game.calls( PartyE::KONTRA ) == CallE::PARTY );
}

/** @brief Test: 6.2.2 with nines: Re with 11 cards. */
TEST_CASE( "6.2.2 with nines: Re with 11 cards" )
{
    RulesT rules;
    rules.m_nines = true;
    Rng  rng( 4 );
    Game game( rules, dealHands( rules, rng ), 0 );
    int  player = 0;
    CHECK( game.mayCall( player, CallE::PARTY ) );
    for ( int i = 0; i < 2 * PlayerCount; ++i )
        REQUIRE( game.play( game.legal().front() ) );
    CHECK( game.hand( player ).size() == 10 );
    CHECK_FALSE( game.mayCall( player, CallE::PARTY ) );
}

/** @brief Test: 7.1 who wins. */
TEST_CASE( "7.1 who wins" )
{
    using A = std::array<int, 2>;
    CHECK( judge( A{ 121, 119 }, A{ 6, 4 }, CallE::NONE, CallE::NONE ).m_winner == PartyE::RE );
    CHECK( judge( A{ 120, 120 }, A{ 5, 5 }, CallE::NONE, CallE::NONE ).m_winner == PartyE::KONTRA );
    CHECK( judge( A{ 120, 120 }, A{ 5, 5 }, CallE::PARTY, CallE::NONE ).m_winner == PartyE::KONTRA );
    CHECK( judge( A{ 120, 120 }, A{ 5, 5 }, CallE::NONE, CallE::PARTY ).m_winner == PartyE::RE ); // 7.1.1 case 4
    CHECK( judge( A{ 120, 120 }, A{ 5, 5 }, CallE::PARTY, CallE::PARTY ).m_winner == PartyE::KONTRA );
    // Re said keine 90: Kontra wins with 90 (7.1.2 case 7), Re needs Kontra under 90 (7.1.1 case 5).
    CHECK( judge( A{ 150, 90 }, A{ 6, 4 }, CallE::NO90, CallE::NONE ).m_winner == PartyE::KONTRA );
    CHECK( judge( A{ 151, 89 }, A{ 6, 4 }, CallE::NO90, CallE::NONE ).m_winner == PartyE::RE );
    // schwarz: one trick is enough for the other side.
    CHECK( judge( A{ 240, 0 }, A{ 9, 1 }, CallE::NO_TRICK, CallE::NONE ).m_winner == PartyE::KONTRA );
    CHECK( judge( A{ 240, 0 }, A{ 10, 0 }, CallE::NO_TRICK, CallE::NONE ).m_winner == PartyE::RE );
    // 7.1.3: both miss their aim.
    CHECK_FALSE( judge( A{ 175, 65 }, A{ 7, 3 }, CallE::NO60, CallE::NO90 ).m_winner.has_value() );
}

/** @brief Test: 7.2.2 game points. */
TEST_CASE( "7.2.2 game points" )
{
    using A = std::array<int, 2>;
    CHECK( judge( A{ 121, 119 }, A{ 6, 4 }, CallE::NONE, CallE::NONE ).m_value == 1 );
    CHECK( judge( A{ 160, 80 }, A{ 7, 3 }, CallE::NONE, CallE::NONE ).m_value == 2 );
    CHECK( judge( A{ 100, 140 }, A{ 4, 6 }, CallE::NONE, CallE::NONE ).m_value == -1 );
    // Only Kontra said: Re wins with 120, won 1 + Kontra 2.
    CHECK( judge( A{ 120, 120 }, A{ 5, 5 }, CallE::NONE, CallE::PARTY ).m_value == 3 );
    // Re keine 90, Kontra makes 95: won 1 + Re 2 + keine 90 1 = 4 for Kontra.
    CHECK( judge( A{ 145, 95 }, A{ 6, 4 }, CallE::NO90, CallE::NONE ).m_value == -4 );
    // Re keine 90, Kontra 89: won 1 + under 90 1 + Re 2 + keine 90 1 = 5.
    CHECK( judge( A{ 151, 89 }, A{ 6, 4 }, CallE::NO90, CallE::NONE ).m_value == 5 );
    // Both keine 90, Re 160: 1 + 1 + 2 + 2 + 1 + 1, and Re's 120 against Kontra's keine 90 (e) 1 = 9.
    CHECK( judge( A{ 160, 80 }, A{ 7, 3 }, CallE::NO90, CallE::NO90 ).m_value == 9 );
    // schwarz said and played: 1 + 4 levels + Re 2 + 4 absagen = 11.
    CHECK( judge( A{ 240, 0 }, A{ 10, 0 }, CallE::NO_TRICK, CallE::NONE ).m_value == 11 );
    // 7.1.3: no winner; Re kept Kontra under 90 (1) and made 120 against keine 90 (1).
    CHECK( judge( A{ 175, 65 }, A{ 7, 3 }, CallE::NO60, CallE::NO90 ).m_value == 2 );
}

/** @brief Test: house rule Schweine: both Karo-Asse in one hand beat the Dulle, covert ones from the first played. */
TEST_CASE( "house rule Schweine: both Karo-Asse in one hand beat the Dulle, covert ones from the first played" )
{
    RulesT rules;
    rules.m_swines = true;
    const Card fox = { SuitE::DIAMONDS, RankE::ACE };
    const Card ten = { SuitE::HEARTS, RankE::TEN };
    RulesT live    = rules;
    live.m_swinesLive = true;
    CHECK( beats( fox, ten, GameTypeE::NORMAL, live ) );
    CHECK_FALSE( beats( ten, fox, GameTypeE::NORMAL, live ) );
    CHECK_FALSE( beats( fox, ten, GameTypeE::NORMAL, rules ) );
    CHECK_FALSE( beats( fox, fox, GameTypeE::NORMAL, live ) ); // the first of two equal cards wins
    CHECK_FALSE( beats( fox, ten, GameTypeE::SOLO_QUEENS, live ) );

    // A deal with both foxes in one hand: covert, in force from the first fox played; open, from the start.
    Rng rng( 1 );
    for ( int tries = 0; tries < 2000; ++tries )
    {
        auto hands = dealHands( rules, rng );
        int  holder = -1;
        for ( int p = 0; p < PlayerCount; ++p )
            if ( std::count( hands[ p ].begin(), hands[ p ].end(), fox ) == 2 )
                holder = p;
        if ( holder < 0 )
            continue;
        Game covert( rules, hands, holder );
        CHECK( covert.swinesSeat() == holder );
        CHECK_FALSE( covert.swinesLive() );
        REQUIRE( covert.play( fox ) );
        CHECK( covert.swinesLive() );
        RulesT open       = rules;
        open.m_swinesCovert = false;
        Game shown( open, hands, holder );
        CHECK( shown.swinesLive() );
        RulesT off = rules;
        off.m_swines = false;
        CHECK( Game( off, hands, holder ).swinesSeat() == -1 );
        return;
    }
    FAIL( "no deal with both foxes in one hand" );
}

/** @brief Test: house rule second Dulle beats the first. */
TEST_CASE( "house rule second Dulle beats the first" )
{
    RulesT rules = RulesT::tournament();
    const std::array<Card, PlayerCount> trick = { Card{ SuitE::HEARTS, RankE::TEN }, Card{ SuitE::CLUBS, RankE::QUEEN },
                                                  Card{ SuitE::HEARTS, RankE::TEN }, Card{ SuitE::DIAMONDS, RankE::ACE } };
    CHECK( trickWinner( trick, GameTypeE::NORMAL, rules ) == 0 );
    rules.m_secondTenBeatsFirst = true;
    CHECK( trickWinner( trick, GameTypeE::NORMAL, rules ) == 2 );
}
