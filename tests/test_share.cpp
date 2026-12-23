/** @file test_share.cpp
 *  @brief „Partie teilen“: a code gives the same game again, and a slip in it is noticed.
 *  @author DokoCount
 */
#include "doctest.h"

#include "trainer_core/ShareCode.h"

#include <algorithm>
#include <cctype>
#include <string>

using namespace trainer;

namespace
{

/** @brief A game played to its end by the simple bots.
 *  @param[in] seed the deal's seed
 *  @param[in] rules the settings
 *  @return the round
 */
doko::Round played( std::uint64_t seed, const doko::RulesT &rules )
{
    doko::Round r;
    r.m_level  = static_cast<int>( seed % 2 );
    r.m_dealer = static_cast<int>( seed % doko::PlayerCount );
    r.castFrom( seed );
    r.deal( rules, seed );
    r.begin( doko::ReserveE::HEALTHY, doko::GameTypeE::NORMAL, seed );
    std::uint64_t step = seed;
    while ( !r.m_game->isOver() )
        r.botStep( ++step );
    return r;
}

} // namespace

/** @brief Test: the code of a game deals the same cards to the same characters with the same rules, before the
 *         reservation, counting nowhere, and knows how it ended. */
TEST_CASE( "a shared code gives the same game again" )
{
    for ( int i = 0; i < 64; ++i )
    {
        INFO( "game " << i );
        doko::RulesT rules;
        rules.m_nines               = i & 1;
        rules.m_secondTenBeatsFirst = i & 2;
        rules.m_specialPoints       = i & 4;
        rules.m_swines              = i & 8;
        rules.m_swinesCovert        = i & 16;
        const doko::Round r         = played( 55835000000ull + i * 977, rules );
        const auto        shared    = sharedGame( r );
        REQUIRE( shared );
        const std::string code = shareCode( *shared );
        CHECK( code.size() == ShareLength + 3 );
        const auto back = parseShareCode( "Spiel das mal: " + code + " (Re, 134 Augen). Viel Erfolg!" );
        REQUIRE( back );
        doko::Round again = sharedRound( *back );
        CHECK( again.m_hands == r.m_hands );
        CHECK( again.m_cast == r.m_cast );
        CHECK( again.m_level == r.m_level );
        CHECK( again.m_dealer == r.m_dealer );
        CHECK( again.m_practice );
        CHECK_FALSE( again.m_game );
        CHECK( again.m_rules.m_nines == rules.m_nines );
        CHECK( again.m_rules.m_swines == rules.m_swines );
        CHECK( again.m_other.m_set );
        CHECK( again.m_other.m_party == r.m_game->partyOf( 0 ) );
        CHECK( again.m_other.m_augen == r.m_game->pointsOf( r.m_game->partyOf( 0 ) ) );
        CHECK( again.m_other.m_points == r.m_game->score().m_playerScores[ 0 ] );
        // Saved while it is played, the comparison is still there afterwards.
        doko::Round loaded;
        REQUIRE( loaded.load( again.save() ) );
        CHECK( loaded.m_other.m_set );
        CHECK( loaded.m_other.m_augen == again.m_other.m_augen );
        CHECK( loaded.m_other.m_points == again.m_other.m_points );
    }
}

/** @brief Test: small letters, blanks and the signs easily mistaken are read; one wrong sign or two signs swapped are
 *         refused nearly always; a Pflichtsolo cannot be shared. */
TEST_CASE( "a slip in a shared code is noticed" )
{
    const doko::Round r    = played( 55835123457ull, doko::RulesT() );
    const std::string code = shareCode( *sharedGame( r ) );
    std::string       loose;
    for ( const char c : code )
        loose += c == '-' ? ' ' : c == '0' ? 'o' : c == '1' ? 'l' : static_cast<char>( std::tolower( c ) );
    const auto read = parseShareCode( loose );
    REQUIRE( read );
    CHECK( read->m_seed == r.m_seed );

    int tried = 0, passed = 0;
    for ( size_t i = 0; i < code.size(); ++i )
    {
        if ( code[ i ] == '-' )
            continue;
        for ( const char *s = ShareSigns; *s; ++s )
        {
            std::string wrong = code;
            wrong[ i ]        = *s;
            if ( wrong == code )
                continue;
            ++tried;
            passed += parseShareCode( wrong ) ? 1 : 0;
        }
        if ( i + 1 < code.size() && code[ i + 1 ] != '-' && code[ i ] != code[ i + 1 ] )
        {
            std::string swapped = code;
            std::swap( swapped[ i ], swapped[ i + 1 ] );
            ++tried;
            passed += parseShareCode( swapped ) ? 1 : 0;
        }
    }
    CHECK( tried > 600 );
    CHECK( passed <= 2 );
    CHECK_FALSE( parseShareCode( "" ) );
    CHECK_FALSE( parseShareCode( code.substr( 0, 15 ) ) );
    CHECK( shareSigns( "ab-c u!" ) == "ABC" );

    doko::Round duty    = r;
    duty.m_setup.m_duty = true;
    CHECK_FALSE( sharedGame( duty ) );
}
