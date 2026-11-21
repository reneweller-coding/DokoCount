/** @file test_rules.cpp
 *  @brief Tests of the deck, the order of the cards and the trick winner against the TSR (sections in the names).
 *  @author DokoCount
 */
#include "doctest.h"

#include "doko_core/Card.h"
#include "doko_core/Rules.h"

using namespace doko;

namespace
{

/** @brief A card from its code; the test fails on a wrong code.
 *  @param[in] text the code, e.g. "CQ"
 *  @return the card
 */
Card c( const char *text )
{
    const std::optional<Card> card = parseCard( text );
    REQUIRE( card.has_value() );
    return *card;
}

/** @brief The winner of a trick written as four codes.
 *  @param[in] text "HA HT HK H9"
 *  @param[in] type the kind of game
 *  @param[in] rules the settings
 *  @return the position 0 to 3 of the winning card
 */
int winnerOf( const char *text, GameTypeE type = GameTypeE::NORMAL, const RulesT &rules = RulesT::tournament() )
{
    const std::vector<Card> cards = parseCards( text );
    REQUIRE( cards.size() == 4 );
    return trickWinner( { cards[ 0 ], cards[ 1 ], cards[ 2 ], cards[ 3 ] }, type, rules );
}

} // namespace

/** @brief Test: 2.2 deck: 48 or 40 cards, 240 points either way. */
TEST_CASE( "2.2 deck: 48 or 40 cards, 240 points either way" )
{
    CHECK( makeDeck( true ).size() == 48 );
    CHECK( makeDeck( false ).size() == 40 );
    CHECK( points( makeDeck( true ) ) == DeckPoints );
    CHECK( points( makeDeck( false ) ) == DeckPoints );
    for ( int kind = 0; kind < KindCount; ++kind )
        CHECK( kindOf( cardOfKind( kind ) ) == kind );
    CHECK( code( c( "HT" ) ) == "HT" );
    CHECK_FALSE( parseCard( "X1" ).has_value() );
}

/** @brief Test: 2.3.4 normal game: trump order and the numbers of trumps and plain cards. */
TEST_CASE( "2.3.4 normal game: trump order and the numbers of trumps and plain cards" )
{
    RulesT nines;
    nines.m_nines = true;
    const std::vector<Card> order = trumpOrder( GameTypeE::NORMAL, nines );
    CHECK( order == parseCards( "HT CQ SQ HQ DQ CJ SJ HJ DJ DA DT DK D9" ) );
    CHECK( groupSize( TrumpGroup, GameTypeE::NORMAL, nines ) == 26 );
    CHECK( groupSize( 0, GameTypeE::NORMAL, nines ) == 8 );
    CHECK( groupSize( 2, GameTypeE::NORMAL, nines ) == 6 );

    const RulesT plain; // without nines
    CHECK( trumpOrder( GameTypeE::NORMAL, plain ) == parseCards( "HT CQ SQ HQ DQ CJ SJ HJ DJ DA DT DK" ) );
    CHECK( groupSize( TrumpGroup, GameTypeE::NORMAL, plain ) == 24 );
    CHECK( groupSize( 0, GameTypeE::NORMAL, plain ) == 6 );
    CHECK( groupSize( 1, GameTypeE::NORMAL, plain ) == 6 );
    CHECK( groupSize( 2, GameTypeE::NORMAL, plain ) == 4 );
}

/** @brief Test: 2.3.5 to 2.3.7 solos. */
TEST_CASE( "2.3.5 to 2.3.7 solos" )
{
    RulesT nines;
    nines.m_nines = true;
    CHECK( trumpOrder( GameTypeE::SOLO_CLUBS, nines ) == parseCards( "HT CQ SQ HQ DQ CJ SJ HJ DJ CA CT CK C9" ) );
    CHECK( trumpOrder( GameTypeE::SOLO_HEARTS, nines ) == parseCards( "HT CQ SQ HQ DQ CJ SJ HJ DJ HA HK H9" ) );
    CHECK( groupSize( TrumpGroup, GameTypeE::SOLO_HEARTS, nines ) == 24 );
    CHECK( groupSize( TrumpGroup, GameTypeE::SOLO_CLUBS, nines ) == 26 );
    CHECK( trumpOrder( GameTypeE::SOLO_QUEENS, nines ) == parseCards( "CQ SQ HQ DQ" ) );
    CHECK( trumpOrder( GameTypeE::SOLO_JACKS, nines ) == parseCards( "CJ SJ HJ DJ" ) );
    CHECK( groupSize( TrumpGroup, GameTypeE::SOLO_QUEENS, nines ) == 8 );
    CHECK( trumpOrder( GameTypeE::SOLO_ACES, nines ).empty() );
    // In the queen solo the jacks are plain cards between king and nine; the Herz-Zehn is a plain ten.
    CHECK( winnerOf( "HJ H9 HT HK", GameTypeE::SOLO_QUEENS ) == 2 );
    CHECK( winnerOf( "SQ SK ST SA", GameTypeE::SOLO_JACKS ) == 3 );
    CHECK( winnerOf( "SA SK ST CJ", GameTypeE::SOLO_JACKS ) == 3 ); // the jacks are the trumps
    CHECK( winnerOf( "CQ CJ C9 CK", GameTypeE::SOLO_ACES ) == 3 );
}

/** @brief Test: 5.3.3 who takes the trick. */
TEST_CASE( "5.3.3 who takes the trick" )
{
    // 1. followed plain suit: the highest card
    CHECK( winnerOf( "CK CA C9 CT" ) == 1 );
    // 2. led plain suit neither followed nor trumped: the lead
    CHECK( winnerOf( "SA HA HK CA" ) == 0 );
    // 3. the only trump on a plain lead
    CHECK( winnerOf( "CA CT DK CK" ) == 2 );
    // 4. over-trumped
    CHECK( winnerOf( "CA DK CQ DA" ) == 2 );
    // 5. trump led: the highest trump; the Fuchs is a trump in the normal game
    CHECK( winnerOf( "DA DK HJ D9" ) == 2 );
    // 6. trump led, only plain cards and lower trumps
    CHECK( winnerOf( "SQ CA DA HA" ) == 0 );
    // two equal cards: the first one, also the Herz-Zehn
    CHECK( winnerOf( "CA C9 CA CK" ) == 0 );
    CHECK( winnerOf( "HT CQ HT DA" ) == 0 );
    RulesT house = RulesT::tournament();
    house.m_secondTenBeatsFirst = true;
    CHECK( winnerOf( "HT CQ HT DA", GameTypeE::NORMAL, house ) == 2 );
}

/** @brief Test: 5.2 following suit. */
TEST_CASE( "5.2 following suit" )
{
    const std::vector<Card> hand = parseCards( "CA C9 HT HA DA SK" );
    const Card              heart = c( "HK" );
    // The Herz-Zehn is a trump, so a heart lead is followed with the ace only.
    CHECK( legalCards( hand, &heart, GameTypeE::NORMAL ) == parseCards( "HA" ) );
    const Card trump = c( "DJ" );
    CHECK( legalCards( hand, &trump, GameTypeE::NORMAL ) == parseCards( "HT DA" ) );
    const Card club = c( "CK" );
    CHECK( legalCards( hand, &club, GameTypeE::NORMAL ) == parseCards( "CA C9" ) );
    // Who cannot follow plays anything.
    const std::vector<Card> noSpades = parseCards( "CA HT" );
    const Card              spade    = c( "SA" );
    CHECK( legalCards( noSpades, &spade, GameTypeE::NORMAL ) == noSpades );
    CHECK( legalCards( hand, nullptr, GameTypeE::NORMAL ) == hand );
    CHECK( mayPlay( hand, c( "CA" ), &club, GameTypeE::NORMAL ) );
    CHECK_FALSE( mayPlay( hand, c( "SK" ), &club, GameTypeE::NORMAL ) );
    CHECK_FALSE( mayPlay( hand, c( "ST" ), nullptr, GameTypeE::NORMAL ) );
}
