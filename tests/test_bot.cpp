/** @file test_bot.cpp
 *  @brief Tests of the bots: legal cards only, reproducible games, what a seat may know of the parties.
 *  @author DokoCount
 */
#include "doctest.h"

#include "doko_core/Bot.h"

using namespace doko;

/** @brief Test: bots play whole games with legal cards only, both decks. */
TEST_CASE( "bots play whole games with legal cards only, both decks" )
{
    for ( const bool nines : { false, true } )
    {
        RulesT rules;
        rules.m_nines = nines;
        for ( std::uint64_t seed = 1; seed <= 1000; ++seed )
        {
            Rng  rng( seed );
            Game game( rules, dealHands( rules, rng ), static_cast<int>( seed % PlayerCount ) );
            while ( !game.isOver() )
            {
                botCalls( game, BotStyleT(), rng );
                const Card card = botCard( game, BotStyleT(), rng );
                REQUIRE( game.play( card ) );
            }
            CHECK( game.score().m_points[ 0 ] + game.score().m_points[ 1 ] == DeckPoints );
        }
    }
}

/** @brief Test: the same seed gives the same bot game. */
TEST_CASE( "the same seed gives the same bot game" )
{
    const RulesT rules;
    const Game   a = playBotGame( rules, 42 );
    const Game   b = playBotGame( rules, 42 );
    REQUIRE( a.tricks().size() == b.tricks().size() );
    for ( size_t i = 0; i < a.tricks().size(); ++i )
        CHECK( a.tricks()[ i ].m_cards == b.tricks()[ i ].m_cards );
}

/** @brief Test: a seat knows the parties only from public signs. */
TEST_CASE( "a seat knows the parties only from public signs" )
{
    const RulesT rules;
    for ( std::uint64_t seed = 1; seed <= 300; ++seed )
    {
        const Game game = playBotGame( rules, seed );
        for ( int seat = 0; seat < PlayerCount; ++seat )
        {
            const PartyView view( game, seat );
            CHECK( view.partyOf( seat ) == game.partyOf( seat ) );
            // Whatever the seat believes must be true.
            for ( int p = 0; p < PlayerCount; ++p )
                if ( view.partyOf( p ).has_value() )
                    CHECK( *view.partyOf( p ) == game.partyOf( p ) );
        }
    }
}
