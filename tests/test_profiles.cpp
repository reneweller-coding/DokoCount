/** @file test_profiles.cpp
 *  @brief Tests of the profiles' list.
 *  @author DokoCount
 */
#include "doctest.h"

#include "trainer_core/Profiles.h"

using namespace trainer;

/** @brief Test: names lose blanks at the ends and doubled ones, are cut by characters and not by bytes, and give a part
 *         of a file name. */
TEST_CASE( "a profile's name is tidied and cut by characters" )
{
    CHECK( tidyName( "  Mia   Maria " ) == "Mia Maria" );
    CHECK( tidyName( " \t " ).empty() );
    CHECK( tidyName( "ÄÖÜäöüßÄÖÜäöüßX" ) == "ÄÖÜäöüßÄÖÜäöüß" ); // 14 characters of two bytes
    CHECK( characterCount( "Jörg" ) == 4 );
    std::string name = "Jö";
    dropCharacter( name );
    CHECK( name == "J" );
    dropCharacter( name );
    dropCharacter( name );
    CHECK( name.empty() );
    CHECK( fileName( "Dr. Jörg-Uwe Groß" ) == "DrJoergUweGross" );
}

/** @brief Test: adding, renaming and removing with their refusals, and the list written and read again. */
TEST_CASE( "profiles are added, renamed and removed; an id never comes back" )
{
    ProfilesT p;
    CHECK( p.m_list.size() == 1 );
    CHECK( addProfile( p, "  " ) == -1 );
    const int mia = addProfile( p, "Mia" ), opa = addProfile( p, "Opa Karl" );
    CHECK( mia == 1 );
    CHECK( opa == 2 );
    CHECK( renameProfile( p, 0, "Greta" ) );
    CHECK_FALSE( renameProfile( p, 0, "" ) );
    CHECK_FALSE( renameProfile( p, 7, "Egon" ) );
    CHECK( findProfile( p, 0 )->m_name == "Greta" );
    p.m_current = mia;
    CHECK_FALSE( removeProfile( p, mia ) ); // the one who plays stays
    CHECK( removeProfile( p, opa ) );
    CHECK_FALSE( removeProfile( p, opa ) );
    CHECK( addProfile( p, "Egon" ) == 3 );
    while ( static_cast<int>( p.m_list.size() ) < ProfileMax )
        CHECK( addProfile( p, "X" ) > 0 );
    CHECK( addProfile( p, "Y" ) == -1 );

    ProfilesT read;
    CHECK( loadProfiles( saveProfiles( p ), read ) );
    CHECK( read.m_list.size() == p.m_list.size() );
    CHECK( read.m_current == mia );
    CHECK( read.m_next == p.m_next );
    CHECK( findProfile( read, mia )->m_name == "Mia" );
}

/** @brief Test: what is no list leaves the profiles as they are; a list whose player is missing starts with its first. */
TEST_CASE( "a broken list of profiles changes nothing" )
{
    ProfilesT p;
    addProfile( p, "Mia" );
    for ( const char *text : { "", "{}", "[1]", "{\"profiles\":[]}", "{\"profiles\":[{\"name\":\"A\"}]}",
                               "{\"profiles\":3}" } )
        CHECK_FALSE( loadProfiles( text, p ) );
    CHECK( p.m_list.size() == 2 );
    // The one who played is gone from the list: the first one plays.
    CHECK( loadProfiles( "{\"current\":9,\"profiles\":[{\"id\":4,\"name\":\"A\"},{\"id\":4,\"name\":\"B\"}]}", p ) );
    CHECK( p.m_list.size() == 1 );
    CHECK( p.m_current == 4 );
    CHECK( p.m_next == 5 );
}
