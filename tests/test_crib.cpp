/** @file test_crib.cpp
 *  @brief Tests of the Spickzettel: its counts against the hidden hands, the lines of the high trumps by kind of game.
 *  @author DokoCount
 */
#include "doctest.h"

#include "trainer_core/Crib.h"

#include <algorithm>

using namespace trainer;

namespace
{

/** @brief Checks a Spickzettel against the other players' hands, which it never saw.
 *  @param[in] game the game
 *  @param[in] seat the player who looks
 */
void checkCrib( const doko::Game &game, int seat )
{
    const CribT                      crib   = cribSheet( game, seat );
    const doko::GameTypeE            type   = game.type();
    int                              trumps = 0;
    std::array<int, doko::SuitCount> plain  = {};
    for ( int p = 0; p < doko::PlayerCount; ++p )
        for ( const doko::Card &card : game.hand( p ) )
        {
            const int group = doko::followGroup( card, type );
            // Who has shown to be out of a group holds none of it.
            CHECK_FALSE( crib.m_void[ p ][ group ] );
            if ( p == seat )
                continue;
            if ( group == doko::TrumpGroup )
                ++trumps;
            else
                ++plain[ group ];
        }
    CHECK( crib.m_trumpsOut == trumps );
    CHECK( crib.m_trumps == crib.m_trumpsPlayed + crib.m_trumpsOwn + crib.m_trumpsOut );
    for ( int s = 0; s < doko::SuitCount; ++s )
    {
        CHECK( crib.m_suitOut[ s ] == plain[ s ] );
        CHECK( crib.m_suit[ s ] == crib.m_suitPlayed[ s ] + crib.m_suitOwn[ s ] + crib.m_suitOut[ s ] );
    }
    for ( const CribTrumpT &line : crib.m_high )
    {
        int out = 0;
        for ( int p = 0; p < doko::PlayerCount; ++p )
            for ( const doko::Card &card : game.hand( p ) )
                if ( p != seat && doko::isTrump( card, type ) &&
                     ( line.m_kinds > 1 ? card.m_rank == doko::RankE::JACK : card == line.m_card ) )
                    ++out;
        CHECK( line.m_out == out );
        CHECK( line.m_out + line.m_own <= 2 * line.m_kinds );
    }
}

/** @brief Plays a game to its end, checking the Spickzettel of every seat before each card.
 *  @param[in,out] game the game
 */
void playAndCheck( doko::Game &game )
{
    while ( !game.isOver() )
    {
        for ( int seat = 0; seat < doko::PlayerCount; ++seat )
            checkCrib( game, seat );
        const std::vector<doko::Card> legal = game.legal();
        // Not always the first card, so that the suits run out in different ways.
        game.play( legal[ ( game.trickIndex() * 7 + game.current().m_played ) % legal.size() ] );
    }
    checkCrib( game, 0 );
}

} // namespace

/** @brief Test: the Spickzettel counts only what is played and held, with and without nines. */
TEST_CASE( "the Spickzettel counts only what is played and held, with and without nines" )
{
    for ( const bool nines : { false, true } )
        for ( std::uint64_t seed = 1; seed <= 20; ++seed )
        {
            doko::RulesT rules;
            rules.m_nines = nines;
            doko::Rng   rng( seed );
            doko::Game  game( rules, doko::dealHands( rules, rng ), static_cast<int>( seed % 4 ) );
            const CribT first = cribSheet( game, 0 );
            CHECK( first.m_trumps == ( nines ? 26 : 24 ) );
            CHECK( first.m_trumpsPlayed == 0 );
            CHECK( first.m_suit[ static_cast<int>( doko::SuitE::DIAMONDS ) ] == 0 );
            CHECK( first.m_suit[ static_cast<int>( doko::SuitE::HEARTS ) ] == ( nines ? 6 : 4 ) );
            CHECK( first.m_suit[ static_cast<int>( doko::SuitE::CLUBS ) ] == ( nines ? 8 : 6 ) );
            playAndCheck( game );
            const CribT last = cribSheet( game, 0 );
            CHECK( last.m_trumpsPlayed == last.m_trumps );
            CHECK( last.m_trumpsOut == 0 );
        }
}

/** @brief Test: the Spickzettel's high trumps follow the kind of game. */
TEST_CASE( "the Spickzettel's high trumps follow the kind of game" )
{
    const doko::RulesT rules = doko::RulesT::tournament();
    doko::Rng          rng( 5 );
    const auto         hands = doko::dealHands( rules, rng );
    {
        // Normal game: Dulle, four Damen, the Buben together, the Fuchs.
        const doko::Game game( rules, hands, 0 );
        const CribT      crib = cribSheet( game, 0 );
        REQUIRE( crib.m_high.size() == 7 );
        CHECK( crib.m_high[ 0 ].m_card == doko::Card{ doko::SuitE::HEARTS, doko::RankE::TEN } );
        CHECK( crib.m_high[ 1 ].m_card == doko::Card{ doko::SuitE::CLUBS, doko::RankE::QUEEN } );
        CHECK( crib.m_high[ 5 ].m_kinds == 4 );
        CHECK( crib.m_high[ 5 ].m_out + crib.m_high[ 5 ].m_own == 8 );
        CHECK( crib.m_high[ 6 ].m_card == doko::Card{ doko::SuitE::DIAMONDS, doko::RankE::ACE } );
        for ( const CribTrumpT &line : crib.m_high )
            CHECK_FALSE( line.m_swine );
    }
    {
        // Bubensolo: the four Buben one by one, eight trumps.
        doko::Game  game = doko::Game::solo( rules, hands, 0, 1, doko::GameTypeE::SOLO_JACKS );
        const CribT crib = cribSheet( game, 0 );
        REQUIRE( crib.m_high.size() == 4 );
        CHECK( crib.m_high[ 0 ].m_card == doko::Card{ doko::SuitE::CLUBS, doko::RankE::JACK } );
        CHECK( crib.m_high[ 0 ].m_kinds == 1 );
        CHECK( crib.m_trumps == 8 );
        CHECK( crib.m_suit[ static_cast<int>( doko::SuitE::DIAMONDS ) ] == 8 );
        playAndCheck( game );
    }
    {
        // Fleischloser: no trumps at all.
        doko::Game  game = doko::Game::solo( rules, hands, 0, 2, doko::GameTypeE::SOLO_ACES );
        const CribT crib = cribSheet( game, 3 );
        CHECK( crib.m_high.empty() );
        CHECK( crib.m_trumps == 0 );
        playAndCheck( game );
    }
    {
        // Kreuz-Solo: the Kreuz-Ass is the line below the Buben.
        doko::Game  game = doko::Game::solo( rules, hands, 0, 2, doko::GameTypeE::SOLO_CLUBS );
        const CribT crib = cribSheet( game, 0 );
        REQUIRE( crib.m_high.size() == 7 );
        CHECK( crib.m_high[ 6 ].m_card == doko::Card{ doko::SuitE::CLUBS, doko::RankE::ACE } );
        CHECK( crib.m_suit[ static_cast<int>( doko::SuitE::CLUBS ) ] == 0 );
        playAndCheck( game );
    }
}

/** @brief Test: the Spickzettel shows the Schweine to the others only once they are in force. */
TEST_CASE( "the Spickzettel shows the Schweine to the others only once they are in force" )
{
    const doko::RulesT rules; // the house rules: Schweine, hidden until the first is played
    const doko::Card   fox = { doko::SuitE::DIAMONDS, doko::RankE::ACE };
    // A deal in which a player other than seat 0 holds both Karo-Asse.
    bool found = false;
    for ( std::uint64_t seed = 1; seed < 400 && !found; ++seed )
    {
        doko::Rng  rng( seed );
        doko::Game game( rules, doko::dealHands( rules, rng ), 0 );
        const int  holder = game.swinesSeat();
        if ( holder <= 0 )
            continue;
        found = true;
        const CribT hidden = cribSheet( game, 0 );
        CHECK_FALSE( hidden.m_high.front().m_swine );
        const CribT known = cribSheet( game, holder );
        CHECK( known.m_high.front().m_swine );
        CHECK( known.m_high.front().m_own == 2 );
        CHECK( known.m_high.size() == 7 );
        while ( !game.isOver() && !game.swinesLive() )
        {
            const std::vector<doko::Card> legal = game.legal();
            const bool has = std::find( legal.begin(), legal.end(), fox ) != legal.end();
            game.play( game.toPlay() == holder && has ? fox : legal.front() );
        }
        REQUIRE( game.swinesLive() );
        const CribT shown = cribSheet( game, 0 );
        CHECK( shown.m_high.front().m_swine );
        CHECK( shown.m_high.front().m_out == 1 );
    }
    CHECK( found );
}
